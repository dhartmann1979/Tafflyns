// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
#include "tresor.h"

#include <bearssl.h>
#include <string.h>

#include "../sprache/http.h"

namespace tresor {
static const uint32_t kRunden = 600000;
static const size_t kKopf = 40;
static void sha(const uint8_t* d, size_t n, uint8_t* z) { br_sha256_context c; br_sha256_init(&c), br_sha256_update(&c, d, n), br_sha256_out(&c, z); }
static uint32_t zahl(const uint8_t* p) { return p[0] | p[1] << 8 | p[2] << 16 | static_cast<uint32_t>(p[3]) << 24; }
static void leg(uint8_t* p, uint32_t v) { for (int i = 0; i < 4; ++i) p[i] = static_cast<uint8_t>(v >> 8 * i); }

const char* wort(Was w) {
  return w == Was::Gut ? "" : w == Was::KeineSicherung ? "Das ist keine Sicherung einer Basis." : w == Was::Beschaedigt ? "Die Datei ist beschädigt. Es wurde nichts geändert." : "Das Passwort stimmt nicht. Es wurde nichts geändert.";
}
bool erlaubt(const char* n) {
  if (!strcmp(n, "wlan.conf") || !strcmp(n, "netz.txt") || !strcmp(n, "bruecke.bin") || !strcmp(n, "anmeldung.bin")) return true;
  const char* p = strchr(n, '/');
  if (!p || !p[1] || p[1] == '.') return false;
  const size_t l = static_cast<size_t>(p - n), k = strlen(p + 1);
  if (!(l == 4 && !memcmp(n, "mesh", 4)) && !(l == 7 && !memcmp(n, "sprache", 7)) && !(l == 6 && !memcmp(n, "module", 6))) return false;
  if (strlen(n) >= sizeof Leser::name || (k > 4 && !strcmp(p + 1 + k - 4, ".neu"))) return false;
  for (++p; *p; ++p) if (!((*p >= '0' && *p <= '9') || ((*p | 32) >= 'a' && (*p | 32) <= 'z') || strchr("._-", *p))) return false;
  return true;
}

void Packer::anfang() { gut = max >= 4; if (gut) memcpy(z, "TFP1", 4), n = 4; }
void Packer::datei(const char* name, const void* d, size_t l) {
  const size_t k = strlen(name);
  if (!gut || !erlaubt(name) || n + k + 5 + l + 33 > max) { gut = false; return; }
  z[n++] = static_cast<uint8_t>(k);
  memcpy(z + n, name, k), n += k;
  leg(z + n, static_cast<uint32_t>(l)), n += 4;
  if (l) memcpy(z + n, d, l);
  n += l;
}
size_t Packer::ende() {
  if (!gut || n + 33 > max) return 0;
  z[n++] = 0;
  sha(z, n, z + n);
  return n += 32;
}
bool Leser::naechste() {
  const size_t k = p[o];
  if (!k) return false;
  memcpy(name, p + o + 1, k), name[k] = 0;
  l = zahl(p + o + 1 + k);
  d = p + o + 5 + k;
  o += 5 + k + l;
  return true;
}
Was pruefe(const uint8_t* p, size_t n) {
  if (n < 4 || memcmp(p, "TFP1", 4)) return Was::KeineSicherung;
  uint8_t h[32];
  if (n < 38) return Was::Beschaedigt;
  const size_t e = n - 32;
  sha(p, e, h);
  if (memcmp(h, p + e, 32)) return Was::Beschaedigt;
  size_t o = 4;
  int dateien = 0;
  while (o < e && p[o]) {
    const size_t k = p[o];
    char name[80];
    if (k >= sizeof name || e - o < k + 6) return Was::Beschaedigt;
    memcpy(name, p + o + 1, k), name[k] = 0;
    const size_t l = zahl(p + o + 1 + k);
    o += k + 5;
    if (strlen(name) != k || !erlaubt(name) || l >= e - o) return Was::Beschaedigt;
    o += l, ++dateien;
  }
  return o == e - 1 && dateien ? Was::Gut : Was::Beschaedigt;
}

static void ableiten(const char* wort, const uint8_t* salz, uint32_t runden, uint8_t* z) {
  br_hmac_key_context k;
  br_hmac_context h;
  br_hmac_key_init(&k, &br_sha256_vtable, wort, strlen(wort));
  uint8_t u[32];
  static const uint8_t eins[4] = {0, 0, 0, 1};
  br_hmac_init(&h, &k, 0), br_hmac_update(&h, salz, 16), br_hmac_update(&h, eins, 4), br_hmac_out(&h, u);
  memcpy(z, u, 32);
  for (uint32_t i = 1; i < runden; ++i) {
    br_hmac_init(&h, &k, 0), br_hmac_update(&h, u, 32), br_hmac_out(&h, u);
    for (int j = 0; j < 32; ++j) z[j] ^= u[j];
    if (i % 2000 == 0) plattform::warte(0);
  }
}
size_t schliesse(uint8_t* z, size_t n, size_t max, const char* passwort) {
  if (n + kMehr > max) return 0;
  memmove(z + kKopf, z, n);
  memcpy(z, "TAFFLYN1", 8), leg(z + 8, kRunden), plattform::zufall(z + 12, 28);
  uint8_t s[32];
  ableiten(passwort, z + 12, kRunden, s);
  br_poly1305_ctmul_run(s, z + 28, z + kKopf, n, z, kKopf, z + kKopf + n, br_chacha20_ct_run, 1);
  sha(z, kKopf + n + 16, z + kKopf + n + 16);
  return n + kMehr;
}
Was oeffne(uint8_t* z, size_t n, const char* passwort, size_t* paket) {
  if (n < 8 || memcmp(z, "TAFFLYN1", 8)) return Was::KeineSicherung;
  uint8_t s[32], siegel[16];
  if (n < kMehr) return Was::Beschaedigt;
  sha(z, n - 32, s);
  const uint32_t runden = zahl(z + 8);
  if (memcmp(s, z + n - 32, 32) || runden < 10000 || runden > 2000000) return Was::Beschaedigt;
  const size_t l = n - kMehr;
  ableiten(passwort, z + 12, runden, s);
  br_poly1305_ctmul_run(s, z + 28, z + kKopf, l, z, kKopf, siegel, br_chacha20_ct_run, 0);
  uint8_t d = 0;
  for (int i = 0; i < 16; ++i) d |= siegel[i] ^ z[kKopf + l + static_cast<size_t>(i)];
  if (d) return Was::FalschesPasswort;
  memmove(z, z + kKopf, l);
  *paket = l;
  return pruefe(z, l);
}
}  // namespace tresor
