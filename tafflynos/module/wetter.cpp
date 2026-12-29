// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
#include "wetter.h"

#include <stdarg.h>
#include <stdio.h>
#include <string.h>

void Schreiber::f(const char* form, ...) {
  va_list a;
  va_start(a, form);
  const int k = vsnprintf(n < max ? z + n : nullptr, n < max ? max - n : 0, form, a);
  va_end(a);
  if (k > 0) n += static_cast<size_t>(k);
}
size_t urlText(char* z, size_t max, const char* t) {
  size_t n = 0;
  for (; *t; ++t) {
    const uint8_t c = static_cast<uint8_t>(*t);
    if (n + 4 > max) return 0;
    if ((c >= '0' && c <= '9') || ((c | 32) >= 'a' && (c | 32) <= 'z') || c == '-' || c == '.' || c == '_') z[n++] = *t;
    else z[n++] = '%', z[n++] = "0123456789ABCDEF"[c >> 4], z[n++] = "0123456789ABCDEF"[c & 15];
  }
  z[n] = 0;
  return n;
}
int kennungen(const char* t, uint32_t* z, int max) {
  for (int n = 0; n < max;) {
    uint32_t v = 0;
    for (int i = 0; i < 8; ++i, ++t) {
      const int c = *t >= '0' && *t <= '9' ? *t - '0' : *t >= 'a' && *t <= 'f' ? *t - 'a' + 10 : -1;
      if (c < 0) return 0;
      v = v << 4 | static_cast<uint32_t>(c);
    }
    z[n++] = v;
    if (!*t) return n;
    if (*t++ != '.') return 0;
  }
  return 0;
}
void kopiere(char* z, size_t max, const char* t) {
  size_t n = strlen(t);
  if (n >= max) { n = max - 1; while (n && (t[n] & 0xC0) == 0x80) --n; }
  memcpy(z, t, n);
  z[n] = 0;
}

bool Wetter::gradzahl(const char* t, int hoechstens) {
  if (*t == '-') ++t;
  int v = 0, n = 0;
  for (; *t >= '0' && *t <= '9'; ++t, ++n) if ((v = v * 10 + *t - '0') > hoechstens) return false;
  if (!n) return false;
  if (*t == '.') { if (!*++t) return false; while (*t >= '0' && *t <= '9') ++t; }
  return !*t;
}
const char* Wetter::wort(int c) {
  switch (c) {
    case 0: return "Klar";
    case 1: return "Meist klar";
    case 2: return "Teils bewölkt";
    case 3: return "Bedeckt";
    case 45: case 48: return "Nebel";
    case 51: case 53: case 55: return "Nieselregen";
    case 56: case 57: case 66: case 67: return "Gefrierender Regen";
    case 61: return "Leichter Regen";
    case 63: return "Regen";
    case 65: return "Starker Regen";
    case 68: return "Schneeregen";
    case 71: return "Leichter Schneefall";
    case 73: return "Schneefall";
    case 75: return "Starker Schneefall";
    case 77: return "Schneegriesel";
    case 80: case 81: return "Regenschauer";
    case 82: return "Heftige Schauer";
    case 85: case 86: return "Schneeschauer";
    case 89: return "Hagel";
    case 95: case 97: return "Gewitter";
    case 96: case 99: return "Gewitter mit Hagel";
    default: return "";
  }
}
static int zehntel(const Json& j) {  // „-3.6“ -> -36, null -> kNichts
  char b[24];
  if (!j || j.art() == '"' || !j.roh(b, sizeof b)) return Wetter::kNichts;
  const char* p = b;
  const bool minus = *p == '-';
  p += minus;
  if (*p < '0' || *p > '9') return Wetter::kNichts;
  int v = 0;
  for (; *p >= '0' && *p <= '9' && v < 10000; ++p) v = v * 10 + *p - '0';
  v *= 10;
  if (*p == '.' && p[1] >= '0' && p[1] <= '9') v += p[1] - '0' + (p[2] >= '5' && p[2] <= '9');
  return minus ? -v : v;
}
static int rund(int z) { return z == Wetter::kNichts ? z : z < 0 ? -((5 - z) / 10) : (z + 5) / 10; }
static double gleit(const char* t) {  // nur für geprüfte Gradzahlen
  double v = 0, s = 1;
  const bool minus = *t == '-';
  for (t += minus; *t >= '0' && *t <= '9'; ++t) v = v * 10 + (*t - '0');
  if (*t == '.') for (++t; *t >= '0' && *t <= '9'; ++t) v += (*t - '0') * (s /= 10);
  return minus ? -v : v;
}
void Wetter::grob(char* z, size_t max, const char* t) {
  const double d = gleit(t);
  const int h = static_cast<int>((d < 0 ? -d : d) * 100 + .5);
  snprintf(z, max, "%s%d.%02d", d < 0 && h ? "-" : "", h / 100, h % 100);
}

// ---------------------------------------------------------------- Kalender und Sonne. Circle bringt keine Winkelfunktionen mit
static void datum(uint32_t tag, int* j, int* m, int* t) {  // Tage seit 1970
  const uint32_t z = tag + 719468, era = z / 146097, d = z - era * 146097, y = (d - d / 1460 + d / 36524 - d / 146096) / 365, q = d - (365 * y + y / 4 - y / 100), p = (5 * q + 2) / 153;
  *t = static_cast<int>(q - (153 * p + 2) / 5 + 1), *m = static_cast<int>(p < 10 ? p + 3 : p - 9), *j = static_cast<int>(y + era * 400) + (*m <= 2);
}
uint32_t Wetter::ortszeit(uint32_t t) {  // Sommerzeit vom letzten Sonntag im März bis zum letzten im Oktober, jeweils 1 Uhr Weltzeit
  int j, m, d;
  const uint32_t tag = t / 86400;
  datum(tag, &j, &m, &d);
  bool sommer = m > 3 && m < 10;
  if (m == 3 || m == 10) {
    const int sonntag = 31 - (static_cast<int>((tag + 4) % 7) + 31 - d) % 7;
    const bool nach = d > sonntag || (d == sonntag && t % 86400 >= 3600);
    sommer = m == 3 ? nach : !nach;
  }
  return t + (sommer ? 7200 : 3600);
}
static const double kPi = 3.14159265358979;
static double sinus(double x) {
  while (x > kPi) x -= 2 * kPi;
  while (x < -kPi) x += 2 * kPi;
  double g = x, s = x;
  for (int i = 1; i < 12; ++i) g *= -x * x / ((2 * i) * (2 * i + 1)), s += g;
  return s;
}
static double cosinus(double x) { return sinus(x + kPi / 2); }
void Wetter::sonne(uint32_t tag, double breite, double laenge, int* auf, int* unter) {
  const double g = (357.529 + .98560028 * (tag - 10957.5 + .5)) * kPi / 180, q = 280.459 + .98564736 * (tag - 10957.5 + .5);  // Tage seit dem 1.1.2000 mittags
  const double l = (q + 1.915 * sinus(g) + .02 * sinus(2 * g)) * kPi / 180, sd = .39779 * sinus(l);
  double cd = 1;                                    // Wurzel nach Heron
  for (int i = 0; i < 20; ++i) cd = (cd + (1 - sd * sd) / cd) / 2;
  const double b = breite * kPi / 180, k = (-.01454 - sinus(b) * sd) / (cosinus(b) * cd);
  if (k >= 1) { *auf = 1, *unter = 0; return; }
  if (k <= -1) { *auf = *unter = 0; return; }
  double u = 0, o = kPi;                            // Winkel zum Kosinus k durch Halbieren
  for (int i = 0; i < 30; ++i) (cosinus((u + o) / 2) > k ? u : o) = (u + o) / 2;
  const double zgl = -7.659 * sinus(g) + 9.863 * sinus(2 * g + 3.5932);  // Zeitgleichung in Minuten
  const double mittag = 720 - 4 * laenge - zgl, h = u * 720 / kPi;
  *auf = static_cast<int>(mittag - h + 1440.5) - 1440, *unter = static_cast<int>(mittag + h + 1440.5) - 1440;
}
static int gefuehlt(int grad, int feuchte, int wind) {  // Zehntel. Formel des australischen Wetterdienstes (Steadman)
  if (grad == Wetter::kNichts || feuchte == Wetter::kNichts || wind == Wetter::kNichts) return Wetter::kNichts;
  const double t = grad / 10., x = 17.27 * t / (237.7 + t) / 16;
  double e = 1 + x + x * x / 2 + x * x * x / 6 + x * x * x * x / 24;
  for (int i = 0; i < 4; ++i) e *= e;
  const double r = (t + .33 * feuchte / 1000. * 6.105 * e - .7 * wind / 36. - 4) * 10;
  return static_cast<int>(r < 0 ? r - .5 : r + .5);
}

void Wetter::grund(char* z, size_t max, int s) {
  snprintf(z, max, "Der Wetterdienst %s.", s == 0 ? "ist nicht erreichbar" : s == 429 ? "macht gerade Pause" : s >= 500 ? "hat gerade eine Störung" : "antwortet anders als erwartet");
}
bool Wetter::suche(Http& h, const char* name, char* p, size_t max, Ort* funde, int* n, int hoechstens, char* fehler, size_t fmax) {
  *n = 0, *fehler = 0;
  char url[400], q[260];
  if (!urlText(q, sizeof q, name)) return snprintf(fehler, fmax, "Der Name ist zu lang."), false;
  snprintf(url, sizeof url, "https://photon.komoot.io/api?q=%s&limit=10&lang=de&layer=city&layer=district&layer=locality", q);
  size_t l;
  const int s = h.hole(url, "", p, max, &l, 15000);
  if (s != 200) return snprintf(fehler, fmax, "Die Ortssuche ist gerade nicht erreichbar."), false;
  for (Json j = Json(p)["features"][0]; j && *n < hoechstens; j = j.weiter()) {
    Ort o;
    char a[80] = "", b[80] = "", c[80] = "", wo[250], x[24], y[24];
    const Json e = j["properties"], k = j["geometry"]["coordinates"];
    e["name"].text(o.name, sizeof o.name);
    e["city"].text(c, sizeof c), e["state"].text(a, sizeof a), e["country"].text(b, sizeof b);
    if (!strcmp(c, o.name)) c[0] = 0;
    if (!strcmp(a, o.name)) a[0] = 0;
    snprintf(wo, sizeof wo, "%s%s%s%s%s", c, c[0] && (a[0] || b[0]) ? ", " : "", a, a[0] && b[0] ? ", " : "", b);
    kopiere(o.land, sizeof o.land, wo);
    if (!o.name[0] || !k[1].roh(y, sizeof y) || !k[0].roh(x, sizeof x) || !gradzahl(y, 90) || !gradzahl(x, 180)) continue;
    grob(o.breite, sizeof o.breite, y), grob(o.laenge, sizeof o.laenge, x);
    bool doppelt = false;
    for (int i = 0; i < *n; ++i) doppelt |= !strcmp(funde[i].name, o.name) && !strcmp(funde[i].land, o.land);
    if (!doppelt) funde[(*n)++] = o;
  }
  return true;
}

// Bright Sky nennt das Wetter beim Namen. Hier wird daraus der Schlüssel der WMO, den die Seite und die App kennen. mm: Zehntel in einer Stunde
static int schluessel(const Json& r, int mm) {
  const Json i = r["icon"], c = r["condition"];
  auto ist = [&](const char* t) { return i.ist(t) || c.ist(t); };
  if (ist("thunderstorm")) return 95;
  if (ist("hail")) return 89;
  if (ist("sleet")) return 68;
  if (ist("snow")) return mm < 10 ? 71 : mm < 40 ? 73 : 75;
  if (ist("rain")) return mm < 25 ? 61 : mm < 100 ? 63 : 65;
  if (ist("fog")) return 45;
  if (i.ist("clear-day") || i.ist("clear-night")) return 0;
  if (i.ist("partly-cloudy-day") || i.ist("partly-cloudy-night")) return 2;
  if (i.ist("cloudy")) return 3;
  const int w = r["cloud_cover"].zahl(-1);
  return w < 0 ? Wetter::kNichts : w < 25 ? 0 : w < 70 ? 2 : 3;
}
bool Wetter::hole(Http& h, char* p, size_t max, uint32_t jetzt) {
  if (!ort.da() || !jetzt) return false;
  const Ort fuer = ort;
  char url[300], x[16], y[16], heute[11], ende[11], z[40];
  grob(y, sizeof y, ort.breite), grob(x, sizeof x, ort.laenge);
  const uint32_t wand = ortszeit(jetzt), tag = wand / 86400;
  auto text = [&](uint32_t t, char* ziel) { int j, m, d; datum(t, &j, &m, &d); snprintf(z, sizeof z, "%04d-%02d-%02d", j, m, d), memcpy(ziel, z, 11); };
  text(tag, heute), text(tag + kTage, ende);
  auto anders = [&] { return strcmp(fuer.breite, ort.breite) || strcmp(fuer.laenge, ort.laenge); };  // inzwischen gilt ein anderer Ort
  size_t l;
  int grad = kNichts, feuchte = kNichts, wind = kNichts, code = kNichts;
  snprintf(url, sizeof url, "https://api.brightsky.dev/current_weather?lat=%s&lon=%s", y, x);
  int s = h.hole(url, "", p, max, &l, 20000);
  if (anders()) return false;
  if (s == 200) {
    const Json w = Json(p)["weather"];
    const int mm = zehntel(w["precipitation_60"]);
    grad = zehntel(w["temperature"]), feuchte = zehntel(w["relative_humidity"]), wind = zehntel(w["wind_speed_10"]), code = schluessel(w, mm);
  } else if (s != 404) return scheitere(s);  // 404: keine Station in der Nähe, die Vorhersage kann es trotzdem geben
  snprintf(url, sizeof url, "https://api.brightsky.dev/weather?lat=%s&lon=%s&date=%s&last_date=%s&tz=Europe%%2FBerlin", y, x, heute, ende);
  s = h.hole(url, "", p, max, &l, 20000);
  if (anders()) return false;
  if (s != 200 && s != 404) return scheitere(s);

  // Jeder Eintrag nennt Temperatur und Wind zur vollen Stunde, Niederschlag und Lage aber für die Stunde davor
  struct Summe { int hoch = kNichts, tief = kNichts, regen = kNichts, stunden = 0, mm = 0, blitz = 0, hagel = 0, nass[3] = {}, nebel = 0, wolken = 0, nWolken = 0; } t[kTage];
  Stunde neu[kStunden];
  int n = 0;
  char vor[14] = "";  // „2026-12-26T17“
  int vorGrad = kNichts;
  snprintf(z, sizeof z, "%sT%02d", heute, static_cast<int>(wand % 86400 / 3600));
  char ab[14];
  memcpy(ab, z, 14);
  int auf, unter, versatz = static_cast<int>(wand - jetzt) / 60;
  sonne(tag, gleit(y), gleit(x), &auf, &unter);
  const bool nie = auf > unter, immer = !auf && !unter;
  auto hell = [&](int minute) { const int m = minute - versatz; return immer || (!nie && ((m >= auf && m < unter) || (m + 1440 >= auf && m + 1440 < unter) || (m - 1440 >= auf && m - 1440 < unter))); };
  if (s == 200) for (Json r = Json(p)["weather"][0]; r; r = r.weiter()) {
    char zeit[40];
    if (!r["timestamp"].text(zeit, sizeof zeit) || strlen(zeit) < 19) continue;
    zeit[13] = 0;
    const int g = zehntel(r["temperature"]), mm = zehntel(r["precipitation"]), k = schluessel(r, mm);
    int nass = zehntel(r["precipitation_probability"]);
    for (int i = 0; i < kTage; ++i) {
      text(tag + static_cast<uint32_t>(i), url);
      Summe& q = t[i];
      if (g != kNichts && !strncmp(zeit, url, 10)) q.hoch = q.hoch == kNichts || g > q.hoch ? g : q.hoch, q.tief = q.tief == kNichts || g < q.tief ? g : q.tief;
      if (strncmp(vor, url, 10)) continue;
      const int c6 = zehntel(r["precipitation_probability_6h"]), c = nass > c6 ? nass : c6;
      if (c > q.regen) q.regen = c;
      const int uhr = (vor[11] - '0') * 10 + vor[12] - '0';
      if (uhr < 6 || uhr > 21 || k == kNichts || (!i && strcmp(vor, ab) < 0)) continue;  // das Wetter bei Tag, heute ab jetzt
      ++q.stunden, q.mm += mm > 0 ? mm : 0, q.blitz += k == 95, q.hagel += k == 89, q.nebel += k == 45;
      q.nass[0] += k >= 61 && k <= 65, q.nass[1] += k == 68, q.nass[2] += k >= 71 && k <= 75;
      if (const int w = r["cloud_cover"].zahl(-1); w >= 0) q.wolken += w, ++q.nWolken;
    }
    if (vor[0] && strcmp(vor, ab) >= 0 && n < kStunden && (!strncmp(vor, heute, 10) || n < 8)) {
      if (!n && grad == kNichts) grad = vorGrad, feuchte = zehntel(r["relative_humidity"]), wind = zehntel(r["wind_speed"]), code = k;
      const int uhr = (vor[11] - '0') * 10 + vor[12] - '0';
      neu[n++] = {uhr, rund(vorGrad), rund(nass), k, hell(uhr * 60 + 30)};
    }
    memcpy(vor, zeit, 14), vorGrad = g;
  }
  if (grad == kNichts || t[0].hoch == kNichts) {
    ohne_ = true;
    snprintf(fehler_, sizeof fehler_, "Für diesen Ort hat der Deutsche Wetterdienst keine Daten. Nimm eine größere Stadt in der Nähe.");
    return false;
  }
  ohne_ = false;
  grad_ = rund(grad), feuchte_ = rund(feuchte), wind_ = rund(wind), code_ = code, gefuehlt_ = rund(gefuehlt(grad, feuchte, wind));
  hell_ = hell(static_cast<int>(wand % 86400 / 60));
  auf_[0] = unter_[0] = 0;
  if (!nie && !immer) {
    auto uhr = [&](int m, char* ziel) { m = (m + versatz + 2880) % 1440; snprintf(z, sizeof z, "%02d:%02d", m / 60, m % 60), memcpy(ziel, z, 6); };
    uhr(auf, auf_), uhr(unter, unter_);
  }
  memcpy(s_, neu, sizeof s_), stunden_ = n;
  for (tage_ = 0; tage_ < kTage && t[tage_].hoch != kNichts; ++tage_) {
    const Summe& q = t[tage_];
    const int nass = q.nass[0] + q.nass[1] + q.nass[2], w = q.nWolken ? q.wolken / q.nWolken : -1;
    Tag& d = t_[tage_];
    text(tag + static_cast<uint32_t>(tage_), d.datum);
    d.hoch = rund(q.hoch), d.tief = rund(q.tief), d.regen = rund(q.regen);
    d.code = q.blitz ? 95 : q.hagel ? 89 : nass < (q.stunden < 3 ? 1 : 2) || nass * 6 < q.stunden ? (q.nebel * 2 > q.stunden ? 45 : w < 0 ? (tage_ ? kNichts : code) : w < 25 ? 0 : w < 70 ? 2 : 3)
      : q.nass[2] > q.nass[0] ? (q.mm < 50 ? 71 : q.mm < 150 ? 73 : 75) : q.nass[1] > q.nass[0] || (q.nass[2] && q.nass[0]) ? 68 : q.mm < 50 ? 61 : q.mm < 200 ? 63 : 65;
  }
  stand_ = jetzt;
  fehler_[0] = 0;
  return true;
}

bool Wetter::himmel(tafflyn::Himmel& h, uint32_t jetzt) const {
  using tafflyn::Himmel;
  using Bild = tafflyn::WetterBild;
  h = Himmel();
  if (!ort.da() || !jetzt) return false;
  auto ganz = [](double d) { return static_cast<int>(d < 0 ? d - .5 : d + .5); };
  h.breite = static_cast<int8_t>(ganz(gleit(ort.breite))), h.laenge = static_cast<int16_t>(ganz(gleit(ort.laenge)));
  h.stand = jetzt - jetzt % 1800;
  if (!stand_ || grad_ == kNichts || stand_ > jetzt + 600 || (jetzt > stand_ && jetzt - stand_ >= Himmel::kFrist)) return true;
  auto grad = [](int g) { return static_cast<int8_t>(g < -90 || g > 60 ? Himmel::kOhneGrad : g); };
  auto prozent = [](int v) { return static_cast<uint8_t>(v < 0 || v > 100 ? Himmel::kOffen : v); };
  const int c = code_;
  h.stand = stand_;
  h.bild = c == kNichts ? Bild::Unbekannt : c <= 1 ? (hell_ ? Bild::Klar : Bild::KlareNacht) : c == 2 ? (hell_ ? Bild::Heiter : Bild::HeitereNacht) : c == 3 ? Bild::Wolkig
    : c == 45 || c == 48 ? Bild::Nebel : c == 68 ? Bild::Schneeregen : (c >= 71 && c <= 77) || c == 85 || c == 86 ? Bild::Schnee : c == 89 ? Bild::Hagel : c >= 95 ? Bild::Gewitter : Bild::Regen;
  h.grad = grad(grad_), h.feuchte = prozent(feuchte_), h.wind = static_cast<uint8_t>(wind_ < 0 || wind_ > 254 ? Himmel::kOffen : wind_);
  if (tage_ > 0) h.min = grad(t_[0].tief), h.max = grad(t_[0].hoch), h.regen = prozent(t_[0].regen);
  if (tage_ > 1) h.minMorgen = grad(t_[1].tief), h.maxMorgen = grad(t_[1].hoch), h.regenMorgen = prozent(t_[1].regen);
  const int anfang = static_cast<int>(ortszeit(stand_) % 3600 / 600);  // so viele Schritte der laufenden Stunde sind schon um
  for (int i = 0; i < stunden_ && i < 12; ++i) {
    if (s_[i].regen < 50 || !((s_[i].code >= 51 && s_[i].code <= 99))) continue;
    h.regenAb = static_cast<uint8_t>(i ? i * 6 - anfang : 0);
    break;
  }
  return true;
}

bool Wetter::morgen(char* z, size_t max, uint32_t jetzt) const {
  tafflyn::Himmel h;
  if (!himmel(h, jetzt) || h.minMorgen == tafflyn::Himmel::kOhneGrad || h.maxMorgen == tafflyn::Himmel::kOhneGrad || ortszeit(jetzt) / 86400 != ortszeit(stand_) / 86400) return false;
  const int r = h.regenMorgen;
  snprintf(z, max, "Morgen wird es %d bis %d Grad.%s", h.minMorgen, h.maxMorgen, r == tafflyn::Himmel::kOffen ? "" : r >= 60 ? (h.maxMorgen <= 1 ? " Vielleicht schneit es!" : " Nimm lieber einen Schirm mit!") : r < 20 ? " Es bleibt wohl trocken." : "");
  return true;
}

static void zahl(Schreiber& s, const char* name, int v) { if (v == Wetter::kNichts) s.f(",\"%s\":null", name); else s.f(",\"%s\":%d", name, v); }
void Wetter::json(Schreiber& s) const {
  s.f("{\"ort\":"), s.text(ort.name), s.f(",\"land\":"), s.text(ort.land), s.f(",\"stand\":%u,\"fehler\":", static_cast<unsigned>(stand_)), s.text(fehler_);
  if (stand_) {
    s.f(",\"jetzt\":{\"text\":"), s.text(wort(code_)), s.f(",\"tag\":%s,\"auf\":\"%s\",\"unter\":\"%s\"", hell_ ? "true" : "false", auf_, unter_);
    zahl(s, "grad", grad_), zahl(s, "gefuehlt", gefuehlt_), zahl(s, "feuchte", feuchte_), zahl(s, "wind", wind_), zahl(s, "code", code_);
    s.f("},\"stunden\":[");
    for (int i = 0; i < stunden_; ++i) s.f("%s{\"uhr\":%d,\"tag\":%s", i ? "," : "", s_[i].uhr, s_[i].tag ? "true" : "false"), zahl(s, "grad", s_[i].grad), zahl(s, "regen", s_[i].regen), zahl(s, "code", s_[i].code), s.f("}");
    s.f("],\"tage\":[");
    for (int i = 0; i < tage_; ++i) s.f("%s{\"datum\":", i ? "," : ""), s.text(t_[i].datum), s.f(",\"text\":"), s.text(wort(t_[i].code)), zahl(s, "hoch", t_[i].hoch), zahl(s, "tief", t_[i].tief), zahl(s, "regen", t_[i].regen), zahl(s, "code", t_[i].code), s.f("}");
    s.f("]");
  }
  s.f("}");
}
