// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
#include "nachschlagen.h"

#include <stdio.h>
#include <string.h>

#include "tafflyn/artikel.hpp"
#include "zeitung.h"

#ifndef TAFFLYN_VERSION
#define TAFFLYN_VERSION "0"
#endif

using namespace tafflyn::artikel;
static_assert(kArten == Nachschlag::kHobbys);
#define WIKI "https://de.wikipedia.org"
#define KOCHBUCH "https://de.wikibooks.org"
#define FRAGE "/w/api.php?action=query&format=json&formatversion=2"
#define TEXT "&redirects=1&prop=extracts&explaintext=1&titles="
static const char* const kThema[Nachschlag::kThemen] = {"nachricht", "wissen", "rezept", "musik", "hobby", "wetter"};
template <class T, size_t N> static constexpr uint32_t zahlVon(T (&)[N]) { return N; }
static uint8_t byte(const char* p) { return static_cast<uint8_t>(*p); }
static bool faengtAn(const char* t, const char* a) { return !strncmp(t, a, strlen(a)); }

// ---------------------------------------------------------------- Text
void Nachschlag::glatt(char* t) {
  char* z = t;
  int klammer = 0;
  for (const char* p = t; *p; ++p) {
    char c = *p;
    if (byte(p) == 0xC2 && byte(p + 1) == 0xAD) { ++p; continue; }  // weiche Trennstelle
    if (byte(p) == 0xE2 && byte(p + 1) == 0x80 && byte(p + 2) >= 0x8B && byte(p + 2) <= 0x8F) { p += 2; continue; }  // unsichtbar
    if (byte(p) == 0xC2 && byte(p + 1) == 0xA0) c = ' ', ++p;
    if (c == '(' || c == '[') { ++klammer; continue; }  // Aussprache, Lebensdaten, „Bild“: liest es nicht vor
    if ((c == ')' || c == ']') && klammer) { --klammer; continue; }
    if (klammer) continue;
    if ((c == ' ' || c == ',' || c == '.') && z > t && z[-1] == ' ') --z;
    if (c == ' ' && z == t) continue;
    *z++ = c;
  }
  while (z > t && z[-1] == ' ') --z;
  *z = 0;
}
void Nachschlag::kurz(char* t, size_t max) {
  const size_t l = strlen(t);
  if (l <= max) return;
  // Satzende: Punkt, Leerzeichen, Großbuchstabe. „z. B.“ und „19. Jahrhundert“ sollen nicht zählen
  size_t gut = 0;
  for (size_t i = 24; i + 2 < l && i < max; ++i)
    if ((t[i] == '.' || t[i] == '!' || t[i] == '?') && t[i + 1] == ' ' && !(t[i - 1] >= '0' && t[i - 1] <= '9') && t[i - 2] != ' ' && t[i - 2] != '.' && ((t[i + 2] >= 'A' && t[i + 2] <= 'Z') || byte(t + i + 2) == 0xC3)) gut = i + 1;
  if (gut) { t[gut] = 0; return; }
  size_t e = max - 4;
  while (e && (byte(t + e) & 0xC0) == 0x80) --e;
  t[e] = 0;
  if (char* p = strrchr(t, ' ')) *p = 0, e = static_cast<size_t>(p - t);
  while (e && (t[e - 1] == ',' || t[e - 1] == ' ')) t[--e] = 0;
  strcpy(t + e, " …");
}
static char* zeile(char*& t) {  // die nächste, ohne Umbruch, geglättet. nullptr: keine mehr
  if (!t || !*t) return nullptr;
  char* a = t;
  char* e = strchr(t, '\n');
  if (e) *e = 0, t = e + 1; else t = nullptr;
  Nachschlag::glatt(a);
  return a;
}
static bool alkohol(const char* zutat) {  // Der Schuss Rum bleibt im Original, die Quelle steht dabei
  char k[72];
  size_t n = 0;
  for (k[n++] = ' '; *zutat && n + 2 < sizeof k; ++zutat) k[n++] = *zutat >= 'A' && *zutat <= 'Z' ? static_cast<char>(*zutat + 32) : *zutat;
  k[n++] = ' ', k[n] = 0;
  static const char* const kAlkohol[] = {" rum ", "wein ", " bier ", "likör", "schnaps", "cognac", "weinbrand", " sekt ", "wodka", "whisky"};
  for (const char* w : kAlkohol) if (strstr(k, w)) return true;
  return false;
}
static bool rezept(const char* titel, char* t, char* z) {
  if (const char* s = strchr(titel, '/')) titel = s + 1;
  char s[600];
  kopiere(s, 200, titel);
  Nachschlag::glatt(s);
  if (!*s || !Zeitung::fuerKinder(s, false) || !Zeitung::fuerKinder(t, false)) return false;
  size_t n = strlen(s);
  s[n++] = ':', s[n] = 0;
  const size_t leer = n;
  bool drin = false;
  while (char* y = zeile(t)) {
    if (faengtAn(y, "==")) {
      if (drin && n > leer && !faengtAn(y, "===")) break;
      drin = drin ? faengtAn(y, "===") : strstr(y, "Zutaten") != nullptr;
      continue;
    }
    const size_t l = strlen(y);
    if (!drin || !l || l > 60 || y[l - 1] == ':' || alkohol(y)) continue;
    if (n + l + 3 > sizeof s) break;
    n += static_cast<size_t>(snprintf(s + n, sizeof s - n, "%s %s", n > leer ? "," : "", y));
  }
  if (n == leer) return false;
  Nachschlag::kurz(s, Nachschlag::kText);
  return strcpy(z, s), true;
}
bool Nachschlag::aus(uint8_t thema, const char* titel, char* t, uint32_t zufall, char* z) {
  *z = 0;
  if (thema == Rezept) return rezept(titel, t, z);
  if (thema == Nachricht || faengtAn(titel, "Wikipedia:")) {
    // Die Kästen der Hauptseite: ganze Sätze, je Zeile einer. Darunter folgt die Anleitung für die Autoren
    char* gut[24];
    uint32_t n = 0;
    while (char* y = zeile(t)) {
      if (faengtAn(y, "!Gestaltung")) break;
      const size_t l = strlen(y);
      if (l >= 40 && l <= 400 && strchr(".?!", y[l - 1]) && Zeitung::fuerKinder(y, thema == Nachricht) && n < 24) gut[n++] = y;
    }
    if (!n) return false;
    char* y = gut[zufall % n];
    kurz(y, kText);
    return strcpy(z, y), true;
  }
  char s[1500];
  size_t n = 0;
  while (char* y = zeile(t)) {
    if (!*y || faengtAn(y, "Vorlage:")) continue;  // manchmal steht ein Wartungshinweis davor
    const size_t l = strlen(y);
    if (n + l + 2 > sizeof s) { if (!n) kopiere(s, sizeof s, y), n = strlen(s); break; }
    n += static_cast<size_t>(snprintf(s + n, sizeof s - n, "%s%s", n ? " " : "", y));
  }
  s[n] = 0;
  kurz(s, kText);
  if (strlen(s) < 40 || strstr(s, " steht für:") || !Zeitung::fuerKinder(s, false)) return false;  // „Wal steht für:“ ist kein Wissen
  return strcpy(z, s), true;
}
bool Nachschlag::schlagzeile(const char* titel, const char* quelle, char* z) {
  char w[48] = "", t[Zeitung::kTitel + 4];
  if (!*titel) return false;
  if (*quelle) kopiere(w, 41, quelle), strcat(w, ": ");
  kopiere(t, Zeitung::kTitel, titel);
  kurz(t, kText - strlen(w) - 1);
  const size_t l = strlen(t);
  if (l && !strchr(".!?", t[l - 1]) && !(l > 2 && !strcmp(t + l - 3, "…"))) strcpy(t + l, ".");
  kopiere(z, kText + 1, w), kopiere(z + strlen(z), kText + 1 - strlen(z), t);
  return true;
}

// ---------------------------------------------------------------- Abruf
int Nachschlag::frage(Http& h, const char* url, char* p, size_t max) {
  // Wikipedia verlangt einen Namen und eine Adresse für Rückfragen. Von Daniel am 24.12.2026 so erlaubt
  size_t l;
  return h.hole(url, "User-Agent: TafflynOS/" TAFFLYN_VERSION " (https://github.com/dhartmann1979/tafflyns)\r\n", p, max, &l);
}
bool Nachschlag::hole(Http& h, uint8_t thema, int hobby, uint32_t zufall, char* p, size_t max, Fund& f, uint32_t jetzt) {
  static const char kSeite[] = WIKI FRAGE TEXT, kArtikel[] = WIKI FRAGE "&exintro=1" TEXT;
  char url[700], name[500];
  char* const t = p + max / 2;           // die Antwort vorn, der Klartext dahinter
  const size_t halb = max / 2;
  auto seite = [&](const char* davor, const char* was) { urlText(name, sizeof name, was); snprintf(url, sizeof url, "%s%s", davor, name); };
  if (hobby < 0 || hobby >= kHobbys) hobby = 0;
  *f.text = *f.titel = 0;
  int s = 200;
  if (thema == Rezept) {                 // erst eine Liste ab einem zufälligen Tag, an dem Rezepte dazukamen: So kommt jedes einmal dran
    urlText(name, sizeof name, "Kategorie:Kochbuch/ Alle Rezepte");
    snprintf(url, sizeof url, KOCHBUCH FRAGE "&list=categorymembers&cmprop=title&cmlimit=8&cmsort=timestamp&cmstart=20%02u-%02u-%02uT00:00:00Z&cmtitle=%s", static_cast<unsigned>(6 + zufall % 19), static_cast<unsigned>(1 + zufall / 19 % 12), static_cast<unsigned>(1 + zufall / 228 % 28), name);
    s = frage(h, url, p, halb);
    if (s == 200) {
      const Json l = Json(p)["query"]["categorymembers"];
      int n = 0;
      for (Json j = l[0]; j; j = j.weiter()) ++n;
      if (!n || !l[static_cast<int>(zufall / 7 % static_cast<uint32_t>(n))]["title"].text(f.titel, sizeof f.titel)) *f.titel = 0;
      else seite(KOCHBUCH FRAGE TEXT, f.titel);
    }
  }
  else if (thema == Nachricht) seite(kSeite, "Wikipedia:Hauptseite/Aktuelles");
  else if (thema == Musik) seite(kArtikel, kMusik[zufall % zahlVon(kMusik)]);
  else if (thema == Hobby) seite(kArtikel, kHobby[hobby][zufall % kJe]);
  else if (zufall & 1) {                 // die Hälfte aus „Schon gewusst?“, das wechselt täglich
    char tag[64];
    snprintf(tag, sizeof tag, "Wikipedia:Hauptseite/Schon gewusst/%s", kTage[zufall / 2 % 7]);
    seite(kSeite, tag);
  }
  else seite(kArtikel, kWissen[zufall / 2 % zahlVon(kWissen)]);
  if (s == 200 && (thema != Rezept || *f.titel)) s = frage(h, url, p, halb);
  kopiere(fehler_, sizeof fehler_, s == 200 ? "" : s == 429 || s == 403 ? "Wikipedia bittet um eine Pause. Die Basis versucht es in einer Stunde wieder." : !s ? "Wikipedia ist nicht erreichbar." : "Wikipedia antwortet gerade nicht richtig.");
  if (s == 429 || s == 403) ruheBis_ = jetzt + 3600;
  if (s != 200 || (thema == Rezept && !*f.titel)) return false;
  const Json seiten = Json(p)["query"]["pages"][0];
  if (!seiten["title"].text(f.titel, sizeof f.titel) || !seiten["extract"].text(t, halb)) return false;
  return aus(thema, f.titel, t, zufall, f.text);
}

// ---------------------------------------------------------------- Funde
void Nachschlag::merke(const Fund& f) {
  if (n < kFunde) ++n;
  for (int i = n - 1; i > 0; --i) fund[i] = fund[i - 1];
  fund[0] = f;
}
void Nachschlag::json(Schreiber& s) const {
  s.f("[");
  for (int i = 0; i < n; ++i) {
    const Fund& f = fund[i];
    s.f("%s{\"id\":%u,\"zeit\":%u,\"thema\":\"%s\",\"name\":", i ? "," : "", static_cast<unsigned>(f.id), static_cast<unsigned>(f.zeit), kThema[f.thema]), s.text(f.name);
    s.f(",\"text\":"), s.text(f.text);
    if (*f.titel) s.f(",\"titel\":"), s.text(f.titel);
    if (*f.quelle) s.f(",\"quelle\":"), s.text(f.quelle);
    if (*f.link) s.f(",\"link\":"), s.text(f.link);
    s.f("}");
  }
  s.f("]");
}
static uint32_t gross(const Json& j) {  // Kennungen und Uhrzeiten passen nicht in Json::zahl()
  char z[12];
  uint32_t v = 0;
  if (j && j.roh(z, sizeof z)) for (const char* p = z; *p >= '0' && *p <= '9'; ++p) v = v * 10 + static_cast<uint32_t>(*p - '0');
  return v;
}
void Nachschlag::lies(const char* t) {
  n = 0;
  if (*t != '[') return;
  for (Json j = Json(t)[0]; j && n < kFunde; j = j.weiter()) {
    Fund& f = fund[n] = Fund();
    f.id = gross(j["id"]), f.zeit = gross(j["zeit"]);
    f.thema = kThemen;
    for (uint8_t i = 0; i < kThemen; ++i) if (j["thema"].ist(kThema[i])) f.thema = i;
    if (f.thema == kThemen || !j["text"].text(f.text, sizeof f.text)) continue;
    j["name"].text(f.name, sizeof f.name), j["titel"].text(f.titel, sizeof f.titel), j["quelle"].text(f.quelle, sizeof f.quelle), j["link"].text(f.link, sizeof f.link);
    ++n;
  }
}
