// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
#include "zeitung.h"

#include <stdio.h>
#include <string.h>

static char klein(char c) { return c >= 'A' && c <= 'Z' ? static_cast<char>(c + 32) : c; }
static bool gleich(const char* a, const char* b, size_t n) { for (size_t i = 0; i < n; ++i) if (klein(a[i]) != b[i]) return false; return true; }  // b in Kleinbuchstaben
static const char* finde(const char* p, const char* e, const char* was) {
  const size_t n = strlen(was);
  for (; p + n <= e; ++p) if (gleich(p, was, n)) return p;
  return nullptr;
}
static bool ziffer(char c) { return c >= '0' && c <= '9'; }
static bool leer(char c) { return c == ' ' || c == '\t' || c == '\r' || c == '\n'; }

// ---------------------------------------------------------------- Adressen
bool Zeitung::adresse(const char* t, char* z, size_t max) {
  while (leer(*t)) ++t;
  size_t l = strlen(t);
  while (l && leer(t[l - 1])) --l;
  if (l > 8 && gleich(t, "https://", 8)) t += 8, l -= 8;
  else if (l > 7 && gleich(t, "http://", 7)) t += 7, l -= 7;  // unverschlüsselt holt die Basis nichts
  else if (l > 7 && gleich(t, "feed://", 7)) t += 7, l -= 7;
  if (!l || l + 9 > max) return false;
  size_t r = 0, punkt = 0;
  while (r < l && t[r] != '/' && t[r] != '?' && t[r] != '#') {
    const char c = klein(t[r]);
    if (!ziffer(c) && !(c >= 'a' && c <= 'z') && c != '-' && c != '.') return false;
    if (c == '.') { if (!r || t[r - 1] == '.') return false; punkt = r; }
    ++r;
  }
  if (!punkt || r - punkt < 3) return false;                    // „.de“, keine nackte IP-Adresse
  for (size_t i = punkt + 1; i < r; ++i) if (ziffer(t[i])) return false;
  static const char* const kHeim[] = {".local", ".box", ".lan", ".home", ".internal", ".localhost"};
  for (const char* h : kHeim) if (const size_t k = strlen(h); r >= k && gleich(t + r - k, h, k)) return false;  // Geräte im Haus sind keine Zeitung
  for (size_t i = r; i < l; ++i) if (static_cast<unsigned char>(t[i]) <= ' ' || static_cast<unsigned char>(t[i]) > 126 || strchr("\"<>\\", t[i])) return false;
  memcpy(z, "https://", 8), memcpy(z + 8, t, l), z[8 + l] = 0;
  if (char* k = strchr(z, '#')) *k = 0;
  return true;
}
static bool verweis(const char* seite, const char* link, char* z, size_t max) {  // Verweis auf der Seite -> vollständige Adresse
  char b[600];
  if (!*link) return false;
  size_t art = 0;                                               // „javascript:“, „mailto:“: führt nirgendwo hin
  while ((klein(link[art]) >= 'a' && klein(link[art]) <= 'z') || (art && (ziffer(link[art]) || link[art] == '+' || link[art] == '-'))) ++art;
  if (art && link[art] == ':') return !strncmp(link + art, "://", 3) && Zeitung::adresse(link, z, max);
  if (!strncmp(link, "//", 2)) return Zeitung::adresse(link + 2, z, max);
  const char* w = strchr(seite + 8, '/');
  int l = static_cast<int>(w ? w - seite : static_cast<long>(strlen(seite)));
  if (*link != '/') {
    const char* e = seite + strcspn(seite, "?#");
    while (e > seite + l && e[-1] != '/') --e;
    if (e > seite + l) l = static_cast<int>(e - seite);
    snprintf(b, sizeof b, "%.*s%s%s", l, seite, seite[l - 1] == '/' ? "" : "/", link);
  } else snprintf(b, sizeof b, "%.*s%s", l, seite, link);
  return Zeitung::adresse(b, z, max);
}

// ---------------------------------------------------------------- Text
static size_t alsUtf8(char* z, uint32_t c) {
  if (c < 0x80) return z[0] = static_cast<char>(c), 1;
  if (c < 0x800) return z[0] = static_cast<char>(0xC0 | c >> 6), z[1] = static_cast<char>(0x80 | (c & 63)), 2;
  if (c < 0x10000) return z[0] = static_cast<char>(0xE0 | c >> 12), z[1] = static_cast<char>(0x80 | (c >> 6 & 63)), z[2] = static_cast<char>(0x80 | (c & 63)), 3;
  return z[0] = static_cast<char>(0xF0 | c >> 18), z[1] = static_cast<char>(0x80 | (c >> 12 & 63)), z[2] = static_cast<char>(0x80 | (c >> 6 & 63)), z[3] = static_cast<char>(0x80 | (c & 63)), 4;
}
static uint32_t westlich(uint8_t c) {  // Windows-1252, zugleich ISO 8859-1
  static const uint16_t k[32] = {0x20AC, 0, 0x201A, 0x192, 0x201E, 0x2026, 0x2020, 0x2021, 0x2C6, 0x2030, 0x160, 0x2039, 0x152, 0, 0x17D, 0, 0, 0x2018, 0x2019, 0x201C, 0x201D, 0x2022, 0x2013, 0x2014, 0x2DC, 0x2122, 0x161, 0x203A, 0x153, 0, 0x17E, 0x178};
  return c < 0x80 || c > 0x9F ? c : k[c - 0x80] ? k[c - 0x80] : ' ';
}
static size_t verweiszeichen(const char* p, uint32_t* c) {  // „&auml;“ -> Länge und Zeichen, 0 = keins
  static const struct { const char* n; uint16_t c; } k[] = {{"amp;", '&'}, {"lt;", '<'}, {"gt;", '>'}, {"quot;", '"'}, {"apos;", '\''}, {"nbsp;", ' '}, {"auml;", 0xE4}, {"ouml;", 0xF6}, {"uuml;", 0xFC}, {"Auml;", 0xC4}, {"Ouml;", 0xD6}, {"Uuml;", 0xDC},
    {"szlig;", 0xDF}, {"eacute;", 0xE9}, {"egrave;", 0xE8}, {"agrave;", 0xE0}, {"ndash;", 0x2013}, {"mdash;", 0x2013}, {"bdquo;", 0x201E}, {"ldquo;", 0x201C}, {"rdquo;", 0x201D}, {"sbquo;", 0x201A}, {"lsquo;", 0x2018}, {"rsquo;", 0x2019}, {"laquo;", 0xAB},
    {"raquo;", 0xBB}, {"hellip;", 0x2026}, {"euro;", 0x20AC}, {"shy;", 0}};
  if (p[1] == '#') {
    const bool hex = p[2] == 'x' || p[2] == 'X';
    uint32_t v = 0;
    size_t i = hex ? 3 : 2;
    const size_t ab = i;
    for (; i < ab + 7; ++i) {
      const char d = klein(p[i]);
      if (ziffer(d)) v = v * (hex ? 16 : 10) + static_cast<uint32_t>(d - '0');
      else if (hex && d >= 'a' && d <= 'f') v = v * 16 + static_cast<uint32_t>(d - 'a' + 10);
      else break;
    }
    if (i == ab || p[i] != ';') return 0;
    *c = v < 0x80 || v > 0x9F ? v : westlich(static_cast<uint8_t>(v));
    if (*c > 0x10FFFF || (*c >= 0xD800 && *c < 0xE000) || *c == 0xAD || *c == 0x200B || *c == 0xFEFF) *c = 0;
    return i + 1;
  }
  for (const auto& e : k) if (const size_t l = strlen(e.n); !strncmp(p + 1, e.n, l)) return *c = e.c, l + 1;
  return 0;
}
static size_t gueltig(const char* p) {  // Länge eines UTF-8-Zeichens, 0 = keins
  const auto b = [&](int i) { return static_cast<uint8_t>(p[i]); };
  const auto f = [&](int i) { return (b(i) & 0xC0) == 0x80; };
  if (b(0) < 0x80) return 1;
  if (b(0) >= 0xC2 && b(0) < 0xE0) return f(1) ? 2 : 0;
  if ((b(0) & 0xF0) == 0xE0) return f(1) && f(2) && !(b(0) == 0xE0 && b(1) < 0xA0) && !(b(0) == 0xED && b(1) > 0x9F) ? 3 : 0;
  if (b(0) >= 0xF0 && b(0) < 0xF5) return f(1) && f(2) && f(3) && !(b(0) == 0xF0 && b(1) < 0x90) && !(b(0) == 0xF4 && b(1) > 0x8F) ? 4 : 0;
  return 0;
}
// Manche Zeitungen verpacken doppelt („&amp;auml;“, „&lt;b&gt;“), darum zwei Runden
void Zeitung::klartext(char* t) {
  for (int runde = 0; runde < 2; ++runde) {
    size_t n = 0;
    for (const char* p = t; *p;) {
      char b[4];
      size_t l = 0;
      if (!strncmp(p, "<![CDATA[", 9)) { p += 9; continue; }
      if (!strncmp(p, "]]>", 3)) { p += 3; continue; }
      if (*p == '<' && (p[1] == '/' || p[1] == '!' || (klein(p[1]) >= 'a' && klein(p[1]) <= 'z'))) { while (*p && *p != '>') ++p; if (*p) ++p; b[0] = ' ', l = 1; }
      else if (uint32_t c = 0; *p == '&' && (l = verweiszeichen(p, &c)) > 0) { p += l; l = c ? alsUtf8(b, c) : 0; }
      else if ((l = gueltig(p)) > 0) memcpy(b, p, l), p += l;
      else { ++p; continue; }
      if (l == 1 && static_cast<uint8_t>(b[0]) <= ' ') { if (!n || t[n - 1] == ' ') continue; b[0] = ' '; }
      memcpy(t + n, b, l), n += l;
    }
    while (n && t[n - 1] == ' ') --n;
    t[n] = 0;
  }
}
// Wortteile in Kleinbuchstaben. Lieber ein Text zu wenig: Das hier lesen Kinder
static const char* const kNie[] = {
    "krieg", " tote", " tot ", " tot.", "töt", "töd", " tod", "starb", "stirbt", "sterb", "leiche", "mord", "mörder", "anschlag", "terror", "attentat", "opfer", "verletzt",
    "waffen", "bombe", "rakete", "explosion", "militär", "soldat", "truppen", "angriff", "gefecht", "schlacht", "hinricht", "folter", "geisel", "entführ",
    "missbrauch", "vergewalt", "sexu", "porno", "erotik", "prostitu", "drogen", "alkohol", "suizid", "selbstmord", "gewalt", " haft", "inhaftier", "verhaft", "gefängnis",
    "verurteil", "freiheitsstrafe", "epstein", "nazi", "nationalsozial", "holocaust", "völkermord", "rassis", "absturz", "abgestürzt", "unglück", "katastroph",
    "erdbeben", "amok", "schieß", " schüsse", "erschoss", "putsch", "krebs", "seuche", "epidemie", "skandal", "abtreib", "sklav", "blut"};
static const char* const kNichtInMeldungen[] = {  // anderswo harmlos: „Gericht“ ist im Kochbuch etwas zu essen
    "unfall", "unfäll", "verungl", "kollision", "zusammenstoß", "überschl", "lebensgefahr", "leblos", "vermisst", "reanim", "schwer verl", "gestorben", "verstorben",
    "überfall", "überfäll", "raubüber", "räuber", "einbruch", "einbrech", "messer", "pistole", " schuss", "schüsse", "prügel", "schläger", "bedroh", "betrunken", "promille",
    "razzia", "polizei", "festgenommen", "festnahme", "staatsanwalt", "prozess", "angeklagt", "gericht", "ermittl", "großbrand", "wohnungsbrand", "brandstift", "flammen",
    "trauer", "bestatt", "todes", "nackt", "sex", "bordell", "cannabis", "kokain", "krank", "hetze", "extremis", "ukraine", "gaza", "bundeswehr", "drohne"};
bool Zeitung::fuerKinder(const char* t, bool meldung) {
  // In Stücken, die sich überlappen, so geht auch ein langer Text
  constexpr size_t kStueck = 200, kNoch = 40;
  for (;;) {
    char k[kStueck + 3];
    size_t n = 1, l = 0;
    k[0] = ' ';
    for (; t[l] && l < kStueck; ++l, ++n) k[n] = k[n - 1] == '\xC3' && static_cast<uint8_t>(t[l]) >= 0x80 && static_cast<uint8_t>(t[l]) <= 0x9E ? static_cast<char>(t[l] + 0x20) : leer(t[l]) ? ' ' : klein(t[l]);  // auch Ä Ö Ü
    if (!t[l]) k[n++] = ' ';
    k[n] = 0;
    for (const char* w : kNie) if (strstr(k, w)) return false;
    if (meldung) for (const char* w : kNichtInMeldungen) if (strstr(k, w)) return false;
    if (!t[l]) return true;
    size_t weiter = kStueck - kNoch;
    while (weiter > kStueck / 2 && !leer(t[weiter])) --weiter;  // am Wortanfang, sonst fände es „tot“ in „Schrotot“
    t += weiter + 1;
  }
}
// „Sun, 27 Dec 2026 14:05:00 +0100“, „27 Dec 2026 13:05 GMT“ oder „2026-12-27T14:05:00+01:00“
uint32_t Zeitung::zeit(const char* t) {
  static const char mon[] = "janfebmaraprmayjunjulaugsepoctnovdec";
  auto zahl = [&](int* v, int stellen) { while (leer(*t)) ++t; if (!ziffer(*t)) return false; *v = 0; for (int i = 0; i < stellen && ziffer(*t); ++i) *v = *v * 10 + *t++ - '0'; return true; };
  int j, m = 0, d, h = 0, min = 0, s = 0;
  while (leer(*t)) ++t;
  if (ziffer(t[0]) && ziffer(t[1]) && ziffer(t[2]) && ziffer(t[3])) {
    if (!zahl(&j, 4) || *t++ != '-' || !zahl(&m, 2) || *t++ != '-' || !zahl(&d, 2)) return 0;
    if (*t == 'T' || *t == 't' || *t == ' ') ++t;
  } else {
    while (*t && !ziffer(*t)) ++t;
    if (!zahl(&d, 2)) return 0;
    while (*t && !(klein(*t) >= 'a' && klein(*t) <= 'z')) ++t;
    if (!t[0] || !t[1] || !t[2]) return 0;
    for (int i = 0; i < 12; ++i) if (gleich(t, mon + i * 3, 3)) m = i + 1;
    while (klein(*t) >= 'a' && klein(*t) <= 'z') ++t;
    if (!zahl(&j, 4)) return 0;
    if (j < 100) j += 2000;
  }
  if (m < 1 || m > 12 || d < 1 || d > 31 || j < 1980 || j > 2100) return 0;
  if (zahl(&h, 2) && *t == ':' && (++t, zahl(&min, 2)) && *t == ':') ++t, zahl(&s, 2);
  if (h > 23 || min > 59) return 0;
  if (*t == '.') for (++t; ziffer(*t); ++t) {}
  while (leer(*t)) ++t;
  int zone = 0;
  if (*t == '+' || *t == '-') { const int v = *t++ == '-' ? -1 : 1; int a = 0, b = 0; zahl(&a, 2); if (*t == ':') ++t; zahl(&b, 2); zone = v * (a * 60 + b); }
  else if (gleich(t, "cest", 4)) zone = 120;
  else if (gleich(t, "cet", 3)) zone = 60;
  j -= m <= 2;
  const int era = j / 400, y = j - era * 400, q = (153 * (m > 2 ? m - 3 : m + 9) + 2) / 5 + d - 1;
  const int64_t tag = era * 146097LL + y * 365 + y / 4 - y / 100 + q - 719468, r = tag * 86400 + h * 3600 + min * 60 + s - zone * 60;
  return r > 0 ? static_cast<uint32_t>(r) : 0;
}

// ---------------------------------------------------------------- Feed lesen
// Inhalt des Elements „name“ zwischen a und e, roh. Nur ganze Namen: „title“ ist nicht „titlebar“, „media:title“ zählt nicht
static bool element(const char* a, const char* e, const char* name, const char** von, const char** bis, const char** marke = nullptr) {
  const size_t n = strlen(name);
  for (const char* p = a; p < e; ++p) {
    if (*p != '<') continue;
    if (!strncmp(p, "<![CDATA[", 9)) { const char* z = finde(p, e, "]]>"); if (!z) return false; p = z + 2; continue; }  // was im Vorspann steht, ist keine Marke
    if (p + n + 1 >= e || !gleich(p + 1, name, n) || !(leer(p[n + 1]) || p[n + 1] == '>' || p[n + 1] == '/')) continue;
    const char* z = p;
    while (z < e && *z != '>') ++z;
    if (z >= e) return false;
    if (marke) *marke = p;
    *von = z + 1;
    if (z[-1] == '/') return *bis = *von, true;
    for (const char* q = *von; q < e; ++q) {
      if (*q != '<') continue;
      if (!strncmp(q, "<![CDATA[", 9)) { const char* y = finde(q, e, "]]>"); if (!y) return false; q = y + 2; continue; }
      if (q[1] == '/' && gleich(q + 2, name, n)) return *bis = q, true;
    }
    return false;
  }
  return false;
}
static void nimm(char* z, size_t max, const char* a, const char* b, bool latin) {  // kürzt an einer Wortgrenze
  char t[1200];
  size_t n = 0;
  for (; a < b && n + 5 < sizeof t; ++a) if (latin && static_cast<uint8_t>(*a) >= 0x80) n += alsUtf8(t + n, westlich(static_cast<uint8_t>(*a))); else t[n++] = *a;
  t[n] = 0;
  Zeitung::klartext(t);
  if (strlen(t) < max) { strcpy(z, t); return; }
  kopiere(z, max - 3, t);
  if (char* l = strrchr(z, ' '); l && l > z + max / 2) *l = 0;
  strcat(z, "…");
}
static bool eigenschaft(const char* p, const char* e, const char* name, char* z, size_t max) {  // name="…" in einer Marke
  const size_t n = strlen(name);
  *z = 0;
  for (; p + n + 2 < e && *p != '>'; ++p) {
    if (!leer(*p) || !gleich(p + 1, name, n)) continue;
    const char* q = p + 1 + n;
    while (q < e && leer(*q)) ++q;
    if (*q != '=') continue;
    do ++q; while (q < e && leer(*q));
    const char a = *q;
    if (a != '"' && a != '\'') continue;
    const char* r = ++q;
    while (r < e && *r != a) ++r;
    if (r >= e || static_cast<size_t>(r - q) >= max) return false;
    memcpy(z, q, static_cast<size_t>(r - q)), z[r - q] = 0;
    Zeitung::klartext(z);
    return true;
  }
  return false;
}
bool Zeitung::lies(Quelle& q, char* p, uint32_t jetzt, char* feed) {
  const char* e = p + strlen(p);
  *feed = 0;
  const char* kopfEnde = p + (e - p > 300 ? 300 : e - p);
  const bool latin = (finde(p, kopfEnde, "iso-8859-1") || finde(p, kopfEnde, "windows-1252")) && finde(p, kopfEnde, "<?xml");
  const char* anfang = p + (e - p > 3000 ? 3000 : e - p);
  const bool atom = finde(p, anfang, "<feed"), rss = finde(p, anfang, "<rss") || finde(p, anfang, "<rdf:rdf");
  if (!atom && !rss) {  // eine Webseite: Sie nennt ihren Feed im Kopf
    for (const char* l = p; (l = finde(l, e, "<link")); ++l) {
      char art[60], u[kUrl];
      const char* z = l;
      while (z < e && *z != '>') ++z;
      if (eigenschaft(l + 5, z + 1 < e ? z + 1 : e, "type", art, sizeof art) && (strstr(art, "rss+xml") || strstr(art, "atom+xml")) && eigenschaft(l + 5, z + 1 < e ? z + 1 : e, "href", u, sizeof u)) { strcpy(feed, u); break; }
    }
    return false;
  }
  const char *a, *b, *marke = atom ? "<entry" : "<item";
  const char* m = finde(p, e, marke);
  while (m && !(leer(m[strlen(marke)]) || m[strlen(marke)] == '>')) m = finde(m + 1, e, marke);  // „<items>“ in RDF
  if (element(p, m ? m : e, "title", &a, &b)) nimm(q.name, sizeof q.name, a, b, latin);
  q.n = q.ausgelassen = 0;
  while (m && q.n < kJe) {
    const char* z = finde(m, e, atom ? "</entry>" : "</item>");
    if (!z) break;
    Meldung neu;
    char u[600] = "", t[80];
    if (element(m + 1, z, "title", &a, &b)) nimm(neu.titel, sizeof neu.titel, a, b, latin);
    for (const char *s = m + 1, *x; element(s, z, "link", &a, &b, &x); s = a) {
      if (!atom) { if (static_cast<size_t>(b - a) < sizeof u) memcpy(u, a, static_cast<size_t>(b - a)), u[b - a] = 0, klartext(u); break; }
      if ((!eigenschaft(x + 5, z, "rel", t, sizeof t) || !strcmp(t, "alternate")) && eigenschaft(x + 5, z, "href", u, sizeof u)) break;
      u[0] = 0;
    }
    if (!verweis(q.url, u, neu.link, sizeof neu.link)) neu.link[0] = 0;
    static const char* const kZeit[] = {"pubdate", "dc:date", "published", "updated"};
    for (const char* n : kZeit) if (!neu.zeit && element(m + 1, z, n, &a, &b) && static_cast<size_t>(b - a) < sizeof t) memcpy(t, a, static_cast<size_t>(b - a)), t[b - a] = 0, klartext(t), neu.zeit = zeit(t);
    bool doppelt = false;
    for (int i = 0; i < q.n; ++i) doppelt |= !strcmp(q.m[i].titel, neu.titel);
    if (!neu.titel[0] || doppelt || (neu.zeit && neu.zeit + 4 * 86400u < jetzt)) {}
    else if (!fuerKinder(neu.titel)) ++q.ausgelassen;
    else q.m[q.n++] = neu;
    m = finde(z, e, marke);
  }
  return true;
}

int Zeitung::neu(const char* url) {
  for (int i = 0; i < n; ++i) if (!strcmp(quelle[i].url, url)) return -2;
  if (n == kQuellen) return -1;
  quelle[n] = Quelle();
  strcpy(quelle[n].url, url);
  return n++;
}
void Zeitung::weg(int i) {
  for (--n; i < n; ++i) quelle[i] = quelle[i + 1];
  quelle[n] = Quelle();
}
bool Zeitung::hole(Http& h, int i, char* p, size_t max, uint32_t jetzt) {
  static Quelle q;  // während des Wartens kann jemand die Liste ändern
  q = quelle[i];
  char url[kUrl], ziel[600];
  strcpy(url, q.url);
  bool feed = false, webseite = false;
  int s = 0;
  q.fehler[0] = 0;
  for (int schritt = 0; schritt < 6; ++schritt) {
    size_t l;
    ziel[0] = 0;
    s = h.ruf("GET", url, "Accept: application/rss+xml, application/atom+xml, application/xml, text/html\r\n", nullptr, 0, p, max, &l, 20000, false, ziel, sizeof ziel);
    char neu[kUrl];
    if (s > 300 && s < 400) { if (!verweis(url, ziel, neu, sizeof neu)) { s = 404; break; } strcpy(url, neu); continue; }
    if (s != 200) break;
    char roh[kUrl];
    if ((feed = lies(q, p, jetzt, roh)) || webseite) break;
    webseite = true;
    if (!verweis(url, roh, neu, sizeof neu)) break;
    strcpy(url, neu);
  }
  if (feed) q.stand = jetzt;
  else if (s == 200) strcpy(q.fehler, "Hier gibt es keinen Feed. Trag die Adresse des RSS-Feeds selbst ein.");
  else snprintf(q.fehler, sizeof q.fehler, "%s", !s ? "Die Seite ist gerade nicht erreichbar." : s == 403 || s == 429 ? "Die Zeitung lässt die Basis gerade nicht herein." : s >= 500 ? "Die Zeitung hat gerade eine Störung." : "Diese Adresse gibt es dort nicht.");
  if (!q.name[0]) { const char* r = q.url + 8; if (!strncmp(r, "www.", 4)) r += 4; snprintf(q.name, sizeof q.name, "%.*s", static_cast<int>(strcspn(r, "/?") < kName - 1 ? strcspn(r, "/?") : kName - 1), r); }
  for (int k = 0; k < n; ++k) if (!strcmp(quelle[k].url, q.url)) quelle[k] = q;
  return feed || s == 200;
}

static void uhr(char* z, size_t max, uint32_t t, uint32_t jetzt) {
  const uint32_t w = Wetter::ortszeit(t), h = Wetter::ortszeit(jetzt);
  static const char* const kTag[] = {"Do", "Fr", "Sa", "So", "Mo", "Di", "Mi"};
  if (!t || t > jetzt + 86400) *z = 0;
  else if (w / 86400 == h / 86400) snprintf(z, max, "%02u:%02u", static_cast<unsigned>(w % 86400 / 3600), static_cast<unsigned>(w % 3600 / 60));
  else snprintf(z, max, "%s %02u:%02u", kTag[w / 86400 % 7], static_cast<unsigned>(w % 86400 / 3600), static_cast<unsigned>(w % 3600 / 60));
}
void Zeitung::json(Schreiber& s, uint32_t jetzt) const {
  s.f("{\"quellen\":[");
  for (int i = 0; i < n; ++i) {
    const Quelle& q = quelle[i];
    s.f("%s{\"url\":", i ? "," : ""), s.text(q.url), s.f(",\"name\":"), s.text(q.name), s.f(",\"fehler\":"), s.text(q.fehler), s.f(",\"gefunden\":%s", q.gefunden ? "true" : "false"), s.f(",\"stand\":%u,\"meldungen\":%d,\"ausgelassen\":%d}", static_cast<unsigned>(q.stand), q.n, q.ausgelassen);
  }
  s.f("],\"meldungen\":[");
  // Reihum aus allen Quellen, damit keine die andere verdrängt
  int da = 0;
  for (int k = 0; k < kJe; ++k) for (int i = 0; i < n && da < kZeigen; ++i) {
    if (k >= quelle[i].n) continue;
    const Meldung& m = quelle[i].m[k];
    char u[16];
    uhr(u, sizeof u, m.zeit, jetzt);
    s.f("%s{\"t\":", da++ ? "," : ""), s.text(m.titel), s.f(",\"q\":"), s.text(quelle[i].name), s.f(",\"u\":\"%s\",\"l\":", u), s.text(m.link), s.f("}");
  }
  s.f("]}");
}
