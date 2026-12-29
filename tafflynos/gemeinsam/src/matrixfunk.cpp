// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
#include "tafflyn/matrixfunk.hpp"

#include <string.h>

#include "tafflyn/crypto.hpp"

namespace tafflyn {

namespace {
constexpr size_t kTtl = 4;
constexpr uint32_t kNochmal = 1000, kSelten = 10000;  // nach zehn vergeblichen Versuchen
constexpr size_t kFw = 16;

uint16_t u16(const uint8_t* p) { return static_cast<uint16_t>(p[0] | p[1] << 8); }
uint32_t u32(const uint8_t* p) { return u16(p) | static_cast<uint32_t>(u16(p + 2)) << 16; }
void w16(uint8_t* p, uint32_t v) { p[0] = static_cast<uint8_t>(v), p[1] = static_cast<uint8_t>(v >> 8); }
void w32(uint8_t* p, uint32_t v) { w16(p, v), w16(p + 2, v >> 16); }

size_t fertig(uint8_t* d, uint8_t art, uint32_t von, uint32_t an, uint16_t nr, size_t laenge, const Gruppenschluessel& g) {
  memset(d, 0, kPaketKopf);
  d[0] = 'A', d[1] = 'L', d[2] = 1, d[3] = art;
  w16(d + 6, kMatrixNetzId), w32(d + 8, von), w16(d + 12, nr), d[15] = 1, w32(d + 20, an);
  d[24] = static_cast<uint8_t>(laenge);
  g.siegel(d, kPaketKopf + laenge, d + kPaketKopf + laenge);
  return kPaketKopf + laenge + kPaketMac;
}
bool meins(const uint8_t* d, size_t n, uint8_t art) { return n >= kPaketKopf + kPaketMac && d[3] == art && u16(d + 6) == kMatrixNetzId; }
}  // namespace

void UhrEinstellung::packe(uint8_t* p) const {
  p[0] = hell, p[1] = von, p[2] = bis, p[3] = zeigt;
  p[4] = static_cast<uint8_t>((nachtAus ? 1 : 0) | (gedreht ? 2 : 0) | (ernst ? 4 : 0));
}
bool UhrEinstellung::lies(const uint8_t* p) {
  UhrEinstellung x;
  x.hell = p[0], x.von = p[1], x.bis = p[2], x.zeigt = p[3], x.nachtAus = p[4] & 1, x.gedreht = p[4] & 2, x.ernst = p[4] & 4;
  if (!x.gueltig()) return false;
  *this = x;
  return true;
}

void Gruppenschluessel::setze(const char* passwort) {
  memcpy(s_, "DIY-ALF/", 8);
  const size_t n = strnlen(passwort, sizeof s_ - 8);
  memcpy(s_ + 8, passwort, n);
  n_ = 8 + n;
  uint32_t h = 2166136261u;                 // fnv1a
  for (size_t i = 0; i < n_; ++i) h = (h ^ s_[i]) * 16777619u;
  netz_ = static_cast<uint16_t>(h);
}
void Gruppenschluessel::siegel(const uint8_t* d, size_t n, uint8_t mac[kPaketMac]) const {
  static const uint8_t null = 0;            // ttl ändert sich unterwegs und zählt als 0
  uint8_t voll[32];
  HmacSha256 h(s_, n_);
  h.update(d, kTtl);
  h.update(&null, 1);
  h.update(d + kTtl + 1, n - kTtl - 1);
  h.final(voll);
  memcpy(mac, voll, kPaketMac);
}
bool Gruppenschluessel::echt(const uint8_t* d, size_t n) const {
  if (n < kPaketKopf + kPaketMac || n > 250 || d[0] != 'A' || d[1] != 'L' || d[2] != 1 || kPaketKopf + d[24] + kPaketMac != n) return false;
  uint8_t mac[kPaketMac];
  siegel(d, n - kPaketMac, mac);
  return gleichKonstant(mac, d + n - kPaketMac, kPaketMac);
}

// ---------------------------------------------------------------- Pakete. Neue Felder nur hinten anhängen

size_t baue(uint8_t* ziel, const UhrStand& s, uint16_t nr, const Gruppenschluessel& g) {
  uint8_t* p = ziel + kPaketKopf;
  const size_t f = strnlen(s.fw, kFw - 1);
  w32(p, s.basis), w32(p + 4, s.frage), s.e.packe(p + 8);
  p[13] = static_cast<uint8_t>(f);
  memcpy(p + 14, s.fw, f);
  return fertig(ziel, kMatrixStand, s.uhr, s.basis, nr, 14 + f, g);
}
size_t baue(uint8_t* ziel, const UhrSetze& s, uint16_t nr, const Gruppenschluessel& g) {
  uint8_t* p = ziel + kPaketKopf;
  w32(p, s.frage), s.e.packe(p + 4);
  p[9] = s.blinken;
  return fertig(ziel, kMatrixSetze, s.basis, s.uhr, nr, 10, g);
}
bool lies(const uint8_t* d, size_t n, const Gruppenschluessel& g, UhrStand& s) {
  if (!meins(d, n, kMatrixStand) || !g.echt(d, n)) return false;
  const uint8_t* p = d + kPaketKopf;
  const size_t l = d[24];
  UhrStand x;
  x.uhr = u32(d + 8);
  if (!x.uhr || l < 14 || p[13] >= kFw || 14u + p[13] > l || !x.e.lies(p + 8)) return false;
  x.basis = u32(p), x.frage = u32(p + 4);
  for (size_t i = 0; i < p[13]; ++i) x.fw[i] = p[14 + i] >= 0x20 && p[14 + i] < 0x7F ? static_cast<char>(p[14 + i]) : '?';
  s = x;
  return true;
}
bool lies(const uint8_t* d, size_t n, const Gruppenschluessel& g, UhrSetze& s) {
  if (!meins(d, n, kMatrixSetze) || !g.echt(d, n) || d[24] < 10) return false;
  const uint8_t* p = d + kPaketKopf;
  UhrSetze x;
  if (!x.e.lies(p + 4)) return false;
  x.basis = u32(d + 8), x.uhr = u32(d + 20), x.frage = u32(p), x.blinken = p[9] & 1;
  s = x;
  return true;
}

// ---------------------------------------------------------------- Basis

MatrixUhren::Uhr* MatrixUhren::such(uint32_t id) {
  for (size_t i = 0; i < n_; ++i) if (u_[i].id == id) return &u_[i];
  return nullptr;
}

bool MatrixUhren::paket(const uint8_t* d, size_t n, uint32_t ms) {
  if (!meins(d, n, kMatrixStand) && !meins(d, n, kMatrixSetze)) return false;
  UhrStand s;
  if (!ich_ || !lies(d, n, schluessel, s)) return true;
  Uhr* u = such(s.uhr);
  if (s.basis != ich_) {                    // sie folgt jetzt einer anderen Basis
    if (u) entferne(s.uhr);
    return true;
  }
  bool anders = false, merken = false;
  if (!u) {
    if (n_ == kMax) {                       // voll: Platz macht nur eine, die nicht mehr da ist
      size_t i = 0;
      while (i < n_ && u_[i].da(ms)) ++i;
      if (i == n_) return true;
      entferne(u_[i].id);
    }
    u = &u_[n_++];
    *u = Uhr();
    u->id = s.uhr;
    u->soll = s.e;
    anders = merken = true;
  }
  anders |= !u->da(ms);
  if (u->gesendet && s.frage != u->frage) u->blinken = false;  // angekommen
  u->gehoert = true, u->ms = ms, u->frage = s.frage;
  if (strcmp(u->fw, s.fw)) memcpy(u->fw, s.fw, sizeof u->fw), anders = merken = true;
  if (!(u->ist == s.e)) u->ist = s.e, anders = merken = true;
  if (!u->offen) u->soll = s.e;             // an der Uhr selbst geändert
  else if (u->soll == s.e) u->offen = false, anders = merken = true;
  if (!u->offen && !u->blinken) u->versuche = 0, u->gesendet = 0;
  if (anders) ++fassung_;
  sichern_ |= merken;
  return true;
}

size_t MatrixUhren::tick(uint32_t ms, uint8_t* ziel) {
  for (size_t i = 0; i < n_; ++i) {
    Uhr& u = u_[i];
    if (!(u.offen || u.blinken) || !u.da(ms)) continue;
    if (u.gesendet && ms - u.gesendet < (u.versuche < 10 ? kNochmal : kSelten)) continue;
    if (u.versuche >= 10) u.blinken = false;  // wer jetzt noch blinkt, sucht keiner mehr
    if (!u.offen && !u.blinken) continue;
    u.gesendet = ms ? ms : 1, ++u.versuche;
    UhrSetze s;
    s.basis = ich_, s.uhr = u.id, s.frage = u.frage, s.e = u.soll, s.blinken = u.blinken;
    return baue(ziel, s, ++nr_, schluessel);
  }
  return 0;
}

bool MatrixUhren::setze(uint32_t id, const UhrEinstellung& e) {
  Uhr* u = such(id);
  if (!u || !e.gueltig()) return false;
  if (u->soll == e) return true;
  u->soll = e, u->offen = !(u->ist == e), u->versuche = 0, u->gesendet = 0;
  ++fassung_, sichern_ = true;
  return true;
}
bool MatrixUhren::finde(uint32_t id, uint32_t ms) {
  Uhr* u = such(id);
  if (!u || !u->da(ms)) return false;
  u->blinken = true, u->versuche = 0, u->gesendet = 0;
  return true;
}
bool MatrixUhren::entferne(uint32_t id) {
  Uhr* u = such(id);
  if (!u) return false;
  for (Uhr* e = u_ + --n_; u != e; ++u) *u = u[1];
  ++fassung_, sichern_ = true;
  return true;
}

size_t MatrixUhren::packe(uint8_t* ziel) const {
  uint8_t* p = ziel;
  for (size_t i = 0; i < n_; ++i) {
    const Uhr& u = u_[i];
    w32(p, u.id), memcpy(p + 4, u.fw, kFw), u.ist.packe(p + 20), u.soll.packe(p + 25), p[30] = u.offen;
    p += kBytes / kMax;
  }
  return static_cast<size_t>(p - ziel);
}
void MatrixUhren::lade(const uint8_t* p, size_t n) {
  n_ = 0;
  for (; n >= kBytes / kMax && n_ < kMax; p += kBytes / kMax, n -= kBytes / kMax) {
    Uhr u;
    u.id = u32(p);
    if (!u.id || such(u.id) || !u.ist.lies(p + 20) || !u.soll.lies(p + 25)) continue;
    memcpy(u.fw, p + 4, kFw);
    u.fw[kFw - 1] = 0;
    u.offen = p[30];
    u_[n_++] = u;
  }
  ++fassung_;
}

}  // namespace tafflyn
