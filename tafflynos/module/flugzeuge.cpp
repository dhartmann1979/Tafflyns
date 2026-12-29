// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
#include "flugzeuge.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static bool zeichen(char c) { return (c >= '0' && c <= '9') || ((c | 32) >= 'a' && (c | 32) <= 'z'); }
static bool taugt(const char* s) {
  const size_t l = strlen(s);
  if (l < 20 || l > 80) return false;
  for (; *s; ++s) if (!zeichen(*s) && *s != '-' && *s != '_') return false;  // geht in den Kopf der Anfrage
  return true;
}

// Eine Zeile: Schlüssel, Tag, Abrufe
void Flugzeuge::lies(const char* t) {
  char s[sizeof schluessel_];
  const char *a = strchr(t, '\t'), *b = a ? strchr(a + 1, '\t') : nullptr;
  if (!b || static_cast<size_t>(a - t) >= sizeof s) return;
  memcpy(s, t, static_cast<size_t>(a - t)), s[a - t] = 0;
  if (!taugt(s)) return;
  strcpy(schluessel_, s);
  tag_ = static_cast<uint32_t>(strtoul(a + 1, nullptr, 10));
  const unsigned long n = strtoul(b + 1, nullptr, 10);
  heute_ = gemerkt_ = n > static_cast<unsigned long>(kAmTag) ? kAmTag : static_cast<int>(n);
}
bool Flugzeuge::schreibe(char* z, size_t max) const {
  const int n = schluessel_[0] ? snprintf(z, max, "%s\t%u\t%d\n", schluessel_, static_cast<unsigned>(tag_), gemerkt_) : (max ? *z = 0, 0 : -1);
  return n >= 0 && static_cast<size_t>(n) < max;
}
const char* Flugzeuge::schluessel(const char* s) {
  if (*s && !taugt(s)) return "Das ist kein Schlüssel von RapidAPI. Er besteht aus rund 50 Buchstaben und Ziffern.";
  strcpy(schluessel_, s);
  abgelehnt_ = false, pause_ = 0, fehler_[0] = 0, ++nr_;
  return "";                                 // Der Zähler bleibt: Es kann derselbe Schlüssel sein
}
bool Flugzeuge::vormerken(uint32_t jetzt) {
  if (!bezahlt(jetzt)) return false;
  if (tag_ != jetzt / 86400) tag_ = jetzt / 86400, heute_ = gemerkt_ = 0;
  if (heute_ < gemerkt_) return false;
  gemerkt_ = heute_ + kVorrat;
  return true;
}

// Rufzeichen und Kennungen bestehen aus Buchstaben und Ziffern, mehr geht nicht an den Browser
static void kennung(const Json& j, char* z, size_t max) {
  char t[40];
  size_t n = 0;
  if (j.text(t, sizeof t)) for (const char* p = t; *p && n + 1 < max; ++p) if (zeichen(*p) || *p == '-') z[n++] = *p;
  z[n] = 0;
}
static bool wert(const Json& j, double* z, double grenze) {  // alt_baro ist am Boden der Text „ground“
  char t[32];
  if (!((j.art() >= '0' && j.art() <= '9') || j.art() == '-') || !j.roh(t, sizeof t)) return false;
  *z = strtod(t, nullptr);
  return *z >= -grenze && *z <= grenze;
}
static int rund(double d) { return static_cast<int>(d < 0 ? d - .5 : d + .5); }

// Beide Dienste antworten im Format von ADSBexchange v2, in Fuß und Knoten
bool Flugzeuge::nimm(const char* p, const Wetter::Ort& ort) {
  const Json a = Json(p)["ac"];
  if (a.art() != '[' && a.art() != 'n') return false;  // null: keins da
  const double b0 = strtod(ort.breite, nullptr), l0 = strtod(ort.laenge, nullptr), w = b0 * b0 * 3.0461742e-4, quer = 1 - w / 2 + w * w / 24 - w * w * w / 720;  // Kosinus der Breite, wie in umgebung.cpp
  n_ = 0;
  for (Json j = a[0]; j; j = j.weiter()) {
    Flug f;
    double y, x, tempo, kurs, hoehe, alt = 0;
    kennung(j["hex"], f.hex, sizeof f.hex);
    if (!f.hex[0] || !wert(j["lat"], &y, 90) || !wert(j["lon"], &x, 180) || !wert(j["gs"], &tempo, 5000) || !wert(j["track"], &kurs, 360)) continue;
    if (!wert(j["alt_geom"], &hoehe, 200000) && !wert(j["alt_baro"], &hoehe, 200000)) continue;
    if (j["alt_baro"].ist("ground") || (wert(j["seen_pos"], &alt, 1e6) && alt > 60) || hoehe * .3048 < 90) continue;  // steht, rollt oder ist verstummt
    kennung(j["flight"], f.ruf, sizeof f.ruf);
    if (!f.ruf[0]) kennung(j["r"], f.ruf, sizeof f.ruf);
    kennung(j["t"], f.typ, sizeof f.typ);
    f.hoehe = rund(hoehe * .3048), f.tempo = rund(tempo * 1.852), f.kurs = rund(kurs), f.breite = rund(y * 1e4), f.laenge = rund(x * 1e4);
    const double dy = (y - b0) * 111.2, dx = (x - l0) * 111.2 * quer;
    f.km2 = static_cast<float>(dy * dy + dx * dx);
    int i = n_;                              // nächstes zuerst, die fernsten fallen heraus
    while (i && f_[i - 1].km2 > f.km2) --i;
    if (i == kHoechstens) continue;
    if (n_ < kHoechstens) ++n_;
    for (int k = n_ - 1; k > i; --k) f_[k] = f_[k - 1];
    f_[i] = f;
  }
  return true;
}
uint32_t Flugzeuge::hole(Http& h, char* p, size_t max, const Wetter::Ort& ort, uint32_t jetzt) {
  char url[160], kopf[200] = "", y[16], x[16];
  size_t l;
  const bool ex = bezahlt(jetzt);
  const unsigned nr = nr_;
  const Wetter::Ort fuer = ort;
  Wetter::grob(y, sizeof y, ort.breite), Wetter::grob(x, sizeof x, ort.laenge);
  if (ex) {
    ++heute_;
    snprintf(url, sizeof url, "https://adsbexchange-com1.p.rapidapi.com/v2/lat/%s/lon/%s/dist/%d/", y, x, kSeemeilen);
    snprintf(kopf, sizeof kopf, "X-RapidAPI-Key: %s\r\nX-RapidAPI-Host: adsbexchange-com1.p.rapidapi.com\r\n", schluessel_);
  } else snprintf(url, sizeof url, "https://opendata.adsb.fi/api/v3/lat/%s/lon/%s/dist/%d", y, x, kSeemeilen);
  const int s = h.hole(url, kopf, p, max, &l, 15000);
  memset(kopf, 0, sizeof kopf);
  if (nr != nr_ || strcmp(fuer.breite, ort.breite) || strcmp(fuer.laenge, ort.laenge)) return 1;  // inzwischen gilt etwas anderes
  const bool vorher = exchange_;
  exchange_ = ex;
  if (s == 200 && nimm(p, ort)) { stand_ = jetzt; if (ex || !strncmp(fehler_, "Der ", 4)) fehler_[0] = 0; return ex ? 30 : 20; }
  exchange_ = vorher;                        // Die alte Liste gilt noch, bis sie zu alt ist
  if (ex) {                                  // danach springt adsb.fi ein
    abgelehnt_ = s == 401 || s == 403;
    pause_ = jetzt + (s == 429 ? 3600 : 300);
    snprintf(fehler_, sizeof fehler_, "ADSBExchange %s", abgelehnt_ ? "lehnt den Schlüssel ab. Stimmt er, und ist die Community API bei RapidAPI gebucht?" : s == 429 ? "meldet: Das Kontingent ist aufgebraucht." : "antwortet gerade nicht.");
    return 2;
  }
  if (!fehler_[0]) snprintf(fehler_, sizeof fehler_, "Der Flugzeugdienst %s.", s == 429 || s == 403 ? "bittet um eine Pause" : "ist gerade nicht erreichbar");
  return s == 429 || s == 403 ? 900 : 60;
}

void Flugzeuge::json(Schreiber& s, const Wetter::Ort& ort, uint32_t jetzt) const {
  const bool da = ort.da(), frisch = da && stand_ && jetzt >= stand_ && jetzt - stand_ <= kAlt;
  char y[16] = "null", x[16] = "null";
  if (da) Wetter::grob(y, sizeof y, ort.breite), Wetter::grob(x, sizeof x, ort.laenge);
  s.f("{\"ort\":[%s,%s],\"name\":", y, x), s.text(ort.name);
  s.f(",\"umkreis\":%d,\"quelle\":\"%s\",\"schluessel\":%s,\"heute\":%d,\"amtag\":%d,\"vor\":%d,\"fehler\":", kKm, (stand_ ? exchange_ : bezahlt(jetzt)) ? "ADSBExchange" : "adsb.fi", schluessel_[0] ? "true" : "false",
      tag_ == jetzt / 86400 ? heute_ : 0, kAmTag, frisch ? static_cast<int>(jetzt - stand_) : -1), s.text(fehler_);
  s.f(",\"liste\":[");
  for (int i = 0; frisch && i < n_; ++i) {
    const Flug& f = f_[i];
    s.f("%s{\"hex\":\"%s\",\"ruf\":\"%s\",\"typ\":\"%s\",\"hoehe\":%d,\"tempo\":%d,\"kurs\":%d,\"breite\":%s%d.%04d,\"laenge\":%s%d.%04d}", i ? "," : "", f.hex, f.ruf, f.typ, f.hoehe, f.tempo, f.kurs, f.breite < 0 ? "-" : "", abs(f.breite) / 10000, abs(f.breite) % 10000, f.laenge < 0 ? "-" : "", abs(f.laenge) / 10000, abs(f.laenge) % 10000);
  }
  s.f("]}");
}
