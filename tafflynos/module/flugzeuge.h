// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
// Flugzeuge rund um den Ort der Basis. Mit eigenem Schlüssel von ADSBExchange (Community API bei RapidAPI, 10 $ im Monat für 10.000 Abrufe, nur privat),
// sonst von adsb.fi (nur privat, höchstens ein Abruf je Sekunde, Name mit Link ist Pflicht). Der Ort geht nur auf 0,01 Grad genau hinaus.
// Jeder weitere Abruf bei ADSBExchange kostet Geld. Darum zählt die Basis mit und nimmt nach kAmTag Abrufen bis Mitternacht (Weltzeit) adsb.fi
#pragma once
#include "wetter.h"

class Flugzeuge {
 public:
  static constexpr int kAmTag = 320;        // 31 Tage bleiben unter 10.000, egal wann der bezahlte Monat anfängt
  static constexpr int kVorrat = 10;        // so viele Abrufe werden auf einmal gemerkt: Nach einem Stromausfall zählt die Basis eher zu viel als zu wenig
  static constexpr int kSeemeilen = 27, kKm = 50, kHoechstens = 40;
  static constexpr uint32_t kAlt = 120;     // Sekunden, danach sind sie längst woanders

  void lies(const char* t);                 // aus der Ablage
  bool schreibe(char* z, size_t max) const;  // in die Ablage, leer = nichts zu merken
  const char* schluessel(const char* s);    // leer = wieder ohne. Antwort leer = hat geklappt
  bool mitSchluessel() const { return schluessel_[0]; }
  // Vor jedem Abruf: true = der Zähler hat sich geändert und muss erst gesichert werden
  bool vormerken(uint32_t jetzt);
  // Wartet auf das Netz, p ist Platz für die Antwort. Gibt die Sekunden bis zum nächsten Abruf zurück
  uint32_t hole(Http& h, char* p, size_t max, const Wetter::Ort& ort, uint32_t jetzt);
  void vergiss() { n_ = 0, stand_ = 0, fehler_[0] = 0; }
  void json(Schreiber& s, const Wetter::Ort& ort, uint32_t jetzt) const;

 private:
  struct Flug { char hex[8], ruf[10], typ[6]; int hoehe, tempo, kurs, breite, laenge; float km2; };  // Ort in Zehntausendstel Grad
  bool bezahlt(uint32_t jetzt) const { return schluessel_[0] && !abgelehnt_ && jetzt >= pause_ && (tag_ != jetzt / 86400 || heute_ < kAmTag); }
  bool nimm(const char* p, const Wetter::Ort& ort);
  Flug f_[kHoechstens];
  int n_ = 0;
  char schluessel_[81] = "", fehler_[120] = "";
  bool abgelehnt_ = false, exchange_ = false;  // exchange: Die Liste kommt von ADSBExchange
  uint32_t tag_ = 0, stand_ = 0, pause_ = 0;   // tag: Tage seit 1970, für den heute_ und gemerkt_ gelten
  int heute_ = 0, gemerkt_ = 0;
  unsigned nr_ = 0;                            // neuer Schlüssel während eines Abrufs: Die Antwort gilt dann nicht mehr
};
