// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
#include "modemfunk.h"

#include <Arduino.h>

static uint16_t pruef(uint16_t c, const uint8_t* d, int n) {
  while (n-- > 0) {
    c ^= static_cast<uint16_t>(*d++ << 8);
    for (int i = 0; i < 8; ++i) c = static_cast<uint16_t>(c & 0x8000 ? c << 1 ^ 0x1021 : c << 1);
  }
  return c;
}
static uint32_t hole(const uint8_t* p, int n) { uint32_t v = 0; while (n--) v = v << 8 | p[n]; return v; }
static void lege(uint8_t* z, uint32_t v, int n) { while (n--) *z++ = static_cast<uint8_t>(v), v >>= 8; }

bool ModemFunk::raus(uint8_t c, const void* p, int n) {
  uint8_t b[270] = {0xAA, c, static_cast<uint8_t>(n), static_cast<uint8_t>(n >> 8)};
  if (!l_ || n > 255) return false;
  if (n) memcpy(b + 4, p, static_cast<size_t>(n));
  lege(b + 4 + n, pruef(0xFFFF, b + 1, n + 3), 2);
  if (l_->schreibe(b, n + 6)) return true;
  l_->trenne();
  return false;
}

void ModemFunk::einstellen() {
  if (stand_ != Stand::Einstellen && stand_ != Stand::Bereit) return;
  uint8_t b[14];
  lege(b, static_cast<uint32_t>(lroundf(mhz_ * 1000)) * 1000, 4);
  lege(b + 4, static_cast<uint32_t>(lroundf(khz_ * 1000)), 4);
  b[8] = sf_, b[9] = cr_, b[10] = static_cast<uint8_t>(dbm_);
  lege(b + 11, 0x12, 2);
  b[13] = sf_ <= 8 ? 32 : 16;  // wie MeshCore selbst
  if (sende_ == Sende::Laeuft) { neu_ = true; return; }  // während des Sendens lehnt das Modem ab
  neu_ = false;
  raus(0x10, b, 14);
}

void ModemFunk::setParams(float f, float b, uint8_t sf, uint8_t cr) { mhz_ = f, khz_ = b, sf_ = sf, cr_ = cr; einstellen(); }
void ModemFunk::setTxPower(int8_t d) { dbm_ = d; if (mhz_ > 0) einstellen(); }
bool ModemFunk::setRxBoostedGainMode(bool an) { boost_ = an; const uint8_t b = an; if (bereit()) raus(0x1C, &b, 1); return true; }
void ModemFunk::name(const char* n) { snprintf(name_, sizeof name_, "%s", n); if (bereit()) raus(0x48, name_, static_cast<int>(strlen(name_))); }
void ModemFunk::anzeige(const uint8_t* d, int n) { if (bereit() && anzeige_) raus(0xB0, d, n); }

void ModemFunk::holeSchirm() {
  const uint32_t ms = static_cast<uint32_t>(millis());
  if (!bereit() || !anzeige_ || (holt && ms - holtSeit_ < 3000)) return;
  holt = true, holtSeit_ = ms, holtAb_ = 0;
  const uint8_t b[2] = {0, 0};
  raus(0xB4, b, 2);
}

void ModemFunk::loop() {
  const uint32_t ms = static_cast<uint32_t>(millis());
  if (!l_ || !l_->verbunden()) {
    if (stand_ != Stand::Aus && stand_ != Stand::Token) plattform::protokoll("Funkmodem getrennt"), stand_ = Stand::Aus;
    lage_ = 0;
    if (sende_ == Sende::Laeuft || sende_ == Sende::Nochmal) sende_ = Sende::Kaputt;
    return;
  }
  if (stand_ == Stand::Aus || (stand_ == Stand::Token && ms - gehoert_ > 30000)) {
    stand_ = Stand::Anmelden;
    lage_ = 0;
    gehoert_ = frage_ = ms;
    anzeige_ = false;
    raus(0x50, token_, static_cast<int>(strlen(token_)));
    raus(0x70);
  }
  uint8_t b[512];
  for (int n; l_->verbunden() && (n = l_->lies(b, sizeof b)) > 0;) {
    gehoert_ = ms;
    for (int i = 0; i < n; ++i) {
      const uint8_t z = b[i];
      switch (lage_) {
        case 0: if (z == 0xAA) lage_ = 1; break;
        case 1: befehl_ = z; lage_ = 2; break;
        case 2: len_ = z; lage_ = 3; break;
        case 3: len_ |= static_cast<uint16_t>(z << 8); da_ = 0; lage_ = len_ > sizeof p_ ? 0 : len_ ? 4 : 5; break;
        case 4: p_[da_++] = z; if (da_ == len_) lage_ = 5; break;
        case 5: crc_ = z; lage_ = 6; break;
        default: {
          lage_ = 0;
          const uint8_t k[3] = {befehl_, static_cast<uint8_t>(len_), static_cast<uint8_t>(len_ >> 8)};
          if (pruef(pruef(0xFFFF, k, 3), p_, len_) == (crc_ | z << 8)) rahmen(befehl_, p_, len_);
        }
      }
    }
  }
  if (sende_ == Sende::Nochmal && static_cast<int32_t>(ms - txNeu_) >= 0) los();
  if (neu_ && sende_ != Sende::Laeuft) einstellen();
  if (ms - gehoert_ > 20000) { l_->trenne(); return; }
  if (ms - frage_ > 5000) frage_ = ms, raus(bereit() ? 0x20 : 0xFF);
}

void ModemFunk::rahmen(uint8_t c, const uint8_t* p, int n) {
  switch (c) {
    case 0x51: {  // angemeldet
      stand_ = Stand::Einstellen;
      if (mhz_ > 0) einstellen();
      break;
    }
    case 0x12:
      if (n == 14 && stand_ == Stand::Einstellen) {
        stand_ = Stand::Bereit;
        plattform::protokoll("Funkmodem bereit");
        const uint8_t an = 1, boost = boost_;
        raus(0x4A, &an, 1);  // vor dem Senden horchen: Das kann nur das Modem rechtzeitig
        raus(0x1C, &boost, 1);
        if (name_[0]) raus(0x48, name_, static_cast<int>(strlen(name_)));
        raus(0x20);
      }
      break;
    case 0x71:
      n = n < static_cast<int>(sizeof version_) ? n : static_cast<int>(sizeof version_) - 1;
      memcpy(version_, p, static_cast<size_t>(n));
      version_[n] = 0;
      anzeige_ = !strncmp(version_, "tafflyn", 7);
      break;
    case 0x04:
      if (n > 6 && n <= 261 && static_cast<uint8_t>(hinten_ + 1) % kSchlange != vorn_) {
        Paket& q = s_[hinten_];
        q.rssi = static_cast<int16_t>(hole(p, 2)), q.snr10 = static_cast<int16_t>(hole(p + 2, 2));
        q.n = static_cast<uint8_t>(n - 6);
        memcpy(q.d, p + 6, q.n);
        hinten_ = static_cast<uint8_t>(hinten_ + 1) % kSchlange;
      }
      break;
    case 0x02: if (sende_ == Sende::Laeuft) { sende_ = Sende::Fertig, ++tx_; if (zweites_) zweites_->sende(tx_d_, txN_, getEstAirtimeFor(txN_)); } break;
    case 0x21: if (n >= 26) fehler_ = hole(p + 12, 4), rauschen10_ = static_cast<int16_t>(hole(p + 20, 2)), akku_ = static_cast<uint16_t>(hole(p + 24, 2)); break;
    case 0xB5: {
      const uint32_t ab = n >= 8 ? hole(p, 2) : 0;
      if (!holt || n < 8 || ab != holtAb_) break;
      const uint16_t w = static_cast<uint16_t>(hole(p + 2, 2)), h = static_cast<uint16_t>(hole(p + 4, 2));
      const bool farbe = p[7] & 8;
      const uint32_t l = static_cast<uint32_t>(n - 8), alle = farbe ? (l < 240 ? ab + l : sizeof holt_.d) : (w + 7u) / 8 * h;  // gepackt endet es mit dem ersten kurzen Stück
      if (!alle || alle > sizeof holt_.d || ab + l > alle || (!l && (!farbe || !ab)) || (ab && p[6] != holt_.nr)) { holt = false; break; }  // das Bild hat inzwischen gewechselt: beim nächsten Mal
      holt_.w = w, holt_.h = h, holt_.nr = p[6], holt_.art = p[7];
      memcpy(holt_.d + ab, p + 8, l);
      holtAb_ = static_cast<uint16_t>(ab + l);
      if (ab + l == alle && (!farbe || l < 240)) { holt_.n = alle; holt_.mal = schirm_.mal + 1; schirm_ = holt_; holt = false; break; }
      uint8_t b[2];
      // Farbbilder sind bis zu achtmal so groß: vier Stücke zugleich anfordern, sonst dauert es zu lange
      for (uint32_t k = farbe && ab ? 3 : 0; k < (farbe ? 4u : 1u); ++k) lege(b, holtAb_ + 240 * k, 2), raus(0xB4, b, 2);
      holtSeit_ = static_cast<uint32_t>(millis());
      break;
    }
    case 0xFE:
      if (n == 1 && p[0] == 0x09) { stand_ = Stand::Token; plattform::protokoll("Funkmodem: Token stimmt nicht"); l_->trenne(); break; }
      if (sende_ == Sende::Laeuft && n == 1) {
        // Kanal belegt oder Modem beschäftigt: höchstens 4 s lang neu versuchen, das ist auch die Grenze von MeshCore
        const uint32_t ms = static_cast<uint32_t>(millis());
        if ((p[0] == 0x0E || p[0] == 0x03) && ms - txAb_ < 4000) sende_ = Sende::Nochmal, txNeu_ = ms + 100 + static_cast<uint32_t>(random(200));
        else if (p[0] == 0x0E || p[0] == 0x03 || p[0] == 0x04 || p[0] == 0x05 || p[0] == 0x06 || p[0] == 0x08) sende_ = Sende::Kaputt;
      }
      break;
    default: break;
  }
}

int ModemFunk::recvRaw(uint8_t* z, int max) {
  zweit_ = false;
  if (vorn_ == hinten_) {
    uint8_t d[255];
    int n = zweites_ ? zweites_->empfange(d, bereit()) : 0;
    if (!n) return 0;
    if (n > max) n = max;
    memcpy(z, d, static_cast<size_t>(n));
    rssi_ = 0, snr_ = 10, zweit_ = true;  // bester Empfang, damit MeshCore nicht zögert
    return n;
  }
  const Paket& q = s_[vorn_];
  const int n = q.n < max ? q.n : max;
  memcpy(z, q.d, static_cast<size_t>(n));
  rssi_ = q.rssi, snr_ = q.snr10 / 10.f;
  vorn_ = static_cast<uint8_t>(vorn_ + 1) % kSchlange;
  ++rx_;
  if (zweites_) zweites_->gehoert(q.d, q.n, getEstAirtimeFor(q.n));
  return n;
}

void ModemFunk::los() { sende_ = raus(0x01, tx_d_, txN_) ? Sende::Laeuft : Sende::Kaputt; }

bool ModemFunk::startSendRaw(const uint8_t* d, int n) {
  if (n < 1 || n > 255) return false;
  const bool ohneFunk = !bereit() && zweites_ && zweites_->da();
  if (!bereit() && !ohneFunk) return false;
  memcpy(tx_d_, d, static_cast<size_t>(txN_ = n));
  if (ohneFunk) return zweites_->sende(d, n, 0), sende_ = Sende::Fertig, true;
  txAb_ = static_cast<uint32_t>(millis());
  los();
  return sende_ == Sende::Laeuft;
}

// Ein gescheitertes Paket meldet MeshCore selbst als Fehlschlag, sobald seine Frist um ist
bool ModemFunk::isSendComplete() { return sende_ == Sende::Fertig; }

// Sendedauer nach Semtech AN1200.13, wie RadioLib: ausführlicher Kopf, CRC an, LDRO ab 16 ms je Symbol
uint32_t ModemFunk::getEstAirtimeFor(int len) {
  if (khz_ <= 0) return 0;
  const float sym = static_cast<float>(1 << sf_) / khz_;  // ms
  const int de = sym >= 16.f ? 2 : 0, sf = sf_;
  const float vor = (sf <= 8 ? 32 : 16) + (sf < 7 ? 6.25f : 4.25f);
  const int zaehler = 8 * len + 16 - 4 * sf + 20 + (sf < 7 ? 0 : 8);
  int n = (zaehler > 0 ? (zaehler + 4 * (sf - de) - 1) / (4 * (sf - de)) : 0) * cr_ + 8;
  return static_cast<uint32_t>((vor + static_cast<float>(n)) * sym);
}

float ModemFunk::packetScore(float snr, int len) {  // wie RadioLibWrapper
  static const float grenze[] = {-7.5f, -10, -12.5f, -15, -17.5f, -20};
  if (sf_ < 7 || sf_ > 12 || snr < grenze[sf_ - 7]) return 0;
  const float w = (snr - grenze[sf_ - 7]) / 10.f * (1 - static_cast<float>(len) / 256.f);
  return w < 0 ? 0 : w > 1 ? 1 : w;
}
