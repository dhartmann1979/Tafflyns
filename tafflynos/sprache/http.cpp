// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
#include "http.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifndef TAFFLYN_VERSION
#define TAFFLYN_VERSION "0"
#endif

// ---------------------------------------------------------------- JSON
static bool frei(char c) { return c == ' ' || c == '\t' || c == '\n' || c == '\r'; }
void Json::leer() { while (p_ && frei(*p_)) ++p_; if (p_ && !*p_) p_ = nullptr; }

const char* Json::ueber(const char* p) {  // hinter den Wert, nullptr = kaputt
  while (frei(*p)) ++p;
  if (*p == '"') { for (++p; *p && *p != '"'; ++p) if (*p == '\\' && !*++p) return nullptr; return *p ? p + 1 : nullptr; }
  if (*p == '{' || *p == '[') {
    int tief = 0;
    for (; *p; ++p) {
      if (*p == '"') { if (!(p = ueber(p))) return nullptr; --p; continue; }
      if (*p == '{' || *p == '[') ++tief;
      if ((*p == '}' || *p == ']') && !--tief) return p + 1;
    }
    return nullptr;
  }
  const char* a = p;
  while (*p && !frei(*p) && !strchr(",]}", *p)) ++p;
  return p > a ? p : nullptr;
}

Json Json::erstes() const {
  Json j;
  if (art() != '{') return j;
  const char* p = p_ + 1;
  while (frei(*p)) ++p;
  if (*p != '"') return j;
  j.n_ = p;
  if (!(p = ueber(p))) return Json();
  while (frei(*p)) ++p;
  if (*p != ':') return Json();
  j.p_ = p + 1;
  j.leer();
  return j;
}
Json Json::weiter() const {
  Json j;
  if (!p_) return j;
  const char* p = ueber(p_);
  while (p && frei(*p)) ++p;
  if (!p || *p != ',') return j;
  ++p;
  if (!n_) { j.p_ = p; j.leer(); return j; }
  while (frei(*p)) ++p;
  if (*p != '"') return j;
  j.n_ = p;
  if (!(p = ueber(p))) return Json();
  while (frei(*p)) ++p;
  if (*p != ':') return Json();
  j.p_ = p + 1;
  j.leer();
  return j;
}
bool Json::name(char* z, size_t max) const { Json j; j.p_ = n_; return j.text(z, max); }
Json Json::operator[](const char* name) const {
  const size_t l = strlen(name);
  for (Json j = erstes(); j; j = j.weiter()) if (!strncmp(j.n_ + 1, name, l) && j.n_[l + 1] == '"') return j;
  return Json();
}
Json Json::operator[](int i) const {
  Json j;
  if (art() != '[') return j;
  j.p_ = p_ + 1;
  j.leer();
  if (j.art() == ']') return Json();
  while (j && i-- > 0) j = j.weiter();
  return j;
}
int Json::zahl(int sonst) const { return p_ && (*p_ == '-' || (*p_ >= '0' && *p_ <= '9')) ? static_cast<int>(strtol(p_, nullptr, 10)) : sonst; }
bool Json::ist(const char* t) const { char z[64]; return text(z, sizeof z) && !strcmp(z, t); }
size_t Json::roh(char* z, size_t max) const {
  const char* e = p_ ? ueber(p_) : nullptr;
  const size_t n = e ? static_cast<size_t>(e - p_) : 0;
  if (!n || n >= max) return 0;
  memcpy(z, p_, n);
  z[n] = 0;
  return n;
}
static uint32_t hex4(const char* p) {
  uint32_t v = 0;
  for (int i = 0; i < 4; ++i) { const char c = p[i]; v = v << 4 | static_cast<uint32_t>(c >= '0' && c <= '9' ? c - '0' : (c | 32) >= 'a' && (c | 32) <= 'f' ? (c | 32) - 'a' + 10 : 16); if (!c) return 0xFFFD; }
  return v > 0xFFFF ? 0xFFFD : v;
}
bool Json::text(char* z, size_t max) const {
  if (!max) return false;
  *z = 0;
  if (art() != '"') return false;
  size_t n = 0;
  for (const char* p = p_ + 1; *p && *p != '"'; ++p) {
    char b[5] = {*p};
    if (*p == '\\') {
      switch (*++p) {
        case 0: return false;
        case 'n': b[0] = '\n'; break;
        case 't': b[0] = '\t'; break;
        case 'r': b[0] = '\r'; break;
        case 'b': case 'f': b[0] = ' '; break;
        case 'u': {
          uint32_t u = hex4(p + 1);
          for (int i = 0; i < 4 && p[1]; ++i) ++p;
          if (u >= 0xD800 && u < 0xDC00 && p[1] == '\\' && p[2] == 'u') { const uint32_t w = hex4(p + 3); if (w >= 0xDC00 && w < 0xE000) u = 0x10000 + ((u - 0xD800) << 10) + (w - 0xDC00), p += 6; }
          if ((u >= 0xD800 && u < 0xE000) || !u) u = 0xFFFD;
          if (u < 0x80) b[0] = static_cast<char>(u);
          else if (u < 0x800) b[0] = static_cast<char>(0xC0 | u >> 6), b[1] = static_cast<char>(0x80 | (u & 63));
          else if (u < 0x10000) b[0] = static_cast<char>(0xE0 | u >> 12), b[1] = static_cast<char>(0x80 | (u >> 6 & 63)), b[2] = static_cast<char>(0x80 | (u & 63));
          else b[0] = static_cast<char>(0xF0 | u >> 18), b[1] = static_cast<char>(0x80 | (u >> 12 & 63)), b[2] = static_cast<char>(0x80 | (u >> 6 & 63)), b[3] = static_cast<char>(0x80 | (u & 63));
          break;
        }
        default: b[0] = *p;
      }
    }
    const size_t l = strlen(b);
    if (n + l >= max) { while (n && (z[n - 1] & 0xC0) == 0x80) --n; if (n && (z[n - 1] & 0x80)) --n; z[n] = 0; return false; }
    memcpy(z + n, b, l);
    z[n += l] = 0;
  }
  return true;
}
size_t jsonText(char* z, size_t n, size_t max, const char* t) {
  auto raus = [&](char c) { if (n + 1 < max) z[n] = c; ++n; };
  raus('"');
  for (; *t; ++t) {
    const uint8_t c = static_cast<uint8_t>(*t);
    if (c < 32 || c == 127) { char b[7]; snprintf(b, sizeof b, "\\u%04x", c); for (const char* p = b; *p; ++p) raus(*p); continue; }
    if (c == '"' || c == '\\') raus('\\');
    raus(*t);
  }
  raus('"');
  if (n < max) z[n] = 0;
  return n;
}

// ---------------------------------------------------------------- HTTP
int Http::sende(const char* url, const char* kopf, const char* text, char* z, size_t max, uint32_t frist) {
  char k[900];
  if (snprintf(k, sizeof k, "Content-Type: application/json\r\n%s", kopf) >= static_cast<int>(sizeof k)) return 0;
  const Teil t{text, strlen(text)};
  size_t n;
  return ruf("POST", url, k, &t, 1, z, max, &n, frist);
}

int Http::ruf(const char* art, const char* url, const char* kopf, const Teil* t, int teile, char* z, size_t max, size_t* aus, uint32_t frist, bool strom, char* ziel, size_t zmax) {
  if (zmax) ziel[0] = 0;
  *aus = 0;
  if (max) z[0] = 0;
  const bool s = !strncmp(url, "https://", 8);
  if (!s && strncmp(url, "http://", 7)) return 0;
  const char* h = url + (s ? 8 : 7);
  const char* pfad = h;
  while (*pfad && *pfad != '/') ++pfad;
  char host[128];
  const size_t hl = static_cast<size_t>(pfad - h);
  if (!hl || hl >= sizeof host) return 0;
  memcpy(host, h, hl), host[hl] = 0;
  uint16_t port = s ? 443 : 80;
  if (char* d = strchr(host, ':')) port = static_cast<uint16_t>(atoi(d + 1)), *d = 0;
  const unsigned long ab = plattform::ms();
  auto zeit = [&] { return plattform::ms() - ab < frist; };
  struct Zu { Netzleitung& n; ~Zu() { n.trenne(); } } zu{netz_};
  if (!netz_.verbinde(host, port)) return 0;
  Leitung& l = s ? static_cast<Leitung&>(tls_) : netz_;
  if (s) {
    if (!tls_.beginne(host, plattform::uhrzeit())) return 0;
    while (!tls_.bereit()) { if (!tls_.verbunden() || !zeit()) return 0; plattform::warte(5); }
  }
  size_t lang = 0;
  for (int i = 0; i < teile; ++i) lang += t[i].n;
  char k[2600];
  h = url + (s ? 8 : 7);
  int n = snprintf(k, sizeof k, "%s %s HTTP/1.1\r\nHost: %.*s\r\n%sConnection: close\r\nAccept-Encoding: identity\r\n%s", art, *pfad ? pfad : "/", static_cast<int>(hl), h, strncmp(kopf, "User-Agent:", 11) ? "User-Agent: TafflynOS/" TAFFLYN_VERSION "\r\n" : "", kopf);  // Wikipedia möchte mehr wissen
  if (n > 0 && n < static_cast<int>(sizeof k) && (teile || !strcmp(art, "POST"))) n += snprintf(k + n, sizeof k - static_cast<size_t>(n), "Content-Length: %u\r\n", static_cast<unsigned>(lang));
  if (n < 0 || n + 3 > static_cast<int>(sizeof k)) return 0;
  k[n++] = '\r', k[n++] = '\n';
  if (!l.schreibe(reinterpret_cast<const uint8_t*>(k), n)) return 0;
  for (int i = 0; i < teile; ++i)
    for (size_t o = 0; o < t[i].n;) {  // in Happen, damit die Leitung nicht alles auf einmal puffern muss
      const size_t m = t[i].n - o > 4096 ? 4096 : t[i].n - o;
      if (!l.schreibe(static_cast<const uint8_t*>(t[i].d) + o, static_cast<int>(m)) || !zeit()) return 0;
      o += m;
      plattform::warte(o % 65536 ? 0 : 5);
    }
  // Kopf und Inhalt Byte für Byte: Länge, Stücke („chunked“) oder bis zum Auflegen
  char zeile[2048];  // GitHubs unterschriebene Adressen sind rund 1000 Zeichen lang
  size_t zn = 0, rest = 0, zeilenAb = 0;
  laenge = 0;
  int status = 0;
  bool ereignis = false, inhalt = false, stuecke = false, hatLaenge = false;
  enum { Laenge, Daten, Ende } st = Laenge;
  uint8_t b[2048];
  for (;;) {
    const int m = l.lies(b, sizeof b);
    if (m <= 0) {
      if (!l.verbunden()) return inhalt && !stuecke && !hatLaenge ? status : 0;
      if (!zeit()) return 0;
      plattform::warte(4);
      continue;
    }
    for (int i = 0; i < m; ++i) {
      const char c = static_cast<char>(b[i]);
      if (!inhalt || (stuecke && st != Daten)) {
        if (c != '\n') { if (c != '\r' && zn < sizeof zeile - 1) zeile[zn++] = c; continue; }
        zeile[zn] = 0;
        const size_t zl = zn;
        zn = 0;
        if (inhalt) {
          if (st == Ende) { st = Laenge; continue; }  // Zeilenende nach einem Stück
          rest = strtoul(zeile, nullptr, 16);
          if (!rest) return status;
          st = Daten;
          continue;
        }
        if (!status) { status = !strncmp(zeile, "HTTP/1.", 7) && zl > 11 ? atoi(zeile + 9) : 0; if (!status) return 0; continue; }
        if (!zl) {
          if (status == 100) { status = 0; continue; }
          inhalt = true;
          if (hatLaenge && !rest) return status;
          continue;
        }
        for (char* p = zeile; *p && *p != ':'; ++p) if (*p >= 'A' && *p <= 'Z') *p = static_cast<char>(*p + 32);
        if (zmax && !strncmp(zeile, "location:", 9)) { const char* a = zeile + 9; while (*a == ' ') ++a; snprintf(ziel, zmax, "%s", strlen(a) < zmax ? a : ""); }
        if (!strncmp(zeile, "content-length:", 15)) hatLaenge = true, laenge = rest = strtoul(zeile + 15, nullptr, 10);
        if (!strncmp(zeile, "transfer-encoding:", 18) && strstr(zeile, "chunked")) stuecke = true;
        continue;
      }
      if (*aus + 1 >= max) return 0;
      z[(*aus)++] = c;
      z[*aus] = 0;
      if (strom && c == '\n') {
        const char* a = z + zeilenAb;
        if (!strncmp(a, "event: complete", 15) || !strncmp(a, "event: error", 12)) ereignis = true;
        else if (ereignis && !strncmp(a, "data:", 5)) return status;
        zeilenAb = *aus;
      }
      if ((stuecke || hatLaenge) && !--rest) { if (!stuecke) return status; st = Ende; }
    }
  }
}
