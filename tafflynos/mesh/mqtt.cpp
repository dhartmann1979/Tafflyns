// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
#include "mqtt.h"

#include <string.h>

enum : uint8_t { CONNECT = 0x10, CONNACK = 0x20, PUBLISH = 0x30, SUBSCRIBE = 0x82, PINGREQ = 0xC0, DISCONNECT = 0xE0 };

size_t Mqtt::text(size_t n, const void* s, size_t l) {  // hängt einen Text mit Länge an. Passt er nicht, wird n so groß, dass raus() ablehnt
  if (n + 2 + l > kSchreiben) return kSchreiben + 1;
  b_[n] = static_cast<uint8_t>(l >> 8), b_[n + 1] = static_cast<uint8_t>(l);
  memcpy(b_ + n + 2, s, l);
  return n + 2 + l;
}
size_t Mqtt::text(size_t n, const char* s) { return text(n, s, strlen(s)); }

bool Mqtt::raus(uint8_t art, size_t n) {
  if (!l_ || n > kSchreiben) return false;
  size_t rest = n - 5, k = 0;
  uint8_t kopf[5] = {art};
  do kopf[++k] = static_cast<uint8_t>((rest & 127) | (rest > 127 ? 128 : 0)), rest >>= 7; while (rest);
  uint8_t* ab = b_ + 4 - k;
  memcpy(ab, kopf, k + 1);
  if (l_->schreibe(ab, static_cast<int>(n - 4 + k))) return true;
  ende(Stand::Aus);
  return false;
}

void Mqtt::ende(Stand s) {
  stand_ = s;
  if (l_) l_->trenne();
  l_ = nullptr;
}

void Mqtt::beende() {
  if (da()) raus(DISCONNECT, 5);
  ende(Stand::Aus);
}

void Mqtt::beginne(Leitung& l, const Anmeldung& a, uint32_t ms) {
  l_ = &l;
  lage_ = 0;
  gehoert_ = frage_ = ms;
  stand_ = Stand::Wartet;
  size_t n = text(5, "MQTT");
  b_[n++] = 4;
  b_[n++] = static_cast<uint8_t>(0x02 | (a.nutzer[0] ? 0x80 : 0) | (a.nutzer[0] && a.passwort[0] ? 0x40 : 0) | (a.willeThema[0] ? 0x04 | (a.willeBleibt ? 0x20 : 0) : 0));
  b_[n++] = 0, b_[n++] = kHalten;
  n = text(n, a.kennung);
  if (a.willeThema[0]) n = text(text(n, a.willeThema), a.wille);
  if (a.nutzer[0]) n = text(n, a.nutzer);
  if (a.nutzer[0] && a.passwort[0]) n = text(n, a.passwort);
  if (!raus(CONNECT, n)) ende(Stand::Aus);
}

bool Mqtt::abonniere(const char* thema) {
  if (!da()) return false;
  if (!++nr_) nr_ = 1;
  b_[5] = static_cast<uint8_t>(nr_ >> 8), b_[6] = static_cast<uint8_t>(nr_);
  size_t n = text(7, thema);
  if (n >= kSchreiben) return false;
  b_[n++] = 0;
  return raus(SUBSCRIBE, n);
}

bool Mqtt::sende(const char* thema, const void* d, size_t m, bool bleibt) {
  if (!da()) return false;
  const size_t n = text(5, thema);
  if (n + m > kSchreiben) return false;
  memcpy(b_ + n, d, m);
  return raus(static_cast<uint8_t>(PUBLISH | bleibt), n + m);
}

void Mqtt::paket(uint8_t art) {
  const size_t n = len_;
  if ((art & 0xF0) == CONNACK) {
    if (stand_ != Stand::Wartet || n != 2) return ende(Stand::Aus);
    if (e_[1]) return ende(e_[1] == 4 || e_[1] == 5 ? Stand::Abgelehnt : Stand::Aus);
    stand_ = Stand::Da;
  } else if ((art & 0xF0) == PUBLISH && f_ && da() && n >= 2) {
    const size_t t = static_cast<size_t>(e_[0] << 8 | e_[1]), ab = 2 + t + (art & 6 ? 2 : 0);
    if (t >= kThema || ab > n) return;
    char thema[kThema];
    memcpy(thema, e_ + 2, t);
    thema[t] = 0;
    f_(wer_, thema, e_ + ab, n - ab);
  }
}

void Mqtt::takt(uint32_t ms) {
  if (stand_ != Stand::Wartet && stand_ != Stand::Da) return;
  if (!l_ || !l_->verbunden()) return ende(Stand::Aus);
  uint8_t z[256];
  for (int n; l_ && l_->verbunden() && (n = l_->lies(z, sizeof z)) > 0;) {
    gehoert_ = ms;
      for (int i = 0; i < n && l_;) {
      if (!lage_) { art_ = z[i++], len_ = da_ = 0, lage_ = 1; continue; }
      if (lage_ < 5) {
        const uint8_t b = z[i++];
        len_ |= static_cast<uint32_t>(b & 127) << 7 * (lage_ - 1);
        if (b & 128) { if (++lage_ == 5) return ende(Stand::Aus); continue; }
        lage_ = len_ ? 5 : 0;
        if (!len_) paket(art_);
        continue;
      }
      // Zu große Nachrichten werden überlesen
      const uint32_t fehlt = len_ - da_, k = fehlt < static_cast<uint32_t>(n - i) ? fehlt : static_cast<uint32_t>(n - i);
      if (len_ <= kLesen) memcpy(e_ + da_, z + i, k);
      da_ += k, i += static_cast<int>(k);
      if (da_ == len_) { lage_ = 0; if (len_ <= kLesen) paket(art_); }
    }
  }
  if (!l_) return;
  if (ms - gehoert_ > (da() ? 45000u : 15000u)) return ende(Stand::Aus);
  // Auch wer viel sendet, fragt nach: Nur so fällt eine tote Verbindung auf
  if (da() && ms - frage_ > 20000) { frage_ = ms; raus(PINGREQ, 5); }
}
