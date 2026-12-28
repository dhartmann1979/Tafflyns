// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
// Wochenmärkte, Stadtfeste, Karnevalsumzüge und Feeds rund um den Ort der Basis. Die Liste gilt für ganz Deutschland, entsteht jede Woche im öffentlichen
// Repo (.github/skripte/umgebung.py) und wird immer ganz geladen: Gesucht wird erst hier, niemand erfährt den Ort
#pragma once
#include "zeitung.h"

class Umgebung {  // km2: Entfernung im Quadrat
 public:
  static constexpr int kMaerkte = 4, kFeste = 8;
  static constexpr const char* kListe = "https://raw.githubusercontent.com/dhartmann1979/Tafflyns/umgebung/umgebung.txt";
  struct Markt { char name[48] = "", ort[48] = "", regeln[200] = ""; float km2 = 0; };                       // Regeln: siehe umgebung.py, liest feste.js
  struct Fest { char art = 0, name[64] = "", ort[64] = ""; uint32_t von = 0, bis = 0; float km2 = 0; };      // art: f Fest, u Umzug
  struct Feed { char name[64] = "", url[Zeitung::kUrl] = ""; float km2 = 0; } gemeinde, zeitung;             // url leer = keiner in der Nähe
  Markt markt[kMaerkte];
  Fest fest[kFeste];
  int maerkte = 0, feste = 0;

  // t wird dabei zerlegt. false: Das war nicht die Liste, das Alte bleibt
  bool lies(char* t, const Wetter::Ort& ort, uint32_t jetzt);
  void json(Schreiber& s) const;  // "maerkte":[[name,ort,regeln]],"feste":[{art,name,ort,von,bis}]
};
