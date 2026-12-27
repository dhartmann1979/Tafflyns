// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
#include "tafflyn/besuch.hpp"

#include <string.h>

#include "tafflyn/crypto.hpp"

namespace tafflyn::besuch {

constexpr uint8_t kFassung = 1;
constexpr size_t kPaketKopf = 25, kPaketMac = 8, kNetz = 6;  // wie mesh.cpp

size_t kopf(uint8_t* z, Art a) { z[0] = 'T', z[1] = 'G', z[2] = kFassung, z[3] = static_cast<uint8_t>(a); return kKopf; }
bool lies(const uint8_t* p, size_t n, Art& a) {
  if (n < kKopf || p[0] != 'T' || p[1] != 'G' || p[2] != kFassung || p[3] < 1 || p[3] > 6) return false;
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
bool umschreiben(uint8_t* p, size_t n, const char* von, const char* nach) {
  uint8_t k[80], m[32];
  size_t kn;
  uint16_t netz;
  schluessel(von, k, kn, netz);
  if (n < kPaketKopf + kPaketMac || (p[kNetz] | p[kNetz + 1] << 8) != netz) return false;
  if (!strcmp(von, nach)) return true;  // Der Empfänger prüft selbst
  mac(m, k, kn, p, n - kPaketMac);
  if (!gleichKonstant(m, p + n - kPaketMac, kPaketMac)) return false;
  schluessel(nach, k, kn, netz);
  p[kNetz] = static_cast<uint8_t>(netz), p[kNetz + 1] = static_cast<uint8_t>(netz >> 8);
  mac(m, k, kn, p, n - kPaketMac);
  memcpy(p + n - kPaketMac, m, kPaketMac);
  return true;
}

}  // namespace tafflyn::besuch
