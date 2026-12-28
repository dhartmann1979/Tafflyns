// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
#include "highlights.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "streaming.h"
#include "xmltext.h"

static bool ziffer(char c) { return c >= '0' && c <= '9'; }
static bool zeichen(char c) { return ziffer(c) || (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c == '_' || c == '-'; }
static bool sauber(const char* p, size_t n) { if (strlen(p) != n) return false; for (; *p; ++p) if (!zeichen(*p)) return false; return true; }
static uint32_t zahl(const char* p) { uint64_t v = 0; for (; ziffer(*p) && v < 0xFFFFFFFFu; ++p) v = v * 10 + static_cast<uint32_t>(*p - '0'); return v > 0xFFFFFFFFu ? 0xFFFFFFFFu : static_cast<uint32_t>(v); }
static uint32_t zeit(const char* t) {  // „2026-12-24T18:00:05+00:00“, YouTube nennt immer Weltzeit
  int j, m, d, h, i, s;
  if (strlen(t) < 19) return 0;
  j = atoi(t), m = atoi(t + 5), d = atoi(t + 8), h = atoi(t + 11), i = atoi(t + 14), s = atoi(t + 17);
  if (j < 2005 || j > 2100 || m < 1 || m > 12 || d < 1 || d > 31) return 0;
  j -= m <= 2;
  const int doy = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + d - 1;
  const int64_t tag = static_cast<int64_t>(j) * 365 + j / 4 - j / 100 + j / 400 + doy - 719468;
  return static_cast<uint32_t>(tag * 86400 + h * 3600 + i * 60 + s);
}
// Der Kanal hinter „@name“: Seine Seite nennt die Adresse des Feeds. Die Einwilligung zu Cookies lehnt TafflynOS dabei ab
static bool kanalVon(Http& h, char* p, size_t max, const char* pfad, char* id, size_t imax) {
  static const char ich[] = "feeds/videos.xml?channel_id=";
  char u[260];
  size_t n;
  if (snprintf(u, sizeof u, "https://www.youtube.com%s", pfad) >= static_cast<int>(sizeof u)) return false;
  if (h.ruf("GET", u, "Cookie: SOCS=CAI\r\nAccept-Language: de\r\n", nullptr, 0, p, max, &n, 25000) != 200) return false;
  const char* q = strstr(p, ich);
  q = q ? q + sizeof ich - 1 : (q = strstr(p, "\"externalId\":\"")) ? q + 14 : nullptr;
  if (!q || strncmp(q, "UC", 2)) return false;
  size_t l = 0;
  while (l < 40 && zeichen(q[l])) ++l;
  if (l != 24 || imax < 26) return false;
  id[0] = 'c', memcpy(id + 1, q, l), id[l + 1] = 0;
  return true;
}
const char* Highlights::neu(Http& h, char* p, size_t max, const char* link, const char* name) {
  static Kanal x;
  x = Kanal();
  if (n == kMax) return "Es passen höchstens 16 Einträge hinein.";
  while (*link == ' ') ++link;
  const char* q = !strncmp(link, "https://", 8) ? link + 8 : !strncmp(link, "http://", 7) ? link + 7 : link;
  if (!strncmp(q, "www.", 4)) q += 4; else if (!strncmp(q, "m.", 2)) q += 2;
  if (*q == '@' || !strncmp(q, "youtube.com/@", 13) || !strncmp(q, "youtube.com/c/", 14) || !strncmp(q, "youtube.com/user/", 17) || !strncmp(q, "youtube.com/channel/", 20)) {
    char pfad[200] = "/";
    size_t l = 0;
    const char* a = *q == '@' ? q : q + 12;
    const int stufen = *a == '@' ? 1 : 2;
    for (int s = 0; a[l] && !strchr("?# ", a[l]) && l < 180; ++l) { if (a[l] == '/' && ++s == stufen) break; if (static_cast<uint8_t>(a[l]) <= 32 || a[l] == '"') return "Das ist kein Link zu einem Kanal, einer Playlist oder einem Video bei YouTube."; }
    char t[200];
    memcpy(t, a, l), t[l] = 0;
    if (!strncmp(t, "channel/UC", 10) && sauber(t + 8, 24)) x.id[0] = 'c', strcpy(x.id + 1, t + 8);
    else {
      // „@Käse“ kommt aus manchen Apps unverschlüsselt
      size_t z = 1;
      for (const char* c = t; *c && z + 4 < sizeof pfad; ++c) if (static_cast<uint8_t>(*c) >= 128) z += static_cast<size_t>(snprintf(pfad + z, sizeof pfad - z, "%%%02X", static_cast<uint8_t>(*c))); else pfad[z++] = *c, pfad[z] = 0;
      if (!kanalVon(h, p, max, pfad, x.id, sizeof x.id)) return "Diesen Kanal finde ich bei YouTube nicht. Stimmt der Link, und hat die Basis Internet?";
    }
  } else if (!YouTube::lies(link, x.id, sizeof x.id)) return "Das ist kein Link zu einem Kanal, einer Playlist oder einem Video bei YouTube.";
  for (int i = 0; i < n; ++i) if (!strcmp(k[i].id, x.id)) return "Das gibt es hier schon.";
  char eigen[64];
  kopiere(eigen, sizeof eigen, name);
  if (x.id[0] == 'v') {
    static YouTube::Link l;
    l = YouTube::Link(), strcpy(l.id, x.id), kopiere(l.name, sizeof l.name, eigen);
    YouTube::frage(h, p, max, &l);
    if (!l.name[0]) return "YouTube nennt zu diesem Video keinen Namen. Trag selbst einen ein.";
    strcpy(x.name, l.name), strcpy(x.v[0].id, x.id + 1), strcpy(x.v[0].titel, l.name), x.n = 1;
  } else if (!erneuere(h, p, max, &x)) {
    if (x.id[0] == 'c' && !*eigen) return "YouTube gibt die Liste dieses Kanals gerade nicht heraus. Versuch es später noch einmal oder trag einen Namen ein.";
    if (!*eigen) {  // eine Playlist lässt sich auch ohne Feed ganz abspielen
      static YouTube::Link l;
      l = YouTube::Link(), strcpy(l.id, x.id), YouTube::frage(h, p, max, &l), kopiere(eigen, sizeof eigen, l.name);
      if (!*eigen) return "YouTube nennt dazu keinen Namen. Ist die Playlist öffentlich? Trag sonst selbst einen Namen ein.";
    }
  }
  if (*eigen) strcpy(x.name, eigen);
  k[n++] = x;
  return "";
}
bool Highlights::erneuere(Http& h, char* p, size_t max, Kanal* z) {
  char u[180];
  static char t[400];
  size_t l;
  if (z->id[0] == 'v') return false;
  snprintf(u, sizeof u, "https://www.youtube.com/feeds/videos.xml?%s=%s", z->id[0] == 'c' ? "channel_id" : "playlist_id", z->id + 1);
  if (h.hole(u, "", p, max, &l, 15000) != 200) return false;
  char* e = strstr(p, "<entry>");
  if (!strstr(p, "<feed")) return false;
  if (e) *e = 0;
  if (!z->name[0] && zwischen(p, "<title>", "</title>", t, sizeof t)) entxml(t), kopiere(z->name, sizeof z->name, t);
  if (!z->name[0]) return false;
  static Video v[16];
  int m = 0;
  while (e && m < 16) {
    *e = '<';
    char* naechste = strstr(e + 7, "<entry>");
    if (naechste) *naechste = 0;
    Video& x = v[m];
    x = Video();
    if (zwischen(e, "<yt:videoId>", "</yt:videoId>", t, sizeof t) && sauber(t, 11)) {
      strcpy(x.id, t);
      if (zwischen(e, "<title>", "</title>", t, sizeof t)) entxml(t), kopiere(x.titel, sizeof x.titel, t);
      if (zwischen(e, "<published>", "</published>", t, sizeof t)) x.zeit = zeit(t);
      if (zwischen(e, "<media:statistics views=\"", "\"", t, sizeof t)) x.aufrufe = zahl(t);
      if (x.titel[0]) ++m;
    }
    e = naechste;
  }
  if (z->id[0] == 'c')  // beim Kanal das Beliebteste zuerst, eine Playlist hat ihre eigene Reihenfolge
    for (int i = 1; i < m; ++i) for (int j = i; j && v[j].aufrufe > v[j - 1].aufrufe; --j) { const Video x = v[j]; v[j] = v[j - 1], v[j - 1] = x; }
  z->n = m < kVideos ? m : kVideos;
  for (int i = 0; i < z->n; ++i) z->v[i] = v[i];
  z->geholt = plattform::uhrzeit();
  return true;
}
bool Highlights::weg(int nr) {
  if (nr < 0 || nr >= n) return false;
  --n;
  for (int i = nr; i < n; ++i) k[i] = k[i + 1];
  return true;
}
// Je Zeile „K<Tab>id<Tab>name<Tab>geholt“, danach seine Videos „V<Tab>id<Tab>titel<Tab>zeit<Tab>aufrufe“
bool Highlights::merke(Schreiber& s) const {
  const auto t = [&](const char* w) { s.f("\t"); for (; *w; ++w) s.f("%c", static_cast<uint8_t>(*w) < 32 ? ' ' : *w); };
  for (int i = 0; i < n; ++i) {
    s.f("K"), t(k[i].id), t(k[i].name), s.f("\t%u\n", static_cast<unsigned>(k[i].geholt));
    for (int j = 0; j < k[i].n; ++j) { const Video& v = k[i].v[j]; s.f("V"), t(v.id), t(v.titel), s.f("\t%u\t%u\n", static_cast<unsigned>(v.zeit), static_cast<unsigned>(v.aufrufe)); }
  }
  return s.passt();
}
void Highlights::lade(char* t) {
  n = 0;
  while (*t) {
    char* f[5] = {t, nullptr, nullptr, nullptr, nullptr};
    int z = 1;
    for (; *t && *t != '\n'; ++t) if (*t == '\t' && z < 5) *t = 0, f[z++] = t + 1;
    if (*t) *t++ = 0;
    if (*f[0] == 'K' && z >= 4 && n < kMax && strchr("clv", *f[1])) { Kanal& x = k[n++]; x = Kanal(), kopiere(x.id, sizeof x.id, f[1]), kopiere(x.name, sizeof x.name, f[2]), x.geholt = zahl(f[3]); }
    else if (*f[0] == 'V' && z >= 5 && n && k[n - 1].n < kVideos && sauber(f[1], 11)) { Kanal& x = k[n - 1]; Video& v = x.v[x.n++]; strcpy(v.id, f[1]), kopiere(v.titel, sizeof v.titel, f[2]), v.zeit = zahl(f[3]), v.aufrufe = zahl(f[4]); }
  }
}
void Highlights::json(Schreiber& s, uint32_t jetzt) const {
  s.f("[");
  for (int i = 0; i < n; ++i) {
    const Kanal& x = k[i];
    s.f("%s{\"n\":", i ? "," : ""), s.text(x.name), s.f(",\"liste\":"), s.text(x.id[0] == 'l' ? x.id + 1 : "");
    s.f(",\"fehler\":"), s.text(x.id[0] != 'v' && jetzt && (!x.geholt || jetzt > x.geholt + 2 * 86400) ? "YouTube gibt gerade keine neue Liste heraus" : ""), s.f(",\"l\":[");
    for (int j = 0; j < x.n; ++j) s.f("%s[", j ? "," : ""), s.text(x.v[j].id), s.f(","), s.text(x.v[j].titel), s.f(",%u,%u]", static_cast<unsigned>(x.v[j].zeit), static_cast<unsigned>(x.v[j].aufrufe));
    s.f("]}");
  }
  s.f("]");
}
