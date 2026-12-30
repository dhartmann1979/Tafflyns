// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
#include "tafflyn/draht.hpp"

#include <string.h>

#include "tafflyn/crypto.hpp"
#include "tafflyn/x25519.hpp"

namespace tafflyn::draht {

namespace {
constexpr uint8_t kFassung = 1;
void u32(uint8_t* p, uint32_t v) { for (int i = 0; i < 4; ++i) p[i] = static_cast<uint8_t>(v >> (8 * i)); }
uint32_t u32(const uint8_t* p) { return p[0] | p[1] << 8 | p[2] << 16 | static_cast<uint32_t>(p[3]) << 24; }
void mit(uint8_t aus[32], const Schluessel& s, const char* wort) { hmacSha256(s.k, 32, reinterpret_cast<const uint8_t*>(wort), strlen(wort), aus); }
size_t text(uint8_t* z, const char* t, size_t max) {
  size_t n = strnlen(t, max);
  z[0] = static_cast<uint8_t>(n);
  memcpy(z + 1, t, n);
  return n + 1;
}
bool text(const uint8_t*& p, const uint8_t* ende, char* t, size_t max) {
  if (p >= ende) return false;
  const size_t n = *p++;
  if (n > max || n > static_cast<size_t>(ende - p)) return false;
  for (size_t i = 0; i < n; ++i) t[i] = p[i] < 32 ? '?' : static_cast<char>(p[i]);  // landet auf Webseiten und Displays
  t[n] = 0;
  p += n;
  return true;
}
}  // namespace

bool lies(const uint8_t* p, size_t n, Paket& aus) {
  if (n < kKopf || n > kPaketMax || p[0] != 'T' || p[1] != 'D' || p[2] != kFassung) return false;
  aus.art = static_cast<Art>(p[3]);
  memcpy(aus.von, p + 4, 6);
  aus.daten = p + kKopf;
  aus.n = n - kKopf;
  return true;
}

size_t baue(uint8_t* z, Art art, const uint8_t von[6], const void* daten, size_t n) {
  z[0] = 'T', z[1] = 'D', z[2] = kFassung, z[3] = static_cast<uint8_t>(art);
  memcpy(z + 4, von, 6);
  if (n) memcpy(z + kKopf, daten, n);
  return kKopf + n;
}

void dateiKopf(uint8_t z[kDateiKopf], const DateiStueck& s) {
  z[0] = static_cast<uint8_t>(s.nr), z[1] = static_cast<uint8_t>(s.nr >> 8), z[2] = static_cast<uint8_t>(s.status), z[3] = static_cast<uint8_t>(s.status >> 8);
  u32(z + 4, s.gesamt), u32(z + 8, s.stelle);
}
bool liesDatei(const uint8_t* p, size_t n, DateiStueck& a) {
  if (n < kDateiKopf) return false;
  a.nr = static_cast<uint16_t>(p[0] | p[1] << 8), a.status = static_cast<uint16_t>(p[2] | p[3] << 8);
  a.gesamt = u32(p + 4), a.stelle = u32(p + 8), a.daten = p + kDateiKopf, a.n = n - kDateiKopf;
  return true;
}

size_t baueHier(uint8_t* z, const uint8_t von[6], const Hier& h) {
  uint8_t d[72];
  size_t n = 0;
  d[n++] = h.gekoppelt;
  n += text(d + n, h.name, sizeof h.name - 1);
  n += text(d + n, h.board, sizeof h.board - 1);
  n += text(d + n, h.version, sizeof h.version - 1);
  return baue(z, Art::Hier, von, d, n);
}

bool liesHier(const Paket& p, Hier& h) {
  if (p.art != Art::Hier || p.n < 4) return false;
  const uint8_t *q = p.daten + 1, *ende = p.daten + p.n;
  h.gekoppelt = p.daten[0] & 1;
  return text(q, ende, h.name, sizeof h.name - 1) && text(q, ende, h.board, sizeof h.board - 1) && text(q, ende, h.version, sizeof h.version - 1);
}

size_t baueRueckweg(uint8_t* z, const Rueckweg& r) {
  u32(z, r.kennung), u32(z + 4, r.id), u32(z + 8, r.fassung), u32(z + 12, r.bytes), u32(z + 16, r.roh), u32(z + 20, r.an);
  z[24] = static_cast<uint8_t>(r.tage), z[25] = static_cast<uint8_t>(r.tage >> 8), z[26] = r.stufe, z[27] = r.form;
  size_t l = strlen(r.name), n = 28;
  z[n++] = static_cast<uint8_t>(l);
  memcpy(z + n, r.name, l), n += l;
  z[n++] = r.bildLen;
  memcpy(z + n, r.bild, r.bildLen);
  return n + r.bildLen;
}
bool liesRueckweg(const uint8_t* p, size_t n, Rueckweg& r) {
  r = Rueckweg();
  if (n < 30 || p[28] >= sizeof r.name || n < 30u + p[28]) return false;
  r.kennung = u32(p), r.id = u32(p + 4), r.fassung = u32(p + 8), r.bytes = u32(p + 12), r.roh = u32(p + 16), r.an = u32(p + 20);
  r.tage = static_cast<uint16_t>(p[24] | p[25] << 8), r.stufe = p[26], r.form = p[27];
  memcpy(r.name, p + 29, p[28]);
  const uint8_t* q = p + 29 + p[28];
  r.bildLen = *q++;
  if (r.bildLen > sizeof r.bild || static_cast<size_t>(p + n - q) < r.bildLen) return false;
  memcpy(r.bild, q, r.bildLen);
  return r.kennung && r.bytes;
}
void kofferKopf(uint8_t z[12], uint32_t kennung, uint32_t stelle, uint32_t fassung) {
  u32(z, kennung), u32(z + 4, stelle);
  z[8] = z[9] = z[10] = 0xFF, z[11] = static_cast<uint8_t>(fassung);
}
bool liesKofferKopf(const uint8_t* p, size_t n, uint32_t& kennung, uint32_t& stelle) {
  if (n <= 12 || p[8] != 0xFF || p[9] != 0xFF || p[10] != 0xFF) return false;
  kennung = u32(p), stelle = u32(p + 4);
  return true;
}

bool vereinbare(Schluessel& aus, const uint8_t geheim[32], const uint8_t fremd[32], const uint8_t idP[6], const uint8_t idB[6], const uint8_t pubP[32], const uint8_t pubB[32]) {
  uint8_t x[32], oder = 0;
  x25519(x, geheim, fremd);
  for (uint8_t b : x) oder |= b;
  if (!oder) return false;  // Punkt kleiner Ordnung: Das Ergebnis kennt jeder
  static const char kWort[] = "TAFFLYN-DRAHT1";
  HmacSha256 h(x, 32);
  h.update(kWort, sizeof kWort - 1);
  h.update(idP, 6);
  h.update(idB, 6);
  h.update(pubP, 32);
  h.update(pubB, 32);
  h.final(aus.k);
  return true;
}

void festlegung(uint8_t aus[32], const uint8_t pubP[32]) {
  Sha256 s;
  s.update(pubP, 32);
  s.final(aus);
}

uint32_t zahl(const Schluessel& s) {
  uint8_t h[32];
  mit(h, s, "zahl");
  return u32(h) % 1000000;
}

void jaBeweis(uint8_t aus[kMac], const Schluessel& s) {
  uint8_t h[32];
  mit(h, s, "ja");
  memcpy(aus, h, kMac);
}

bool jaGilt(const Paket& p, const Schluessel& s) {
  uint8_t soll[kMac];
  jaBeweis(soll, s);
  return p.art == Art::Ja && p.n == kMac && gleichKonstant(p.daten, soll, kMac);
}

void Sitzung::oeffne(Lauf& l, const uint8_t a[16], const uint8_t b[16]) const {
  l = Lauf();
  HmacSha256 h(s_.k, 32);
  h.update("sitzung", 7);
  h.update(a, 16);
  h.update(b, 16);
  h.final(l.k.k);
  l.offen = true;
}

size_t Sitzung::gruss(uint8_t* z, const uint8_t von[6], const uint8_t zufall[16]) {
  memcpy(zufall_, zufall, 16);
  uint8_t d[16 + kMac], h[32];
  memcpy(d, zufall, 16);
  HmacSha256 m(s_.k, 32);
  m.update("gruss", 5);
  m.update(d, 16);
  m.final(h);
  memcpy(d + 16, h, kMac);
  return baue(z, Art::Gruss, von, d, sizeof d);
}

size_t Sitzung::willkommen(uint8_t* z, const uint8_t von[6], const Paket& g, const uint8_t zufall[16], bool still) {
  if (g.art != Art::Gruss || g.n != 16 + kMac) return 0;
  uint8_t d[16 + kMac], h[32];
  HmacSha256 m(s_.k, 32);
  m.update("gruss", 5);
  m.update(g.daten, 16);
  m.final(h);
  if (!gleichKonstant(h, g.daten + 16, kMac)) return 0;
  uint8_t oder = 0;
  for (uint8_t b : antwort_) oder |= b;
  if (!oder || memcmp(zufall_, g.daten, 16)) {
    memcpy(zufall_, g.daten, 16);
    memcpy(antwort_, zufall, 16);
    oeffne(lauf_.offen && !still ? neu_ : lauf_, zufall_, antwort_);
    if (still) neu_.offen = false;
  }
  memcpy(d, antwort_, 16);
  HmacSha256 w(s_.k, 32);
  w.update("willkommen", 10);
  w.update(g.daten, 16);
  w.update(antwort_, 16);
  w.final(h);
  memcpy(d + 16, h, kMac);
  return baue(z, Art::Willkommen, von, d, sizeof d);
}

bool Sitzung::nimmWillkommen(const Paket& p) {
  if (p.art != Art::Willkommen || p.n != 16 + kMac) return false;
  uint8_t h[32], oder = 0;
  for (uint8_t b : zufall_) oder |= b;
  if (!oder) return false;  // kein Gruss unterwegs
  HmacSha256 w(s_.k, 32);
  w.update("willkommen", 10);
  w.update(zufall_, 16);
  w.update(p.daten, 16);
  w.final(h);
  if (!gleichKonstant(h, p.daten + 16, kMac)) return false;
  oeffne(lauf_, zufall_, p.daten);
  memset(zufall_, 0, sizeof zufall_);
  return true;
}

void Sitzung::mac(uint8_t aus[kMac], const Lauf& l, const uint8_t* p, size_t n, bool vonBasis) {
  uint8_t h[32];
  const uint8_t richtung = vonBasis;  // sonst ließe sich ein Paket zurückspiegeln
  HmacSha256 m(l.k.k, 32);
  m.update(&richtung, 1);
  m.update(p, n);
  m.final(h);
  memcpy(aus, h, kMac);
}

size_t Sitzung::sende(uint8_t* z, const uint8_t von[6], Inhalt i, const void* daten, size_t n) {
  if (!lauf_.offen || n > kInhaltMax || lauf_.raus == 0xFFFFFFFFu) return 0;
  baue(z, Art::Daten, von);
  u32(z + kKopf, ++lauf_.raus);
  z[kKopf + 4] = static_cast<uint8_t>(i);
  if (n) memcpy(z + kDatenKopf, daten, n);
  mac(z + kDatenKopf + n, lauf_, z, kDatenKopf + n, basis_);
  return kDatenKopf + n + kMac;
}

void Sitzung::verhuelle(uint8_t d[32], uint32_t tafflyn) const {
  uint8_t h[32], id[4];
  u32(id, tafflyn);
  HmacSha256 m(lauf_.k.k, 32);
  m.update("huelle", 6);
  m.update(id, 4);
  m.final(h);
  for (int i = 0; i < 32; ++i) d[i] ^= h[i];
}

void Sitzung::schleier(uint8_t* f, size_t n) const {
  uint8_t h[32], block[4];
  for (size_t i = kFernKopf; i < n; ++i) {
    const size_t k = (i - kFernKopf) % 32;
    if (!k) {
      u32(block, static_cast<uint32_t>(i - kFernKopf) / 32);
      HmacSha256 m(lauf_.k.k, 32);
      m.update("schleier", 8);
      m.update(f, kFernKopf);  // Kennung, Nummer, Lage, Stelle
      m.update(block, 4);
      m.final(h);
    }
    f[i] ^= h[k];
  }
}

bool Sitzung::empfange(const uint8_t* roh, size_t len, const Paket& p, Inhalt& i, const uint8_t*& daten, size_t& n) {
  if (p.art != Art::Daten || len < kDatenKopf + kMac) return false;
  auto echt = [&](const Lauf& l) {
    uint8_t soll[kMac];
    if (!l.offen) return false;
    mac(soll, l, roh, len - kMac, !basis_);
    return gleichKonstant(soll, roh + len - kMac, kMac);
  };
  if (!echt(lauf_)) {
    if (!echt(neu_)) return false;
    lauf_ = neu_;  // die Basis benutzt die neue Sitzung, die alte ist vorbei
    neu_.offen = false;
  }
  Lauf& l = lauf_;
  const uint32_t z = u32(roh + kKopf);
  if (z > l.rein) {
    const uint32_t weiter = z - l.rein;
    l.fenster = weiter >= 32 ? 0 : l.fenster << weiter;
    l.fenster |= 1;
    l.rein = z;
  } else {
    const uint32_t alt = l.rein - z;
    if (!z || alt >= 32 || l.fenster >> alt & 1) return false;
    l.fenster |= 1u << alt;
  }
  i = static_cast<Inhalt>(roh[kKopf + 4]);
  daten = roh + kDatenKopf;
  n = len - kDatenKopf - kMac;
  return true;
}

namespace {
template <class T>
void setze(T& v, uint32_t x) { v = static_cast<T>(x); }
constexpr size_t kWerteFest = 6 * 4 + 6 * 2 + 5 + 6, kWerteAlle = kWerteFest + 9;  // danach fünf ab TafflynOS 0.5.65 und vier ab 0.5.78
// Ein Weg für beide Richtungen, so passen sie immer zusammen
template <class F>
void werteFelder(F f, HardwareWerte& w) {
  f(w.gehoert, 4), f(w.gesendet, 4), f(w.fehler, 4), f(w.block, 4), f(w.psram, 4), f(w.psramFrei, 4);
  f(w.last, 2), f(w.grad, 2), f(w.mhz, 2), f(w.flash, 2), f(w.programm, 2), f(w.platz, 2);
  f(w.rssi, 1), f(w.sende, 1), f(w.kerne, 1), f(w.start, 1), f(w.gedrosselt, 1);
  for (uint8_t& b : w.mac) f(b, 1);
  f(w.neu, 4), f(w.laedt, 1);
  f(w.leds, 1);
  for (uint8_t& b : w.led) f(b, 1);
}
}  // namespace

size_t baueWerte(uint8_t ziel[kWerteMax], const HardwareWerte& w) {
  HardwareWerte k = w;
  uint8_t* z = ziel;
  *z++ = static_cast<uint8_t>(kWerteAlle);
  werteFelder([&](auto& v, int n) { for (int i = 0; i < n; ++i) *z++ = static_cast<uint8_t>(static_cast<uint32_t>(v) >> 8 * i); }, k);
  for (size_t i = 0; i + 1 < sizeof w.chip && w.chip[i]; ++i) *z++ = static_cast<uint8_t>(w.chip[i]);
  return static_cast<size_t>(z - ziel);
}

bool liesWerte(const uint8_t* p, size_t n, HardwareWerte& aus) {
  if (n < 1 + kWerteFest || p[0] < kWerteFest || n < 1u + p[0]) return false;
  const uint8_t *q = p + 1, *ende = q + p[0];
  werteFelder([&](auto& v, int l) {
    if (q + l > ende) return;  // eine ältere Brücke
    uint32_t x = 0;
    for (int i = 0; i < l; ++i) x |= static_cast<uint32_t>(*q++) << 8 * i;
    setze(v, x);
  }, aus);
  const uint8_t* c = p + 1 + p[0];
  size_t i = 0;
  for (; c + i < p + n && i + 1 < sizeof aus.chip; ++i) aus.chip[i] = static_cast<char>(c[i]);
  aus.chip[i] = 0;
  return true;
}

}  // namespace tafflyn::draht
