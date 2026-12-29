// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
// openHop-Modems im Heimnetz finden. Auf „TMODEM?“ antworten nur unsere. openHop meldet sich per mDNS als _arduino._tcp, wie viele andere
// Geräte auch: Ob es wirklich openHop ist, sagt erst seine Webseite, die sich ohne Anmeldung als „… openHop Modem“ vorstellt
#pragma once
#include "../sprache/http.h"
#include "plattform.h"
#include <string.h>

namespace openhopsuche {
// Frage nach _arduino._tcp.local, geht an 224.0.0.251, Port 5353. Antworten kommen an den eigenen Port zurück
constexpr uint8_t kFrage[37] = {0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 8, '_', 'a', 'r', 'd', 'u', 'i', 'n', 'o', 4, '_', 't', 'c', 'p', 5, 'l', 'o', 'c', 'a', 'l', 0, 0, 12, 0, 1};

inline void kopiere(char* z, size_t max, const char* t) {  // gekürzt, wenn er nicht passt
  size_t i = 0;
  for (; t[i] && i + 1 < max; ++i) z[i] = t[i];
  z[i] = 0;
}
// Liest einen Namen ab i, z bekommt ihn mit Punkten. Gibt die Stelle dahinter zurück, 0 = kaputt
inline size_t name(const uint8_t* p, size_t n, size_t i, char* z, size_t max) {
  size_t o = 0, danach = 0;
  for (int spruenge = 0; i < n;) {
    const uint8_t l = p[i++];
    if (l >= 0xC0) {
      if (i >= n || ++spruenge > 8) return 0;
      if (!danach) danach = i + 1;
      i = static_cast<size_t>(l & 0x3F) << 8 | p[i];
      continue;
    }
    if (l > 63) return 0;
    if (!l) { z[o] = 0; return danach ? danach : i; }
    if (l > n - i || o + l + 2 > max) return 0;
    if (o) z[o++] = '.';
    memcpy(z + o, p + i, l), o += l, i += l;
  }
  return 0;
}
// Name des Geräts aus einer Antwort auf kFrage oder die nach einem anderen Dienst. false = keine
inline bool antwort(const uint8_t* p, size_t n, char* z, size_t max, const char* dienst = "_arduino._tcp.local") {
  char a[256];
  if (n < 12 || !(p[2] & 0x80)) return false;
  size_t i = 12;
  for (int f = p[4] << 8 | p[5]; f; --f) if (!(i = name(p, n, i, a, sizeof a)) || (i += 4) > n) return false;
  for (int r = (p[6] << 8 | p[7]) + (p[8] << 8 | p[9]) + (p[10] << 8 | p[11]); r; --r) {
    if (!(i = name(p, n, i, a, sizeof a)) || i + 10 > n) return false;
    const int art = p[i] << 8 | p[i + 1];
    const size_t l = static_cast<size_t>(p[i + 8] << 8 | p[i + 9]);
    i += 10;
    if (l > n - i) return false;
    if (art == 12 && !strcmp(a, dienst)) {
      if (!name(p, n, i, a, sizeof a)) return false;
      char* e = strstr(a, "._");
      if (!e || e == a) return false;
      *e = 0;
      kopiere(z, max, a);
      return true;
    }
    i += l;
  }
  return false;
}
// Fragt die Webseite ohne Anmeldung, board bekommt den Namen des Boards, zum Beispiel „Heltec V4“. Wartet höchstens frist, nach dem Verbinden
inline bool istOpenHop(Netzleitung& l, const char* ip, char* board, size_t max, uint32_t frist = 2000) {
  char t[700];
  size_t n = 0;
  if (!l.verbinde(ip, 80)) return l.trenne(), false;
  strcpy(t, "GET /api/system HTTP/1.1\r\nHost: ");
  kopiere(t + strlen(t), 64, ip);
  strcat(t, "\r\nConnection: close\r\n\r\n");
  bool da = false;
  if (l.schreibe(reinterpret_cast<const uint8_t*>(t), static_cast<int>(strlen(t)))) {
    for (const unsigned long ab = plattform::ms(); !da && n < sizeof t - 1 && plattform::ms() - ab < frist;) {
      const int m = l.lies(reinterpret_cast<uint8_t*>(t) + n, static_cast<int>(sizeof t - 1 - n));
      if (m > 0) {
        n += static_cast<size_t>(m), t[n] = 0;
        char *a = strstr(t, "realm=\""), *e = a ? strstr(a, " openHop Modem\"") : nullptr;
        if (!e || strncmp(t, "HTTP/1.", 7) || strncmp(t + 9, "401", 3)) continue;
        *e = 0;
        kopiere(board, max, a + 7);
        da = true;
      } else if (!l.verbunden()) break;
      else plattform::warte(5);
    }
  }
  l.trenne();
  return da;
}
}  // namespace openhopsuche
