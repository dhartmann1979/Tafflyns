// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
#include "umgebung.h"

#include <stdlib.h>
#include <string.h>

// Nach Entfernung einsortieren, die Fernsten fallen heraus. nullptr = zu weit
template <class T> static T* platz(T* l, int& n, int max, float km2) {
  int i = n;
  while (i && l[i - 1].km2 > km2) --i;
  if (i == max) return nullptr;
  if (n < max) ++n;
  for (int k = n - 1; k > i; --k) l[k] = l[k - 1];
  l[i] = T();
  l[i].km2 = km2;
  return &l[i];
}

bool Umgebung::lies(char* t, const Wetter::Ort& ort, uint32_t jetzt) {
  if (strncmp(t, "Umgebung 1 ", 11) || !ort.da()) return false;
  const double b0 = strtod(ort.breite, nullptr), l0 = strtod(ort.laenge, nullptr), w = b0 * b0 * 3.0461742e-4, quer = 1 - w / 2 + w * w / 24 - w * w * w / 720;  // Kosinus der Breite. Der aus der libm lässt sich im Kernel nicht binden
  maerkte = feste = 0;
  gemeinde = zeitung = Feed();
  for (char *z = t, *e; *z; z = e) {
    e = z + strcspn(z, "\n");
    if (*e) *e++ = 0;
    char* f[7] = {z};
    int n = 1;
    for (char* p = z; *p && n < 7; ++p) if (*p == '\t') *p = 0, f[n++] = p + 1;
    if (n < 5 || !f[0][0] || f[0][1]) continue;
    const double y = (strtod(f[1], nullptr) - b0) * 111.2, x = (strtod(f[2], nullptr) - l0) * 111.2 * quer;
    const float km2 = static_cast<float>(x * x + y * y);
    const char art = f[0][0];
    if (art == 'm' && n == 6 && km2 <= 15 * 15 && strlen(f[5]) < sizeof markt[0].regeln) {
      if (Markt* m = platz(markt, maerkte, kMaerkte, km2)) kopiere(m->name, sizeof m->name, f[3]), kopiere(m->ort, sizeof m->ort, f[4]), strcpy(m->regeln, f[5]);
    } else if ((art == 'f' || art == 'u') && n == 7 && km2 <= 25 * 25) {
      const uint32_t von = strtoul(f[5], nullptr, 10), bis = strtoul(f[6], nullptr, 10);
      if (bis <= jetzt || von >= bis || von > jetzt + 21 * 86400 || !Zeitung::fuerKinder(f[3])) continue;  // die nächste Liste kommt in einer Woche
      if (Fest* v = platz(fest, feste, kFeste, km2)) v->art = art, v->von = von, v->bis = bis, kopiere(v->name, sizeof v->name, f[3]), kopiere(v->ort, sizeof v->ort, f[4]);
    } else if (art == 'g' || art == 'z') {
      Feed& d = art == 'g' ? gemeinde : zeitung;
      char u[Zeitung::kUrl];
      if (km2 > (art == 'g' ? 12 * 12 : 40 * 40) || (d.url[0] && d.km2 <= km2) || !Zeitung::adresse(f[4], u, sizeof u)) continue;
      kopiere(d.name, sizeof d.name, f[3]), strcpy(d.url, u), d.km2 = km2;
    }
  }
  return true;
}
void Umgebung::json(Schreiber& s) const {
  s.f("\"maerkte\":[");
  for (int i = 0; i < maerkte; ++i) s.f(i ? ",[" : "["), s.text(markt[i].name), s.f(","), s.text(markt[i].ort), s.f(","), s.text(markt[i].regeln), s.f("]");
  s.f("],\"feste\":[");
  for (int i = 0; i < feste; ++i) {
    s.f("%s{\"art\":\"%s\",\"name\":", i ? "," : "", fest[i].art == 'u' ? "umzug" : "fest"), s.text(fest[i].name), s.f(",\"ort\":"), s.text(fest[i].ort);
    s.f(",\"von\":%u,\"bis\":%u}", static_cast<unsigned>(fest[i].von), static_cast<unsigned>(fest[i].bis));
  }
  s.f("]");
}
