// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
// Das Programm des Kinos: Filme, Folgen und eigene Videos auf der NAS samt Plakaten und wie weit man sie gesehen hat, in SQLite.
// Kein Aufruf wartet auf das Netz. Auf dem Pi laufen alle über datenbank::Auf, weil SQLite einen großen Stapel braucht
#pragma once
#include "filmbau.h"
#include "wetter.h"

struct sqlite3;

class Filmliste {
 public:
  static constexpr uint32_t kBildMax = 3u << 20;
  enum { Kino, Serie, Eigen };
  struct Eintrag {  // was beim Einlesen zusammenkommt
    const char *pfad = "", *titel = "", *sammlung = "", *genre = "", *inhalt = "", *art = "";  // art: Endung
    int jahr = 0, sorte = Kino, nummer = 0;  // nummer: Staffel * 1000 + Folge
    uint64_t groesse = 0;
    uint32_t zeit = 0, bei = 0, bild = 0;
  };
  struct Film { char titel[120] = "", art[8] = "", pfad[600] = ""; uint32_t dauer = 0; };
  bool oeffne(const char* datei);  // false: kaputt oder kein Platz
  void schliesse();

  // Einlesen: beginne, dann je Film bekannt oder nimm, zum Schluss fertig
  bool beginne();
  bool packe(bool auf);            // viele Änderungen auf einmal: davor true, danach false
  bool bekannt(const char* pfad, uint64_t groesse, uint32_t zeit, uint32_t bei);  // bei: Marke von allem, was daneben liegt
  bool nimm(const Eintrag& e, const Filmbau& b);
  uint32_t bildDa(const char* quelle);   // 0 = fehlt noch
  uint32_t bild(const char* quelle, bool png, const void* d, uint32_t n);
  bool fertig();                   // was nicht mehr da ist, fliegt hinaus. Nur nach einem Lauf ohne Fehler

  // Aus dem Programm nehmen: Die Datei bleibt auf der NAS, ihr Pfad wird gemerkt, damit sie beim nächsten Einlesen nicht wiederkommt
  bool verbirg(const uint32_t* ids, int n);
  uint32_t verborgen();
  bool zeigeAlle();                // danach neu einlesen

  uint32_t filme();
  bool film(uint32_t id, Film* f);
  bool merke(uint32_t id, uint32_t stelle);  // in s, 0 = zu Ende oder von vorn
  uint32_t plakat(uint32_t id, void* z, uint32_t max, bool* png);  // z leer: nur die Größe
  void filmeJson(Schreiber& s, uint32_t ab);  // "filme":[[…]],"weiter":…
  bool filmJson(Schreiber& s, uint32_t id);   // {…}
  void plakateJson(Schreiber& s);             // ["…"], höchstens sechs, zuerst was man gerade schaut

 private:
  bool los(const char* sql);
  bool raeume();
  int64_t zahl(const char* sql, int64_t a = 0);
  sqlite3* p_ = nullptr;
  int64_t lauf_ = 0;
};
