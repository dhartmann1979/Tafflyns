// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
// Abgleich zwischen TafflynOS und TafflynOS Mini über den MQTT-Server von TafflynMesh (docs/65-abgleich.md). Es fahren dieselben Fragen
// und Antworten wie über POST /api/uhr, in Pakete zerlegt. Beide Seiten benutzen diese Datei. Themen unter tafflyn/mesh/<Brücke>/mini/<Kennung>:
// „hin“ zur Mini, „her“ von ihr, „da“ vom Server gemerkt.
//   Paket: „M1“ | Art (h/r) | Lauf (4) | Unixzeit (4) | Nr | von | Status (2) | Stück | Siegel (8, HMAC mit dem Geheimwort und der Kennung der Mini)
//   Text:  Kopplung (4, null = offen, nur beim Koppeln) | Zufall (8) | JSON, verschlüsselt mit dem Schlüssel der Kopplung
// Das Siegel hält Fremde vom Server fern. Wer an derselben Brücke steht, kennt es, liest aber nichts und darf nichts: Das regelt die Kopplung.
#pragma once

#include <cstdint>
#include <string.h>

#include "tafflyn/crypto.hpp"

namespace tafflyn::minitunnel {

constexpr size_t kStueck = 800, kVorn = 15, kSiegel = 8, kPaket = kVorn + kStueck + kSiegel, kKopf = 12;
constexpr uint32_t kAlterS = 120;

struct Paket {
  char art = 'h';
  uint32_t lauf = 0, zeit = 0;
  uint8_t nr = 0, von = 1;
  uint16_t status = 0;
  const uint8_t* d = nullptr;
  size_t n = 0;
};

inline void siegle(const char* geheim, const char* mini, const uint8_t* d, size_t n, uint8_t z[32]) {
  Sha256 s;
  uint8_t k[32];
  s.update("TafflynMesh-Mini", 16), s.update(geheim, strlen(geheim)), s.final(k);
  HmacSha256 h(k, sizeof k);
  h.update(mini, 8), h.update(d, n), h.final(z);
}
inline void schreib32(uint8_t* z, uint32_t v) { for (int i = 0; i < 4; ++i) z[i] = static_cast<uint8_t>(v >> 8 * i); }
inline uint32_t lies32(const uint8_t* d) { return d[0] | d[1] << 8 | d[2] << 16 | static_cast<uint32_t>(d[3]) << 24; }

// Stück nr von text. z fasst kPaket. Gibt die Länge zurück
inline size_t packe(const char* geheim, const char* mini, Paket p, const uint8_t* text, size_t n, uint8_t* z) {
  const size_t ab = p.nr * kStueck, m = n - ab < kStueck ? n - ab : kStueck;
  z[0] = 'M', z[1] = '1', z[2] = static_cast<uint8_t>(p.art);
  schreib32(z + 3, p.lauf), schreib32(z + 7, p.zeit);
  z[11] = p.nr, z[12] = static_cast<uint8_t>((n + kStueck - 1) / kStueck);
  z[13] = static_cast<uint8_t>(p.status), z[14] = static_cast<uint8_t>(p.status >> 8);
  memcpy(z + kVorn, text + ab, m);
  uint8_t s[32];
  siegle(geheim, mini, z, kVorn + m, s);
  memcpy(z + kVorn + m, s, kSiegel);
  return kVorn + m + kSiegel;
}
inline bool lies(const char* geheim, const char* mini, char art, const uint8_t* b, size_t n, uint32_t uhr, Paket& p) {
  if (n <= kVorn + kSiegel || n > kPaket || b[0] != 'M' || b[1] != '1' || b[2] != static_cast<uint8_t>(art)) return false;
  uint8_t s[32];
  siegle(geheim, mini, b, n - kSiegel, s);
  if (!gleichKonstant(s, b + n - kSiegel, kSiegel)) return false;
  p.art = art, p.lauf = lies32(b + 3), p.zeit = lies32(b + 7), p.nr = b[11], p.von = b[12];
  p.status = static_cast<uint16_t>(b[13] | b[14] << 8), p.d = b + kVorn, p.n = n - kVorn - kSiegel;
  return uhr - p.zeit + kAlterS <= 2 * kAlterS && p.nr < p.von && (p.n == kStueck || p.nr + 1 == p.von);
}

// Setzt einen Text zusammen. MQTT hält die Reihenfolge, fehlt also etwas, ist der ganze Text verloren
class Sammler {
 public:
  Sammler(uint8_t* z, size_t max) : z_(z), max_(max) {}
  bool nimm(const Paket& p) {  // true = vollständig, n() Byte
    if (!p.nr) lauf_ = p.lauf, da_ = 0, von_ = p.von;
    else if (p.lauf != lauf_ || p.nr != da_ || p.von != von_) return false;
    if (p.nr * kStueck + p.n > max_) return von_ = 0, false;
    memcpy(z_ + p.nr * kStueck, p.d, p.n);
    n_ = p.nr * kStueck + p.n;
    return ++da_ == von_;
  }
  size_t n() const { return n_; }
  uint32_t lauf() const { return lauf_; }

 private:
  uint8_t* z_;
  size_t max_, n_ = 0;
  uint32_t lauf_ = 0;
  uint8_t da_ = 0, von_ = 0;
};

// Verschlüsselt und entschlüsselt: HMAC-SHA256 als Schlüsselstrom. Je Richtung ein eigener Schlüssel, der Zufall ist jedes Mal neu
inline void strom(const uint8_t kopplung[32], char art, const uint8_t zufall[8], uint8_t* d, size_t n) {
  uint8_t k[32], b[32], z[12];
  hmacSha256(kopplung, 32, reinterpret_cast<const uint8_t*>(art == 'h' ? "mini-mqtt-hin" : "mini-mqtt-her"), 13, k);
  memcpy(z, zufall, 8);
  for (size_t i = 0; i < n; ++i) {
    if (i % 32 == 0) schreib32(z + 8, static_cast<uint32_t>(i / 32)), hmacSha256(k, 32, z, sizeof z, b);
    d[i] ^= b[i % 32];
  }
}

}  // namespace tafflyn::minitunnel
