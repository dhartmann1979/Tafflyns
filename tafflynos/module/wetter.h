// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
// Wetter des Deutschen Wetterdienstes über Bright Sky: frei für jeden Zweck, ohne Schlüssel. „Quelle: Deutscher Wetterdienst“ muss dabeistehen.
// Orte über Photon mit Daten von OpenStreetMap, nur auf Knopfdruck. Ohne Ort wird nichts abgerufen
#pragma once
#include "../sprache/http.h"
#include "tafflyn/himmel.hpp"

struct Schreiber {  // baut Text, ohne überzulaufen. n > max: hat nicht gepasst
  char* z;
  size_t max, n = 0;
  void f(const char* form, ...) __attribute__((format(printf, 2, 3)));
  void text(const char* t) { n = jsonText(z, n, max, t); }
  bool passt() const { return n < max; }
};
size_t urlText(char* z, size_t max, const char* t);  // für die Adresszeile verschlüsselt, 0 = passt nicht
void kopiere(char* z, size_t max, const char* t);    // kürzt, ohne einen Umlaut zu zerteilen
int kennungen(const char* t, uint32_t* z, int max);  // „00c0ffee.0badcafe“: je acht Stellen, ein Punkt dazwischen. 0 = passt nicht

class Wetter {
 public:
  static constexpr int kNichts = -999, kTage = 4, kStunden = 24;
  struct Ort { char name[64] = "", land[64] = "", breite[16] = "", laenge[16] = ""; bool da() const { return breite[0]; } };
  static bool gradzahl(const char* t, int hoechstens);  // „-7.25“
  static void grob(char* z, size_t max, const char* t);  // auf 0,01 Grad, rund 1 km: Genauer geht nichts hinaus
  static const char* wort(int code);                    // Wetterschlüssel der WMO in Worten
  static uint32_t ortszeit(uint32_t t);                 // Sekunden der Wanduhr, mitteleuropäische Zeit
  static void sonne(uint32_t tag, double breite, double laenge, int* auf, int* unter);  // Minuten nach Weltzeit. auf > unter: geht nicht auf, beide 0: nicht unter
  Ort ort;
  void vergiss() { stand_ = 0; stunden_ = tage_ = 0; fehler_[0] = 0; ohne_ = false; }
  // Beide warten auf das Netz. p ist Platz für die Antwort
  bool hole(Http& h, char* p, size_t max, uint32_t jetzt);
  bool ohneDaten() const { return ohne_; }  // der Wetterdienst kennt diesen Ort nicht
  static bool suche(Http& h, const char* name, char* p, size_t max, Ort* funde, int* n, int hoechstens, char* fehler, size_t fmax);
  const char* fehler() const { return fehler_; }
  uint32_t stand() const { return stand_; }  // wann geholt, 0 = nie
  void json(Schreiber& s) const;
  // Für die Tafflyns, über die Funkbrücke. Ohne frisches Wetter nur der Ort. false = kein Ort oder keine Uhrzeit
  bool himmel(tafflyn::Himmel& h, uint32_t jetzt) const;
  bool morgen(char* z, size_t max, uint32_t jetzt) const;  // „Morgen wird es 2 bis 7 Grad. …“ zum Vorlesen

 private:
  static void grund(char* z, size_t max, int status);
  bool scheitere(int status) { grund(fehler_, sizeof fehler_, status); return false; }
  struct Stunde { int uhr, grad, regen, code; bool tag; } s_[kStunden];
  struct Tag { char datum[11]; int hoch, tief, regen, code; } t_[kTage];
  int stunden_ = 0, tage_ = 0, grad_ = kNichts, gefuehlt_ = kNichts, feuchte_ = kNichts, wind_ = kNichts, code_ = kNichts;
  bool hell_ = true, ohne_ = false;
  char auf_[6] = "", unter_[6] = "", fehler_[120] = "";
  uint32_t stand_ = 0;
};
