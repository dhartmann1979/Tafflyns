// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
#include "fern.h"

#include <bearssl.h>
#include <string.h>
#include <tafflyn/crypto.hpp>

namespace {
const char kZeichen[] = "ABCDEFGHJKLMNPQRSTUVWXYZ23456789";  // ohne I, O, 0 und 1
constexpr uint32_t kMeldeMs = 600000, kNochmalMs = 4000, kFortMs = 1500000, kUhr = 120;
uint32_t lies32(const uint8_t* p) { return p[0] | p[1] << 8 | p[2] << 16 | static_cast<uint32_t>(p[3]) << 24; }
uint8_t* leg32(uint8_t* p, uint32_t v) { for (int i = 0; i < 4; ++i) *p++ = static_cast<uint8_t>(v >> 8 * i); return p; }
Fern::Eintrag eintrag(const uint8_t* p) { return {lies32(p), lies32(p + 4), lies32(p + 8), lies32(p + 12) & 0xFFFFFF, (p[15] & 1) != 0}; }
uint8_t* schreib(uint8_t* p, const Fern::Eintrag& e) { return leg32(leg32(leg32(leg32(p, e.kennung), e.fassung), e.zeit), (e.bytes & 0xFFFFFF) | (e.app ? 1u << 24 : 0)); }
bool gleich(const Fern::Eintrag& a, const Fern::Eintrag& b) { return a.kennung == b.kennung && a.fassung == b.fassung && a.zeit == b.zeit && a.bytes == b.bytes; }
}  // namespace

Fern::Fern(Haus& h, uint32_t id, const char* name) : h_(h), id_(id) {
  strncpy(name_, name, sizeof name_ - 1);
  name_[sizeof name_ - 1] = 0;
}

void Fern::neuerCode(const uint8_t* r, char* z) {
  uint32_t v = 0;
  int bits = 0;
  for (int i = 0; i < kCode; ++i) {
    if (bits < 5) v = v << 8 | *r++, bits += 8;
    bits -= 5;
    if (i && i % 4 == 0) *z++ = '-';
    *z++ = kZeichen[v >> bits & 31];
  }
  *z = 0;
}
bool Fern::ordne(const char* c, char* z) {
  int n = 0;
  for (; *c; ++c) {
    char k = *c;
    if (k == '-' || k == ' ') continue;
    if (k >= 'a' && k <= 'z') k = static_cast<char>(k - 32);
    if (n == kCode || !strchr(kZeichen, k)) return false;
    if (n && n % 4 == 0) *z++ = '-';
    *z++ = k, ++n;
  }
  *z = 0;
  return n == kCode;
}

bool Fern::code(const char* c) {
  char z[kCode + kCode / 4 + 1];
  delete[] puffer_, puffer_ = nullptr;
  an_ = false, n_ = wn_ = 0, gemeldet_ = 0, treff_[0] = 0;
  if (!*c || !ordne(c, z)) return !*c;
  uint8_t t[32];
  const auto aus = [&z](const char* was, uint8_t* ziel) { tafflyn::hmacSha256(reinterpret_cast<const uint8_t*>(z), strlen(z), reinterpret_cast<const uint8_t*>(was), strlen(was), ziel); };
  aus("tafflyn-abgleich inhalt", inhalt_), aus("tafflyn-abgleich siegel", siegel_), aus("tafflyn-abgleich treffpunkt", t);
  for (int i = 0; i < 32; ++i) treff_[i] = "0123456789abcdef"[i & 1 ? t[i / 2] & 15 : t[i / 2] >> 4];
  treff_[32] = 0;
  return an_ = true;
}

void Fern::siegel(const uint8_t* p, size_t n, uint8_t* z) const { tafflyn::hmacSha256(siegel_, 32, p, n, z); }
void Fern::mische(const uint8_t* kopf, uint8_t* d, size_t n) const {
  // 12 Byte aus Uhrzeit und Zufall, dazu der Absender im Zähler: Kein Strom kommt zweimal vor
  br_aes_ct_ctr_keys k;
  br_aes_ct_ctr_init(&k, inhalt_, 32);
  br_aes_ct_ctr_run(&k, kopf + 12, 0, d, n);
}

void Fern::raus(uint8_t art, uint32_t an, uint8_t wege, const uint8_t* d, size_t n) {
  uint8_t p[kPaket], m[32];
  if (n > kInhalt || !uhr_) return;
  memcpy(p, "AG1", 3), p[3] = art;
  leg32(leg32(leg32(p + 4, id_), an), uhr_);
  h_.zufall(p + 16, 8);
  memcpy(p + kKopf, d, n);
  mische(p, p + kKopf, n);
  siegel(p, kKopf + n, m);
  memcpy(p + kKopf + n, m, kSiegel);
  h_.sende(wege, p, kKopf + n + kSiegel);
}

// Einmal für das Heimnetz mit Standort, einmal für den Server ohne
void Fern::vorstellen(uint32_t an, uint8_t wege) {
  uint8_t d[kInhalt];
  for (uint8_t w = Heimnetz; w <= Server; w = static_cast<uint8_t>(w << 1)) {
    if (!(wege & w)) continue;
    const size_t l = strlen(name_);
    d[0] = static_cast<uint8_t>(l);
    memcpy(d + 1, name_, l);
    raus(Hallo, an, w, d, 1 + l + h_.wahl(w == Heimnetz, d + 1 + l, sizeof d - 1 - l));
  }
  Eintrag e[kListe];
  const int n = h_.liste(e, kListe);
  uint8_t* z = d;
  for (int i = 0; i < n; ++i) z = schreib(z, e[i]);
  raus(Liste, an, wege, d, static_cast<size_t>(z - d));
}

Fern::Basis* Fern::wer(uint32_t id) {
  for (int i = 0; i < n_; ++i) if (b_[i].id == id) return &b_[i];
  return nullptr;
}

void Fern::takt(uint32_t ms, uint32_t uhr) {
  uhr_ = uhr;
  if (!an_ || !uhr) return;
  for (int i = n_; i--;) if (ms - b_[i].gehoert > kFortMs) b_[i] = b_[--n_];
  Eintrag e[kListe];
  uint32_t s = 1;
  for (int i = 0, n = h_.liste(e, kListe); i < n; ++i) s = s * 31 + (e[i].kennung ^ e[i].zeit ^ e[i].fassung << 20);
  // Neues wird gleich gemeldet, höchstens alle 20 Sekunden
  if (!gemeldet_ || s != summe_) nochmal_ = 3;
  if (!gemeldet_ || ms - gemeldet_ > (nochmal_ ? 20000 : kMeldeMs)) {
    gemeldet_ = ms ? ms : 1, summe_ = s;
    if (nochmal_) --nochmal_;
    vorstellen(0, Heimnetz | Server);
  }
  weiter(ms);
}

void Fern::weiter(uint32_t ms) {
  if (puffer_) {
    if (ms - gefragt_ < kNochmalMs) return;
    if (++versuche_ < 8) return frage(ms);
    delete[] puffer_, puffer_ = nullptr;  // dann beim nächsten Melden
  }
  while (wn_) {
    jetzt_ = w_[0];
    memmove(w_, w_ + 1, static_cast<size_t>(--wn_) * sizeof *w_);
    if (!h_.fehlt(jetzt_.e) || !(puffer_ = new uint8_t[jetzt_.e.bytes])) continue;  // inzwischen von woanders gekommen
    da_ = 0, versuche_ = 0;
    return frage(ms);
  }
}
void Fern::frage(uint32_t ms) {
  uint8_t d[20];
  leg32(schreib(d, jetzt_.e), da_);
  gefragt_ = ms;
  raus(Frage, jetzt_.von, jetzt_.weg, d, sizeof d);
}

void Fern::empfang(uint8_t weg, const uint8_t* p, size_t n, uint32_t ms, uint32_t uhr) {
  if (!an_ || !uhr || n < kKopf + kSiegel || n > kPaket || memcmp(p, "AG1", 3)) return;
  uhr_ = uhr;
  const uint32_t von = lies32(p + 4), an = lies32(p + 8);
  const int32_t alt = static_cast<int32_t>(uhr - lies32(p + 12));
  if (von == id_ || (an && an != id_) || alt > static_cast<int32_t>(kUhr) || alt < -static_cast<int32_t>(kUhr)) return;
  uint8_t m[32], d[kInhalt];
  n -= kSiegel;
  siegel(p, n, m);
  if (!tafflyn::gleichKonstant(m, p + n, kSiegel)) return;
  n -= kKopf;
  memcpy(d, p + kKopf, n);
  mische(p, d, n);
  Basis* b = wer(von);
  switch (p[3]) {
    case Hallo: {
      if (!n || d[0] > 32 || d[0] >= n + 0u + 1) return;
      const size_t l = d[0];
      if (1 + l > n) return;
      const bool neu = !b;
      if (neu) {
        if (n_ == kBasen) return;
        *(b = &b_[n_++]) = Basis();
        b->id = von;
      }
      memcpy(b->name, d + 1, l), b->name[l] = 0;
      b->gehoert = ms;
      if (neu || weg == Heimnetz) b->weg = weg;
      h_.wahlDa(d + 1 + l, n - 1 - l, weg == Heimnetz);
      if (neu) vorstellen(von, weg);  // sie soll nicht zehn Minuten auf uns warten
      return;
    }
    case Liste: {
      if (!b || n % 16) return;
      if (b->weg == Heimnetz && weg == Server && ms - b->gehoert < 5000) return;  // kam eben schon auf dem kurzen Weg
      bool alles = true;
      for (size_t i = 0; i < n; i += 16) {
        const Eintrag e = eintrag(d + i);
        if (!e.bytes || e.bytes > kMax || !h_.fehlt(e)) continue;
        alles = false;
        if (puffer_ && gleich(jetzt_.e, e)) continue;
        int k = 0;
        while (k < wn_ && w_[k].e.kennung != e.kennung) ++k;
        // Haben zwei Basen einen, zählt der neuere
        if (k < wn_ && (w_[k].e.fassung > e.fassung || (w_[k].e.fassung == e.fassung && w_[k].e.zeit >= e.zeit))) continue;
        if (k == kListe) continue;
        w_[k] = {e, von, weg};
        if (k == wn_) ++wn_;
      }
      if (alles) b->fertig = ms ? ms : 1;
      return weiter(ms);
    }
    case Frage: {
      if (n != 20) return;
      const Eintrag e = eintrag(d);
      const uint32_t ab = lies32(d + 16);
      Eintrag l[kListe];
      for (int i = 0, z = h_.liste(l, kListe); i < z; ++i) {
        if (!gleich(l[i], e) || ab >= e.bytes) continue;
        const size_t k = e.bytes - ab < kStueck ? e.bytes - ab : kStueck;
        if (h_.lies(e.kennung, ab, d + 20, k)) raus(Stueck, von, weg, d, 20 + k);
        return;
      }
      return;
    }
    case Stueck: {
      if (n <= 20 || !puffer_ || von != jetzt_.von || !gleich(eintrag(d), jetzt_.e) || lies32(d + 16) != da_ || n - 20 > jetzt_.e.bytes - da_) return;
      memcpy(puffer_ + da_, d + 20, n - 20);
      da_ += static_cast<uint32_t>(n - 20), versuche_ = 0;
      if (da_ < jetzt_.e.bytes) return frage(ms);
      fertig();
      if (!wn_ && b) b->fertig = ms ? ms : 1;
      return weiter(ms);
    }
    default: return;
  }
}
void Fern::fertig() {
  uint8_t* p = puffer_;
  puffer_ = nullptr;
  h_.nimm(jetzt_.e, p);
  delete[] p;
}
