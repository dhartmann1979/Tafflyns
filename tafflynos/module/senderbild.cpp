// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
#include "senderbild.h"
#include "../sprache/http.h"
#include "wetter.h"

#include <stdio.h>
#include <string.h>

namespace senderbild {
static char klein(char c) { return c >= 'A' && c <= 'Z' ? static_cast<char>(c + 32) : c; }
static const char* suche(const char* t, const char* ende, const char* w) {  // w klein geschrieben
  const size_t l = strlen(w);
  for (; t + l <= ende; ++t) {
    size_t i = 0;
    while (i < l && klein(t[i]) == w[i]) ++i;
    if (i == l) return t;
  }
  return nullptr;
}
static bool hat(const char* t, const char* w) { return suche(t, t + strlen(t), w) != nullptr; }

bool taugt(const char* u) {
  const char* h = !strncmp(u, "http://", 7) ? u + 7 : !strncmp(u, "https://", 8) ? u + 8 : nullptr;
  if (!h || !*h || *h == '/' || strlen(u) >= kLang) return false;
  for (const char* p = u; *p; ++p) if (*p <= ' ' || *p > 126 || strchr("<>\"'\\`{}|^", *p)) return false;
  // Nur Namen mit Punkt. Zahlen, Zugangsdaten und Namen aus dem Heimnetz nicht: Das Verzeichnis kann jeder füllen
  char n[128];
  size_t l = 0;
  while (h[l] && !strchr("/?#:", h[l])) { if (l + 1 >= sizeof n || h[l] == '@') return false; n[l] = klein(h[l]); ++l; }
  n[l] = 0;
  if (strchr(h, '@')) return false;
  const char* e = strrchr(n, '.');
  if (!e || !e[1] || (e[1] >= '0' && e[1] <= '9')) return false;
  static const char* const kHeim[] = {".local", ".lan", ".home", ".box", ".internal", ".localhost", ".arpa"};
  for (const char* w : kHeim) if (!strcmp(e, w)) return false;
  return true;
}

static bool passt(const char* u, const char* endung) {  // Endung vor ? oder #
  const size_t l = strcspn(u, "?#"), k = strlen(endung);
  if (l < k) return false;
  for (size_t i = 0; i < k; ++i) if (klein(u[l - k + i]) != endung[i]) return false;
  return true;
}
Art art(const char* u) {
  if (!taugt(u)) return Art::Keine;
  if (hat(u, "youtube.com/embed/") || hat(u, "youtube-nocookie.com/embed/")) return Art::Youtube;
  if (passt(u, ".m3u8") || passt(u, ".mp4") || passt(u, ".webm")) return Art::Video;
  return Art::Bild;
}

// Aus „/cam.jpg“ und der Adresse der Seite eine ganze Adresse. a..e: Text im Attribut
static bool voll(const char* basis, const char* a, const char* e, char* z) {
  char w[kLang];
  size_t n = 0;
  while (a < e && (*a == ' ' || *a == '\n' || *a == '\t' || *a == '\r')) ++a;
  while (a < e) {
    if (*a == '\\' && a + 1 < e && a[1] == '/') { ++a; continue; }  // in Skripten steht „\/“
    if (n + 1 >= sizeof w) return false;
    if (e - a >= 5 && !strncmp(a, "&amp;", 5)) { w[n++] = '&'; a += 5; continue; }
    w[n++] = *a++;
  }
  w[n] = 0;
  const char* const h = strstr(basis, "://");
  if (!n || !h) return false;
  const size_t art = static_cast<size_t>(h - basis), wirt = art + 3 + strcspn(h + 3, "/?#");
  int l;
  if (strstr(w, "://")) l = snprintf(z, kLang, "%s", w);
  else if (w[0] == '/' && w[1] == '/') l = snprintf(z, kLang, "%.*s:%s", static_cast<int>(art), basis, w);
  else if (w[0] == '/') l = snprintf(z, kLang, "%.*s%s", static_cast<int>(wirt), basis, w);
  else if (w[0] == '#' || strchr(w, ':')) return false;
  else {
    size_t o = strcspn(basis, "?#");
    while (o > wirt && basis[o - 1] != '/') --o;
    l = snprintf(z, kLang, "%.*s%s%s", static_cast<int>(o), basis, o == wirt ? "/" : "", w);
  }
  return l > 0 && l < static_cast<int>(kLang) && taugt(z);
}

Art finde(const char* t, const char* basis, bool nurKamera, char* kam, char* weiter) {
  *kam = 0;
  if (weiter) *weiter = 0;
  Art beste = Art::Keine;
  char u[kLang];
  // Jede Zeichenkette in Anführungszeichen ansehen, so findet sich auch, was in Skripten steht
  for (const char* p = t; *p; ++p) {
    if (*p != '"' && *p != '\'') continue;
    const char* e = p + 1;
    while (*e && *e != *p && *e != '\n' && *e != '<' && e - p < static_cast<int>(kLang)) ++e;
    if (*e != *p) continue;
    const char* a = p + 1;
    const char* vor = p;                      // Name des Attributs davor
    while (vor > t && (vor[-1] == ' ' || vor[-1] == '=')) --vor;
    const bool verweis = vor - t >= 4 && klein(vor[-1]) == 'f' && klein(vor[-2]) == 'e' && klein(vor[-3]) == 'r' && klein(vor[-4]) == 'h';
    const size_t l = static_cast<size_t>(e - a);
    const bool kamera = suche(a, e, "cam") && !suche(a, e, "campaign") && !suche(a, e, "camp");
    const bool yt = suche(a, e, "youtube.com/embed/") || suche(a, e, "youtube-nocookie.com/embed/");
    if (l > 4 && !verweis && (yt || suche(a, e, ".m3u8") || suche(a, e, ".mp4") || (kamera && (suche(a, e, ".jpg") || suche(a, e, ".jpeg") || suche(a, e, ".png")))) && (!nurKamera || kamera)) {
      if (voll(basis, a, e, u)) {
        const Art x = art(u);
        // Video vor YouTube vor Einzelbild
        const auto wert = [](Art y) { return y == Art::Video ? 3 : y == Art::Youtube ? 2 : y == Art::Bild ? 1 : 0; };
        if (wert(x) > wert(beste)) beste = x, strcpy(kam, u);
      }
    } else if (weiter && !*weiter && verweis && (suche(a, e, "webcam") || suche(a, e, "studiocam") || suche(a, e, "studio-cam") || suche(a, e, "livecam") || suche(a, e, "studio-live")) && voll(basis, a, e, u) &&
               !passt(u, ".jpg") && !passt(u, ".png") && !passt(u, ".css") && !passt(u, ".js")) strcpy(weiter, u);
    p = e;
  }
  return beste;
}

// Webseiten sind oft groß: Was nicht hineinpasst, wird nicht durchsucht
static int hole(Http& h, char* url, char* p, size_t max) {
  char ziel[600];
  for (int i = 0; i < 4; ++i) {
    size_t n;
    ziel[0] = 0;
    const int s = h.ruf("GET", url, "Accept: text/html\r\n", nullptr, 0, p, max, &n, 12000, false, ziel, sizeof ziel);
    if (s < 300 || s > 399) return s;
    if (strlen(ziel) >= kLang || !taugt(ziel)) return 404;
    strcpy(url, ziel);
  }
  return 404;
}
bool webcam(Http& h, const char* seite, char* p, size_t max, char* kam, Art* a) {
  *kam = 0, *a = Art::Keine;
  if (!taugt(seite)) return true;
  char url[kLang], weiter[kLang];
  strcpy(url, seite);
  int s = hole(h, url, p, max);
  if (!s) return false;
  if (s != 200) return true;
  *a = finde(p, url, true, kam, weiter);
  if (*a != Art::Keine || !*weiter) return true;
  strcpy(url, weiter);
  if (hole(h, url, p, max) == 200) *a = finde(p, url, false, kam, nullptr);
  return true;
}

bool nachschlagen(Http& h, const char* sender, char* p, size_t max, char* logo, char* seite) {
  char q[780], url[900];
  *logo = *seite = 0;
  if (!urlText(q, sizeof q, sender)) return true;
  static const char* const kWo[] = {"all", "de1", "fi1"};
  for (const char* wo : kWo) {
    size_t n;
    snprintf(url, sizeof url, "https://%s.api.radio-browser.info/json/stations/byurl?url=%s", wo, q);
    const int s = h.hole(url, "", p, max, &n, 12000);
    if (!s) continue;
    if (s == 200)
      for (Json j = Json(p)[0]; j; j = j.weiter()) {
        if (!*logo && (!j["favicon"].text(logo, kLang) || !taugt(logo))) *logo = 0;
        if (!*seite && (!j["homepage"].text(seite, kLang) || !taugt(seite))) *seite = 0;
        if (*logo && *seite) break;
      }
    return true;
  }
  return false;
}
}  // namespace senderbild
