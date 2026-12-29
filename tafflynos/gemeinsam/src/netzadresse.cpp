// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
#include "tafflyn/netzadresse.hpp"

#include <string.h>

namespace tafflyn {

const char kLaender[] = "AT AU BE BG BR CA CH CN CY CZ DE DK EE ES FI FR GB GR HK HR HU IE IN IS IT JP KR LI LT LU LV MT MX NL NO NZ PL PT RO SE SI SK TW US";

bool landGueltig(const char* l) {
  if (!l || strlen(l) != 2) return false;
  for (const char* p = kLaender; *p; p += p[2] ? 3 : 2)
    if (p[0] == l[0] && p[1] == l[1]) return true;
  return false;
}

namespace {
bool lies(const char* p, uint8_t* z) {
  for (int i = 0; i < 4; ++i) {
    unsigned n = 0, stellen = 0;
    for (; *p >= '0' && *p <= '9' && stellen < 4; ++p, ++stellen) n = n * 10 + static_cast<unsigned>(*p - '0');
    if (!stellen || n > 255 || *p != (i < 3 ? '.' : 0)) return false;
    if (i < 3) ++p;
    z[i] = static_cast<uint8_t>(n);
  }
  return true;
}
uint32_t zahl(const uint8_t* p) { return static_cast<uint32_t>(p[0]) << 24 | static_cast<uint32_t>(p[1]) << 16 | static_cast<uint32_t>(p[2]) << 8 | p[3]; }
}  // namespace

const char* netzadressePruefen(Netzadresse& z, const char* ip, const char* maske, const char* router, const char* dns) {
  z.fest = false;
  if (!lies(ip, z.ip)) return "Die IP-Adresse sieht so aus: 192.168.178.50";
  if (!lies(maske, z.maske)) return "Die Subnetzmaske sieht so aus: 255.255.255.0";
  if (!lies(router, z.router)) return "Die Adresse des Routers sieht so aus: 192.168.178.1";
  if (!lies(*dns ? dns : router, z.dns)) return "Der DNS-Server sieht so aus: 192.168.178.1";
  const uint32_t m = zahl(z.maske), i = zahl(z.ip), r = zahl(z.router);
  if (!m || (~m & (~m + 1)) || !(~m >> 1)) return "Diese Subnetzmaske gibt es nicht. Fast immer passt 255.255.255.0";
  if ((i & m) != (r & m)) return "IP-Adresse und Router passen nicht zusammen. Meist sind die ersten drei Zahlen gleich.";
  if (i == r) return "Diese Adresse hat schon der Router. Nimm eine andere.";
  if (!(i & ~m) || (i & ~m) == ~m || !z.ip[0] || z.ip[0] == 127 || z.ip[0] >= 224) return "Diese IP-Adresse geht nicht. Ändere die letzte Zahl.";
  z.fest = true;
  return "";
}

}  // namespace tafflyn
