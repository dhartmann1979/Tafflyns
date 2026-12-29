// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
#include "tafflyn/besuch.hpp"

#include <string.h>

#include "tafflyn/crypto.hpp"
#include "tafflyn/himmel.hpp"
#include "tafflyn/x25519.hpp"

namespace tafflyn::besuch {

constexpr uint8_t kFassung = 1;
constexpr uint16_t kNestNetz = 0xFA4E;                        // kNestNetzId in nest.hpp
constexpr uint8_t kNestBekannt = 0x6A;
constexpr size_t kPaketKopf = 25, kPaketMac = 8, kNetz = 6;  // wie mesh.cpp

size_t kopf(uint8_t* z, Art a) { z[0] = 'T', z[1] = 'G', z[2] = kFassung, z[3] = static_cast<uint8_t>(a); return kKopf; }
bool lies(const uint8_t* p, size_t n, Art& a) {
  if (n < kKopf || p[0] != 'T' || p[1] != 'G' || p[2] != kFassung || p[3] < 1 || p[3] > 12) return false;
  a = static_cast<Art>(p[3]);
  return true;
}

size_t baueGast(uint8_t* z, const Gast& g) {
  size_t n = kopf(z, Art::Gast);
  const auto u32 = [&](uint32_t v) { for (int i = 0; i < 4; ++i) z[n++] = static_cast<uint8_t>(v >> (8 * i)); };
  const auto text = [&](const char* t, size_t max) { size_t l = strlen(t); if (l >= max) l = max - 1; z[n++] = static_cast<uint8_t>(l), memcpy(z + n, t, l), n += l; };
  u32(g.id);
  const uint8_t werte[] = {g.stufe, g.form, g.ton, g.satt, g.hell, g.anhang, g.beruf, g.lehrling, g.akku, g.merkmal, g.art};
  for (uint8_t b : werte) z[n++] = b;
  u32(g.tutSeit);
  const uint16_t regung[] = {g.regungNr, g.regungVor};
  for (uint16_t v : regung) z[n++] = static_cast<uint8_t>(v), z[n++] = static_cast<uint8_t>(v >> 8);
  const uint8_t l = g.bildLen > sizeof g.bild ? 0 : g.bildLen;
  z[n++] = l, memcpy(z + n, g.bild, l), n += l;
  text(g.name, sizeof g.name), text(g.wo, sizeof g.wo), text(g.tut, sizeof g.tut), text(g.gedanke, sizeof g.gedanke), text(g.regung, sizeof g.regung);
  return n;
}

// Übernimmt nur ganze, gültige Zeichen und keine Steuerzeichen
static void sauber(char* z, size_t max, const uint8_t* p, size_t n) {
  size_t k = 0;
  for (size_t i = 0; i < n;) {
    const uint8_t c = p[i];
    const size_t l = c < 0x80 ? 1 : c >= 0xC2 && c < 0xE0 ? 2 : c >= 0xE0 && c < 0xF0 ? 3 : c >= 0xF0 && c < 0xF5 ? 4 : 0;
    bool gut = l && i + l <= n && c != 0x7F && c >= 0x20;
    for (size_t j = 1; gut && j < l; ++j) gut = (p[i + j] & 0xC0) == 0x80;
    if (gut && ((c == 0xE0 && p[i + 1] < 0xA0) || (c == 0xED && p[i + 1] > 0x9F) || (c == 0xF0 && p[i + 1] < 0x90) || (c == 0xF4 && p[i + 1] > 0x8F) || (c == 0xC2 && p[i + 1] < 0xA0))) gut = false;
    if (!gut) { ++i; continue; }
    if (k + l >= max) break;
    memcpy(z + k, p + i, l), k += l, i += l;
  }
  z[k] = 0;
}
bool liesGast(const uint8_t* p, size_t n, Gast& g) {
  Art a;
  if (!lies(p, n, a) || a != Art::Gast || n > kMax || n < kKopf + 24) return false;
  size_t i = kKopf;
  const auto u32 = [&] { const uint32_t v = p[i] | p[i + 1] << 8 | p[i + 2] << 16 | static_cast<uint32_t>(p[i + 3]) << 24; i += 4; return v; };
  g = Gast();
  g.id = u32();
  uint8_t* const werte[] = {&g.stufe, &g.form, &g.ton, &g.satt, &g.hell, &g.anhang, &g.beruf, &g.lehrling, &g.akku, &g.merkmal, &g.art};
  for (uint8_t* b : werte) *b = p[i++];
  g.tutSeit = u32();
  uint16_t* const regung[] = {&g.regungNr, &g.regungVor};
  for (uint16_t* v : regung) *v = static_cast<uint16_t>(p[i] | p[i + 1] << 8), i += 2;
  if ((g.bildLen = p[i++]) > sizeof g.bild || i + g.bildLen > n) return false;
  memcpy(g.bild, p + i, g.bildLen), i += g.bildLen;
  const struct { char* z; size_t max; } t[] = {{g.name, sizeof g.name}, {g.wo, sizeof g.wo}, {g.tut, sizeof g.tut}, {g.gedanke, sizeof g.gedanke}, {g.regung, sizeof g.regung}};
  for (const auto& x : t) {
    if (i >= n || i + 1 + p[i] > n) return false;
    sauber(x.z, x.max, p + i + 1, p[i]), i += 1u + p[i];
  }
  return g.id != 0 && g.stufe <= 5 && i == n;
}

bool liesAhnen(const uint8_t* p, size_t n, AhnenTeil& t) {
  Art a;
  if (!lies(p, n, a) || a != Art::Ahnen || n <= kKopf + 8 || n > kKopf + 8 + kAhnenTeil) return false;
  p += kKopf;
  t.id = p[0] | p[1] << 8 | p[2] << 16 | static_cast<uint32_t>(p[3]) << 24;
  t.ab = static_cast<size_t>(p[4] | p[5] << 8), t.gesamt = static_cast<size_t>(p[6] | p[7] << 8), t.n = n - kKopf - 8;
  t.text = reinterpret_cast<const char*>(p + 8);
  return t.id && t.gesamt <= kAhnenMax && t.ab + t.n <= t.gesamt;
}

bool darf(const uint8_t* p, size_t n) {
  if (n < kPaketKopf + kPaketMac || n > 250 || p[0] != 'A' || p[1] != 'L' || !absender(p)) return false;
  return (p[3] >= 0x01 && p[3] < 0x60) || p[3] == 0x7F;  // MsgType: Ruf bis Nachwuchs, dazu Tschüss
}

bool istNest(const uint8_t* p, size_t n) {
  if (n < kPaketKopf + kPaketMac || n > 250 || p[0] != 'A' || p[1] != 'L' || !absender(p)) return false;
  return p[3] == 0x60 || (p[3] > 0x60 && p[3] < 0x80 && (p[kNetz] | p[kNetz + 1] << 8) == kNestNetz);  // Ruf der Basis, dazu Bekanntmachen und Fernwartung
}
size_t baueMiniHier(uint8_t* z, uint32_t id, const char* name) {
  size_t n = kopf(z, Art::MiniHier), l = strlen(name);
  for (int i = 0; i < 4; ++i) z[n++] = static_cast<uint8_t>(id >> (8 * i));
  if (l > kMiniName) l = kMiniName;
  memcpy(z + n, name, l);
  return n + l;
}

static void schluessel(const char* pw, uint8_t* k, size_t& n, uint16_t& netz) {  // wie MeshNode::setGroupKey
  static const char vor[] = "DIY-ALF/";
  n = sizeof vor - 1;
  memcpy(k, vor, n);
  size_t l = strlen(pw);
  if (l > 64) l = 64;
  memcpy(k + n, pw, l), n += l;
  uint32_t h = 2166136261u;
  for (size_t i = 0; i < n; ++i) h = (h ^ k[i]) * 16777619u;
  netz = static_cast<uint16_t>(h);
}
static void mac(uint8_t aus[32], const uint8_t* k, size_t kn, const uint8_t* p, size_t n) {
  const uint8_t null = 0;  // Sprünge sind nicht mitunterschrieben
  HmacSha256 h(k, kn);
  h.update(p, 4), h.update(&null, 1), h.update(p + 5, n - 5);
  h.final(aus);
}
// Eine Bitte ums Bekanntmachen gehört zu keiner Gruppe, ist aber mit deren Schlüssel unterschrieben
static bool ohneGruppe(const uint8_t* p) { return p[3] == kNestBekannt && (p[kNetz] | p[kNetz + 1] << 8) == kNestNetz; }
bool echt(const uint8_t* p, size_t n, const char* gruppe) {
  uint8_t k[80], m[32];
  size_t kn;
  uint16_t netz;
  schluessel(gruppe, k, kn, netz);
  if (n < kPaketKopf + kPaketMac || (!ohneGruppe(p) && (p[kNetz] | p[kNetz + 1] << 8) != netz)) return false;
  mac(m, k, kn, p, n - kPaketMac);
  return gleichKonstant(m, p + n - kPaketMac, kPaketMac);
}
bool umschreiben(uint8_t* p, size_t n, const char* von, const char* nach) {
  uint8_t k[80], m[32];
  size_t kn;
  uint16_t netz;
  schluessel(von, k, kn, netz);
  if (n < kPaketKopf + kPaketMac || (!ohneGruppe(p) && (p[kNetz] | p[kNetz + 1] << 8) != netz)) return false;
  if (!strcmp(von, nach)) return true;  // Der Empfänger prüft selbst
  if (!echt(p, n, von)) return false;
  schluessel(nach, k, kn, netz);
  if (!ohneGruppe(p)) p[kNetz] = static_cast<uint8_t>(netz), p[kNetz + 1] = static_cast<uint8_t>(netz >> 8);
  mac(m, k, kn, p, n - kPaketMac);
  memcpy(p + n - kPaketMac, m, kPaketMac);
  return true;
}

size_t baueHimmel(uint8_t* z, const uint8_t himmel[22], uint32_t absender, uint16_t nr, uint32_t zeit) {
  static_assert(Himmel::kBytes == 22 && kHimmelPaket == kPaketKopf + 1 + Himmel::kBytes + kPaketMac, "Länge des Pakets");
  uint8_t k[80], m[32];
  size_t kn;
  uint16_t netz;
  schluessel("", k, kn, netz);
  memset(z, 0, kHimmelPaket);
  z[0] = 'A', z[1] = 'L', z[2] = 1, z[3] = 0x41;  // Kopf wie encodePacket. Die Uhr der App bleibt, wie sie ist
  z[kNetz] = static_cast<uint8_t>(netz), z[kNetz + 1] = static_cast<uint8_t>(netz >> 8);
  for (int i = 0; i < 4; ++i) z[8 + i] = static_cast<uint8_t>(absender >> (8 * i)), z[16 + i] = static_cast<uint8_t>(zeit >> (8 * i));
  z[12] = static_cast<uint8_t>(nr), z[13] = static_cast<uint8_t>(nr >> 8), z[15] = 1;
  z[24] = 1 + Himmel::kBytes, z[25] = 1;           // ein Weg, als hätte es ein Tafflyn weitergesagt
  memcpy(z + 26, himmel, Himmel::kBytes);
  mac(m, k, kn, z, kHimmelPaket - kPaketMac);
  memcpy(z + kHimmelPaket - kPaketMac, m, kPaketMac);
  return kHimmelPaket;
}

// ---------------------------------------------------------------- Auszug aus der App

static void setz32(uint8_t* z, uint32_t v) { for (int i = 0; i < 4; ++i) z[i] = static_cast<uint8_t>(v >> (8 * i)); }
static uint32_t hol32(const uint8_t* p) { return p[0] | p[1] << 8 | p[2] << 16 | static_cast<uint32_t>(p[3]) << 24; }

void Schloss::setze(const uint8_t geheim[32], const uint8_t fremd[32]) {
  static const char wofuer[] = "Tafflyns Koffer";
  uint8_t g[32];
  x25519(g, geheim, fremd);
  hmacSha256(g, 32, reinterpret_cast<const uint8_t*>(wofuer), sizeof wofuer - 1, k);
}
void Schloss::strom(uint8_t* d, size_t n, uint16_t nr, uint32_t ab) const {
  uint8_t b[32], z[8] = {'S', 0, static_cast<uint8_t>(nr), static_cast<uint8_t>(nr >> 8)};
  for (size_t i = 0; i < n; ++i) {
    if (i % 32 == 0) setz32(z + 4, ab + static_cast<uint32_t>(i)), hmacSha256(k, 32, z, sizeof z, b);
    d[i] ^= b[i % 32];
  }
}
void Schloss::siegel(uint8_t aus[kSiegel], const uint8_t* a, size_t an, const uint8_t* b, size_t bn) const {
  uint8_t m[32];
  HmacSha256 h(k, 32);
  h.update("M", 1), h.update(a, an), h.update(b, bn);
  h.final(m);
  memcpy(aus, m, kSiegel);
}

bool liesFrage(const uint8_t* p, size_t n, Frage& f) {
  Art a;
  if (!lies(p, n, a) || a != Art::Frage || n < kFrageKopf + kSiegel) return false;
  const uint8_t* q = p + kKopf;
  f.id = hol32(q), f.nr = static_cast<uint16_t>(q[4] | q[5] << 8), f.was = q[6], f.ab = hol32(q + 7), f.schluessel = q + 11, f.l = q[43];
  f.daten = p + kFrageKopf, f.vorSiegel = kFrageKopf + f.l, f.siegel = p + f.vorSiegel;
  return f.l <= kFrageDaten && n == f.vorSiegel + kSiegel;
}
size_t baueAngebot(uint8_t* z) {
  memset(z, 0, kFrageKopf + kSiegel);
  kopf(z, Art::Frage);
  return kFrageKopf + kSiegel;
}

size_t baueRueckweg(uint8_t* z, const draht::Rueckweg& r) { return kopf(z, Art::Rueckweg) + draht::baueRueckweg(z + kKopf, r); }
bool liesRueckweg(const uint8_t* p, size_t n, draht::Rueckweg& r) {
  Art a;
  if (!lies(p, n, a) || a != Art::Rueckweg || !draht::liesRueckweg(p + kKopf, n - kKopf, r)) return false;
  char name[sizeof r.name];
  strcpy(name, r.name);
  sauber(r.name, sizeof r.name, reinterpret_cast<const uint8_t*>(name), strlen(name));
  return true;
}

static bool oeffnet(uint8_t was) { return was == 7 || was == kGruss; }  // bringt den Schlüssel mit, alles andere ist gesiegelt

bool Geber::nimm(const uint8_t* p, const Frage& f, const uint8_t zufall[32], bool pflege) {
  if (!f.id || !f.nr || (pflege ? f.was != kGruss && f.was != kZustand && f.was != kTun : f.was != 7 && f.was != 17)) return false;
  if (!kennt_ || memcmp(fremd_, f.schluessel, 32)) {
    if (!oeffnet(f.was)) return false;
    x25519Basis(pub_, zufall);
    memcpy(fremd_, f.schluessel, 32);
    s_.setze(zufall, fremd_);
    kennt_ = neu_ = true;
  }
  if (oeffnet(f.was)) return true;
  uint8_t m[kSiegel];
  s_.siegel(m, p, f.vorSiegel, nullptr, 0);
  return gleichKonstant(m, f.siegel, kSiegel);
}
size_t Geber::antwort(uint8_t* z, const Frage& f, uint8_t lage, const uint8_t* d, size_t gesamt, uint32_t ab) const {
  if (ab % kStueck || ab > gesamt || (ab == gesamt && gesamt)) return 0;
  const size_t l = gesamt - ab < kStueck ? gesamt - ab : kStueck;
  size_t n = kopf(z, Art::Antwort);
  setz32(z + n, f.id), z[n + 4] = static_cast<uint8_t>(f.nr), z[n + 5] = static_cast<uint8_t>(f.nr >> 8), z[n + 6] = lage;
  setz32(z + n + 7, static_cast<uint32_t>(gesamt)), setz32(z + n + 11, ab), memcpy(z + n + 15, pub_, 32);
  n = kAntwortKopf;
  if (l) memcpy(z + n, d + ab, l);
  s_.strom(z + n, l, f.nr, ab);
  s_.siegel(z + n - kSiegel, z, n - kSiegel, z + n, l);
  return n + l;
}

void Holer::beginne(uint32_t id, uint16_t nr, uint8_t was, const uint8_t* d, size_t n, const uint8_t geheim[32]) {
  if (id != id_ || oeffnet(was)) kennt_ = false;  // die Abreise geht nur an die App, die den Koffer gab
  id_ = id, nr_ = nr, was_ = was, l_ = static_cast<uint8_t>(n > kFrageDaten ? kFrageDaten : n);
  if (l_) memcpy(d_, d, l_);
  if (memcmp(ich_, geheim, 32) || !kennt_) memcpy(ich_, geheim, 32), x25519Basis(pub_, ich_);
  delete[] puffer_;
  puffer_ = nullptr, gesamt_ = 0, lage_ = kommt_ = 0, schub_ = 0;
}
size_t Holer::luecke() const {
  size_t i = 0;
  while (puffer_ && i * kStueck < gesamt_ && da_[i]) ++i;
  return i;
}
size_t Holer::frage(uint8_t* z) {
  schub_ = luecke();
  size_t n = kopf(z, Art::Frage);
  setz32(z + n, id_), z[n + 4] = static_cast<uint8_t>(nr_), z[n + 5] = static_cast<uint8_t>(nr_ >> 8), z[n + 6] = was_;
  setz32(z + n + 7, static_cast<uint32_t>(schub_ * kStueck)), memcpy(z + n + 11, pub_, 32), z[n + 43] = l_;
  memcpy(z + kFrageKopf, d_, l_);
  n = kFrageKopf + l_;
  if (kennt_) s_.siegel(z + n, z, n, nullptr, 0);
  else memset(z + n, 0, kSiegel);
  return n + kSiegel;
}
bool Holer::nimm(const uint8_t* p, size_t n, bool& weiter) {
  Art a;
  weiter = false;
  if (!lies(p, n, a) || a != Art::Antwort || n < kAntwortKopf || lage_ || !nr_) return false;
  const uint8_t* q = p + kKopf;
  const uint32_t gesamt = hol32(q + 7), ab = hol32(q + 11);
  const size_t l = n - kAntwortKopf;
  if (hol32(q) != id_ || (q[4] | q[5] << 8) != nr_ || (q[6] != 1 && q[6] != 2) || gesamt > kKofferMax || ab % kStueck || ab > gesamt) return false;
  if (l != (gesamt - ab < kStueck ? gesamt - ab : kStueck)) return false;
  if (!kennt_) {
    if (!oeffnet(was_)) return false;
    memcpy(fremd_, q + 15, 32), s_.setze(ich_, fremd_);
  } else if (memcmp(fremd_, q + 15, 32)) return false;
  uint8_t m[kSiegel];
  s_.siegel(m, p, kAntwortKopf - kSiegel, p + kAntwortKopf, l);
  if (!gleichKonstant(m, p + kAntwortKopf - kSiegel, kSiegel)) return false;
  kennt_ = true;
  if (!puffer_) {
    if (!(puffer_ = new uint8_t[gesamt + 1])) return false;
    gesamt_ = gesamt, kommt_ = q[6], puffer_[gesamt] = 0;
    memset(da_, 0, sizeof da_);
  }
  if (gesamt != gesamt_ || kommt_ != q[6]) return false;
  const size_t i = ab / kStueck;
  if (da_[i]) return false;
  memcpy(puffer_ + ab, p + kAntwortKopf, l);
  s_.strom(puffer_ + ab, l, nr_, ab);
  da_[i] = true;
  if (luecke() * kStueck >= gesamt_) lage_ = kommt_;
  else weiter = i + 1 >= schub_ + kSchub || ab + kStueck >= gesamt_;  // Der Schub ist durch. Ging sein Ende verloren, fragt der Takt der Basis nach
  return true;
}

}  // namespace tafflyn::besuch
