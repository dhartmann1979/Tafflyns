// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
// Das Verzeichnis der Musik auf der NAS: Lieder, Alben und Cover in SQLite. Geht es kaputt, liest TafflynOS die NAS einfach neu ein.
// Kein Aufruf wartet auf das Netz. Auf dem Pi laufen alle über datenbank::Auf, weil SQLite einen großen Stapel braucht
#pragma once
#include "etikett.h"
#include "wetter.h"

struct sqlite3;

class Sammlung {
 public:
  static constexpr uint32_t kBildMax = 3u << 20;
  struct Lied { uint32_t id = 0, album = 0, groesse = 0; int nr = 0, dauer = 0; bool bild = false; char titel[80] = "", kuenstler[64] = "", name[64] = "", pfad[600] = ""; };
  bool oeffne(const char* datei);  // false: kaputt oder kein Platz
  void schliesse();
  bool da() const { return p_; }

  // Einlesen: beginne, dann je Datei bekannt oder nimm, je Ordner ordnerBild, zum Schluss fertig
  bool beginne();
  bool packe(bool auf);            // viele Änderungen auf einmal: davor true, danach false
  bool bekannt(const char* pfad, uint32_t groesse, uint32_t zeit);  // unverändert seit dem letzten Mal
  uint32_t nimm(const char* pfad, uint32_t groesse, uint32_t zeit, const Etikett& e);  // gibt das Album zurück, 0 = ging nicht
  bool brauchtBild(uint32_t album);
  bool bild(uint32_t album, const char* quelle, bool png, const void* d, uint32_t n);
  bool ordnerBild(const char* ordner, const char* quelle);  // true: dieses Bild fehlt noch oder ist neu, dann bilder()
  bool ordnerBilder(const char* ordner, const char* quelle, bool png, const void* d, uint32_t n);
  bool rechne();                   // Alben zusammenzählen, auch zwischendurch
  bool fertig();                   // was nicht mehr da ist, fliegt hinaus. Nur nach einem Lauf ohne Fehler

  // Aus der Sammlung nehmen: Die Datei bleibt auf der NAS, ihr Pfad wird gemerkt, damit sie beim nächsten Einlesen nicht wiederkommt
  bool verbirg(const uint32_t* ids, int n, bool alben);  // ganze Alben oder einzelne Lieder
  uint32_t verborgen();
  bool zeigeAlle();                // danach neu einlesen

  // Nachschlagen
  uint32_t lieder(), alben();
  bool lied(uint32_t id, Lied* l);
  int album(uint32_t id, uint32_t* ids, int max);   // Lieder eines Albums in Reihenfolge
  int zufaellig(uint32_t* ids, int max);
  uint32_t cover(uint32_t album, void* z, uint32_t max, bool* png);  // z leer: nur die Größe
  void albenJson(Schreiber& s, uint32_t ab);        // {"alben":[[…]],"weiter":…} ohne die äußeren Klammern
  void albumJson(Schreiber& s, uint32_t id);        // [[…],…]
  void sucheJson(Schreiber& s, const char* wonach);

 private:
  bool los(const char* sql);
  bool raeume();
  int64_t zahl(const char* sql, int64_t a = 0);
  sqlite3* p_ = nullptr;
  int64_t lauf_ = 0;
};
