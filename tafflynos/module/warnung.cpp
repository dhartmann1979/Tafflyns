// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
#include "warnung.h"

#include <stdio.h>
#include <string.h>

// „2026-12-30T17:00:00+00:00“, 0 = steht nicht da
static uint32_t isoZeit(const Json& j) {
  char t[40];
  if (!j.text(t, sizeof t) || strlen(t) < 19) return 0;
  auto z = [&](int ab, int n) { int v = 0; for (int i = 0; i < n; ++i) v = t[ab + i] >= '0' && t[ab + i] <= '9' ? v * 10 + t[ab + i] - '0' : -100000; return v; };
  const int jahr = z(0, 4), m = z(5, 2), d = z(8, 2), s = z(11, 2), mi = z(14, 2), se = z(17, 2);
  if (jahr < 2020 || jahr > 2100 || m < 1 || m > 12 || d < 1 || d > 31 || s < 0 || s > 24 || mi < 0 || se < 0) return 0;
  const int y = jahr - (m <= 2), p = m > 2 ? m - 3 : m + 9;  // Tage seit 1970, das Jahr beginnt im März
  const int tag = y * 365 + y / 4 - y / 100 + y / 400 + (153 * p + 2) / 5 + d - 1 - 719468;
  int versatz = 0;
  const char* v = t + 19;
  while (*v && *v != '+' && *v != '-') ++v;
  if (strlen(v) >= 6) {
    const int o = static_cast<int>(v - t);
    versatz = (z(o + 1, 2) * 60 + z(o + 4, 2)) * (*v == '-' ? -60 : 60);
  }
  return static_cast<uint32_t>(static_cast<int64_t>(tag) * 86400 + s * 3600 + mi * 60 + se - versatz);
}

bool Warnungen::hole(Http& h, char* p, size_t max, const Wetter::Ort& ort, uint32_t jetzt) {
  if (!ort.da() || !jetzt) return false;
  char url[120], x[16], y[16];
  Wetter::grob(y, sizeof y, ort.breite), Wetter::grob(x, sizeof x, ort.laenge);
  snprintf(url, sizeof url, "https://api.brightsky.dev/alerts?lat=%s&lon=%s", y, x);
  size_t l;
  const int s = h.hole(url, "", p, max, &l, 20000);
  if (s != 200 || Json(p)["alerts"].art() != '[') return false;
  tafflyn::UhrWarnung neu[kMax];
  int n = 0;
  for (Json a = Json(p)["alerts"][0]; a && n < kMax; a = a.weiter()) {
    char t[400] = "";
    a["headline_de"].text(t, sizeof t);              // gekürzt ist auch recht
    if (!t[0] || (a["status"] && !a["status"].ist("actual"))) continue;
    const Json w = a["severity"];
    tafflyn::UhrWarnung u;
    u.stufe = w.ist("minor") ? 1 : w.ist("severe") ? 3 : w.ist("extreme") ? 4 : 2;
    u.ab = isoZeit(a["onset"]), u.bis = isoZeit(a["expires"]);
    u.setze(t);
    int i = 0;
    while (i < n && strcmp(neu[i].text, u.text)) ++i;
    if (i < n) {                                     // dieselbe für einen zweiten Zeitraum: eine Zeile, die alles umfasst
      if (u.stufe > neu[i].stufe) neu[i].stufe = u.stufe;
      neu[i].ab = neu[i].ab && u.ab ? (u.ab < neu[i].ab ? u.ab : neu[i].ab) : 0;
      neu[i].bis = neu[i].bis && u.bis ? (u.bis > neu[i].bis ? u.bis : neu[i].bis) : 0;
      continue;
    }
    for (i = n++; i && neu[i - 1].stufe < u.stufe; --i) neu[i] = neu[i - 1];
    neu[i] = u;
  }
  for (int i = 0; i < n; ++i) w_[i] = neu[i];
  n_ = n, stand_ = jetzt;
  memcpy(breite_, ort.breite, sizeof breite_), memcpy(laenge_, ort.laenge, sizeof laenge_);
  return true;
}

int Warnungen::gib(tafflyn::UhrWarnung* z, int max, const Wetter::Ort& ort, uint32_t jetzt) const {
  if (!stand_ || !jetzt || (jetzt > stand_ && jetzt - stand_ >= kFrist) || strcmp(breite_, ort.breite) || strcmp(laenge_, ort.laenge)) return -1;
  int n = 0;
  for (int i = 0; i < n_ && n < max; ++i) if (!w_[i].bis || w_[i].bis > jetzt) z[n++] = w_[i];
  return n;
}
