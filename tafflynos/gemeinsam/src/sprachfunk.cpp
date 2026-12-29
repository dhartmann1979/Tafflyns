// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
#include "tafflyn/sprachfunk.hpp"

#include <string.h>

#include "tafflyn/crypto.hpp"

namespace tafflyn::sprachfunk {

namespace {
// 'T' 'S' Fassung Art | von (4) | an (4) | Zähler (4) | Inhalt, verschlüsselt | Prüfsumme (8)
constexpr size_t kKopf = 16, kMac = 8;
constexpr uint8_t kFassung = 1;
enum Art : uint8_t { kRuf = 1, kBereit, kStueck, kEnde, kQuittung, kLebt, kTschuess };
constexpr uint32_t kRufAlle = 150, kMeldeAlle = 80, kLebtAlle = 700;
constexpr uint32_t kUnterwegs = 70;  // so lange gilt ein Stück nach dem Senden als unterwegs
constexpr int kFenster = 32;         // so weit darf voraus gesendet werden

void u16(uint8_t* p, unsigned v) { p[0] = static_cast<uint8_t>(v), p[1] = static_cast<uint8_t>(v >> 8); }
unsigned u16(const uint8_t* p) { return p[0] | p[1] << 8; }
void u32(uint8_t* p, uint32_t v) { for (int i = 0; i < 4; ++i) p[i] = static_cast<uint8_t>(v >> (8 * i)); }
uint32_t u32(const uint8_t* p) { return p[0] | p[1] << 8 | p[2] << 16 | static_cast<uint32_t>(p[3]) << 24; }

void kopf(uint8_t* p, uint8_t art, uint32_t von, uint32_t an, uint32_t z) {
  p[0] = 'T', p[1] = 'S', p[2] = kFassung, p[3] = art;
  u32(p + 4, von), u32(p + 8, an), u32(p + 12, z);
}
void pruefsumme(const uint8_t k[32], const uint8_t* d, size_t n, uint8_t aus[kMac]) {
  uint8_t h[32];
  hmacSha256(k, 32, d, n, h);
  memcpy(aus, h, kMac);
}
// Schlüsselstrom: SHA-256(Schlüssel, Zähler, Block). Jeder Zähler kommt je Schlüssel nur einmal vor
void strom(const uint8_t k[32], uint32_t zaehler, uint8_t* d, size_t n) {
  uint8_t b[32], e[5];
  u32(e, zaehler);
  for (size_t i = 0; i < n; i += 32) {
    e[4] = static_cast<uint8_t>(i / 32);
    Sha256 s;
    s.update(k, 32);
    s.update(e, sizeof e);
    s.final(b);
    for (size_t j = 0; j < 32 && i + j < n; ++j) d[i + j] ^= b[j];
  }
}
}  // namespace

bool lies(const uint8_t* d, size_t n, uint32_t& von, uint32_t& an, bool& ruf) {
  if (n < kKopf + kMac || n > kPaketMax || d[0] != 'T' || d[1] != 'S' || d[2] != kFassung) return false;
  von = u32(d + 4), an = u32(d + 8), ruf = d[3] == kRuf;
  return true;
}

void Gespraech::beginne(bool redet) {
  redet_ = redet;
  voll_ = naechstes_ = bestaetigt_ = gesehen_ = 0;
  endeDa_ = false, gut_ = true;
  text_[0] = 0;
  fehlt_ = 0;
  memset(bit_, 0, sizeof bit_);
  lueckenlos_ = hoechstes_ = geholt_ = 0;
  gesamt_ = -1;
  adpcm_ = {};
  meldung_ = 0;
}

void Gespraech::schluesselAus(const uint8_t key[32], const uint8_t zB[8], bool basis) {
  uint8_t s[32];
  HmacSha256 h(key, 32);
  h.update("gespraech", 9);
  h.update(zW_, 8);
  h.update(zB, 8);
  h.final(s);
  static const uint8_t kHin[] = "hin", kHer[] = "her";
  hmacSha256(s, 32, basis ? kHer : kHin, 3, raus_.k);
  hmacSha256(s, 32, basis ? kHin : kHer, 3, rein_.k);
  raus_.zaehler = rein_.zaehler = rein_.fenster = 0;
}

void Gespraech::rufe(uint32_t ich, uint32_t basis, const uint8_t key[32], const uint8_t zufall[8], uint32_t ms) {
  basis_ = false, ich_ = ich, partner_ = basis;
  memcpy(key_, key, 32);
  memcpy(zW_, zufall, 8);
  beginne(true);
  lage_ = Lage::Ruft;
  seit_ = gehoert_ = ms;
  letzter_ = ms - kRufAlle;
}

bool Gespraech::rufPaket(uint8_t art, const uint8_t* d, size_t n) {
  uint8_t p[kPaketMax];
  kopf(p, art, ich_, partner_, 0);
  memcpy(p + kKopf, d, n);
  pruefsumme(key_, p, kKopf + n, p + kKopf + n);
  return senden_(wer_, p, kKopf + n + kMac);
}

bool Gespraech::nimmAn(const uint8_t* d, size_t n, uint32_t ich, uint32_t tafflyn, const uint8_t key[32], const uint8_t zufall[8], uint32_t ms) {
  if (n != kKopf + 8 + kMac || d[3] != kRuf || u32(d + 4) != tafflyn || u32(d + 8) != ich) return false;
  uint8_t m[kMac];
  pruefsumme(key, d, n - kMac, m);
  if (!gleichKonstant(m, d + n - kMac, kMac)) return false;
  const bool laeuft = lage_ != Lage::Ruhe && lage_ != Lage::Fertig && lage_ != Lage::Fehler;
  // Derselbe Ruf noch einmal: Unser Bereit ging verloren
  const bool derselbe = laeuft && partner_ == tafflyn && !memcmp(zW_, d + kKopf, 8);
  if (!derselbe) {
    if (laeuft && partner_ != tafflyn) return false;
    // Ein alter, noch einmal abgespielter Ruf kommt bis hierher, aber nicht weiter: Ohne den Schlüssel passt das nächste Paket nicht
    // Ist die Antwort ganz hinaus, fehlt höchstens noch die letzte Quittung. Dann darf er schon das Nächste fragen
    const bool gesagt = lage_ == Lage::Zurueck && endeDa_ && naechstes_ == voll_;
    if (laeuft && lage_ != Lage::Hin && !gesagt) return false;
    if (laeuft && !gesagt && lueckenlos_ && ms - gehoert_ < 1500) return false;
    basis_ = true, ich_ = ich, partner_ = tafflyn;
    memcpy(key_, key, 32);
    memcpy(zW_, d + kKopf, 8);
    memcpy(zB_, zufall, 8);
    beginne(false);
    schluesselAus(key_, zB_, true);
    lage_ = Lage::Hin;
    seit_ = gehoert_ = letzter_ = ms;
  }
  uint8_t z[16];
  memcpy(z, zW_, 8);
  memcpy(z + 8, zB_, 8);
  rufPaket(kBereit, z, 16);
  return true;
}

bool Gespraech::paket(uint8_t art, const uint8_t* d, size_t n) {
  uint8_t p[kPaketMax];
  kopf(p, art, ich_, partner_, ++raus_.zaehler);
  if (n) memcpy(p + kKopf, d, n);
  strom(raus_.k, raus_.zaehler, p + kKopf, n);
  pruefsumme(raus_.k, p, kKopf + n, p + kKopf + n);
  ++zaehler.gesendet;
  return senden_(wer_, p, kKopf + n + kMac);
}

bool Gespraech::empfang(const uint8_t* d, size_t n, uint32_t ms) {
  uint32_t von, an;
  bool ruf;
  if (!lies(d, n, von, an, ruf)) return false;
  if (an != ich_ || von != partner_ || ruf || lage_ == Lage::Ruhe || lage_ == Lage::Fehler) return true;
  uint8_t m[kMac], b[kPaketMax];
  const size_t k = n - kKopf - kMac;
  if (d[3] == kBereit) {
    if (basis_ || lage_ != Lage::Ruft || k != 16 || memcmp(d + kKopf, zW_, 8)) return true;
    pruefsumme(key_, d, n - kMac, m);
    if (!gleichKonstant(m, d + n - kMac, kMac)) return ++zaehler.verworfen, true;
    schluesselAus(key_, d + kKopf + 8, false);
    lage_ = Lage::Hin;
    gehoert_ = ms;
    return true;
  }
  if (lage_ == Lage::Ruft) return true;
  pruefsumme(rein_.k, d, n - kMac, m);
  const uint32_t z = u32(d + 12);
  if (!gleichKonstant(m, d + n - kMac, kMac)) return ++zaehler.verworfen, true;
  if (z > rein_.zaehler) {
    const uint32_t w = z - rein_.zaehler;
    rein_.fenster = w >= 32 ? 1 : rein_.fenster << w | 1;
    rein_.zaehler = z;
  } else {
    const uint32_t alt = rein_.zaehler - z;
    if (alt >= 32 || rein_.fenster >> alt & 1) return ++zaehler.verworfen, true;
    rein_.fenster |= 1u << alt;
  }
  memcpy(b, d + kKopf, k);
  strom(rein_.k, z, b, k);
  gehoert_ = ms;
  switch (d[3]) {
    case kStueck: {
      if (k != 2 + kTon) break;
      const int i = static_cast<int>(u16(b));
      if (redet_) {  // Tafflyn: Die Antwort beginnt. Damit ist auch der Befehl angekommen
        if (basis_ || (lage_ != Lage::Hin && lage_ != Lage::Denkt) || !endeDa_) break;
        beginne(false);
        lage_ = Lage::Zurueck;
      }
      if (i >= kStuecke || i >= geholt_ + platz_ || !ton_ || da(i)) break;
      memcpy(stueck(i), b + 2, kTon);
      bit_[i / 32] |= 1u << (i % 32);
      if (i >= hoechstes_) hoechstes_ = i + 1;
      while (lueckenlos_ < hoechstes_ && da(lueckenlos_)) ++lueckenlos_;
      break;
    }
    case kEnde:
      if (k < 3 || k > 3 + kText) break;
      if (redet_) {  // Tafflyn: So lang wird die Antwort, und das steht drin
        if (basis_ || !endeDa_ || (lage_ != Lage::Hin && lage_ != Lage::Denkt)) break;
        beginne(false);
        lage_ = Lage::Zurueck;
      }
      gut_ = b[2];
      memcpy(text_, b + 3, k - 3);
      text_[k - 3] = 0;
      if (u16(b) <= static_cast<unsigned>(kStuecke)) gesamt_ = static_cast<int>(u16(b));
      quittung(ms);
      break;
    case kQuittung:
      if (k != 9 || !redet_) break;
      if (const int q = static_cast<int>(u16(b)); q >= bestaetigt_ && q <= naechstes_) {
        bestaetigt_ = q;
        gesehen_ = static_cast<int>(u16(b + 2));
        fehlt_ = ~u32(b + 4);
      }
      if (b[8] && endeDa_ && bestaetigt_ == voll_) lage_ = basis_ ? Lage::Fertig : lage_ == Lage::Hin ? Lage::Denkt : lage_;
      break;
    case kTschuess: lage_ = Lage::Fehler; break;
    default: break;  // kLebt
  }
  if (!redet_ && ganz() && lage_ != Lage::Fertig) {
    quittung(ms);
    if (!basis_) lage_ = Lage::Fertig;
    else if (lage_ == Lage::Hin) lage_ = Lage::Denkt;
  }
  return true;
}

void Gespraech::quittung(uint32_t ms) {
  uint8_t q[9];
  uint32_t m = 0;
  for (int i = 0; i < 32 && lueckenlos_ + i < hoechstes_; ++i) if (da(lueckenlos_ + i)) m |= 1u << i;
  u16(q, static_cast<unsigned>(lueckenlos_));
  u16(q + 2, static_cast<unsigned>(hoechstes_));
  u32(q + 4, m);
  q[8] = ganz();
  meldung_ = ms;
  paket(kQuittung, q, sizeof q);
}

void Gespraech::brichAb() {
  if (lage_ == Lage::Hin || lage_ == Lage::Denkt || lage_ == Lage::Zurueck) for (int i = 0; i < 3; ++i) paket(kTschuess, nullptr, 0);
  lage_ = Lage::Ruhe;
}

bool Gespraech::ton(const int16_t* pcm) {
  if (basis_ && lage_ == Lage::Denkt && !redet_) beginne(true), lage_ = Lage::Zurueck;
  if (!redet_ || !ton_ || endeDa_ || voll_ >= kStuecke || voll_ >= bestaetigt_ + platz_) return false;
  uint8_t* z = stueck(voll_);
  u16(z, static_cast<uint16_t>(adpcm_.wert));
  z[2] = adpcm_.stufe;
  adpcm_.packe(pcm, kWerte, z + 3);
  ++voll_;
  return true;
}

void Gespraech::ende(bool gut, const char* text) {
  if (basis_ && lage_ == Lage::Denkt && !redet_) beginne(true), lage_ = Lage::Zurueck;
  if (!redet_ || endeDa_) return;
  endeDa_ = true, gut_ = gut;
  size_t n = strlen(text);
  if (n > kText) for (n = kText; n && (text[n] & 0xC0) == 0x80;) --n;  // kein halbes Zeichen
  memcpy(text_, text, n);
  text_[n] = 0;
}

int Gespraech::hole(int16_t* pcm) {
  if (redet_ || !ton_) return 0;
  if (geholt_ < lueckenlos_) {
    const uint8_t* z = stueck(geholt_++);
    Adpcm a;
    a.wert = static_cast<int16_t>(u16(z));
    a.stufe = z[2] > 88 ? 88 : z[2];
    a.entpacke(z + 3, kWerte, pcm);
    return kWerte;
  }
  return ganz() ? -1 : 0;
}

void Gespraech::tick(uint32_t ms) {
  if (lage_ == Lage::Ruhe || lage_ == Lage::Fehler) return;
  if (lage_ == Lage::Ruft) {
    if (ms - seit_ > kRufMs) { lage_ = Lage::Fehler; return; }
    if (ms - letzter_ >= kRufAlle) letzter_ = ms, rufPaket(kRuf, zW_, 8);
    return;
  }
  if (lage_ == Lage::Fertig) return;
  if (ms - gehoert_ > kStilleMs) { lage_ = Lage::Fehler; return; }
  bool gesendet = false;
  if (redet_ && lage_ != Lage::Denkt) {
    // Zuerst Lücken, dann Neues. Höchstens zwei Pakete je Aufruf, damit der Kanal für andere frei bleibt
    int noch = 2;
    for (int i = 0; i < 32 && bestaetigt_ + i < naechstes_ && noch; ++i) {
      const int s = bestaetigt_ + i;
      const uint16_t her = static_cast<uint16_t>(ms - wann_[s % 64]);
      // Sicher verloren: Drüben kam schon Späteres an. Sonst erst, wenn lange nichts kam
      if (!(fehlt_ >> i & 1) || her < (s < gesehen_ ? kUnterwegs : 3 * kUnterwegs)) continue;
      uint8_t p[2 + kTon];
      u16(p, static_cast<unsigned>(s));
      memcpy(p + 2, stueck(s), kTon);
      wann_[s % 64] = static_cast<uint16_t>(ms);
      ++zaehler.nochmal, --noch, gesendet = true;
      paket(kStueck, p, sizeof p);
    }
    while (noch && naechstes_ < voll_ && naechstes_ < bestaetigt_ + kFenster) {
      uint8_t p[2 + kTon];
      u16(p, static_cast<unsigned>(naechstes_));
      memcpy(p + 2, stueck(naechstes_), kTon);
      wann_[naechstes_ % 64] = static_cast<uint16_t>(ms);
      // Quittiert ist es noch nicht
      if (naechstes_ - bestaetigt_ < 32) fehlt_ |= 1u << (naechstes_ - bestaetigt_);
      ++naechstes_, --noch, gesendet = true;
      if (!paket(kStueck, p, sizeof p)) break;
    }
    if (endeDa_ && (!meldung_ || ms - meldung_ >= (naechstes_ == voll_ ? kMeldeAlle : 4 * kMeldeAlle))) {
      uint8_t g[3 + kText];
      const size_t l = strlen(text_);
      u16(g, static_cast<unsigned>(voll_));
      g[2] = gut_;
      memcpy(g + 3, text_, l);
      meldung_ = ms, gesendet = true;
      paket(kEnde, g, 3 + l);
    }
  } else if (!redet_ && !ganz() && hoechstes_ && ms - meldung_ >= kMeldeAlle) {
    quittung(ms);
    gesendet = true;
  }
  if (gesendet) letzter_ = ms;
  else if (ms - letzter_ >= kLebtAlle) letzter_ = ms, paket(kLebt, nullptr, 0);
}

bool SatzEnde::block(float db, unsigned d) {
  const bool laut = db > grund_ + 9 && db > -55;
  alles_ += d;
  if (laut) laut_ += d, still_ = 0; else still_ += d;
  if (!laut && still_ > 200 && wartet_) laut_ = 0;  // ein Klacken ist noch kein Satz
  if (wartet_ && laut_ >= 150) wartet_ = false;
  if (alles_ >= 12000) return true;
  return wartet_ ? alles_ >= 5000 : still_ >= 750;
}

}  // namespace tafflyn::sprachfunk
