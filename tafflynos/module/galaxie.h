// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
// Der Stern dieser Basis auf der Galaxiekarte (www.tafkardarso.de/galaxie). Ab Werk aus. Hinaus gehen nur die selbst gewählte Gegend, die Zahl der
// Tafflyns als Stufe und ein Schlüssel, den es nur dafür gibt. Das Gegenstück ist website/dienst/galaxie.py
#pragma once
#include "wetter.h"

class Galaxie {
 public:
  static constexpr const char* kZiel = "https://www.tafkardarso.de/galaxie/v1";
  static constexpr int kEinwilligung = 1;  // Fassung des Textes in einstellungen.html. Ändert sich, was gespeichert wird, muss neu gefragt werden
  static constexpr uint32_t kVergessen = 31 * 86400;  // so lange nach der letzten Meldung hat der Server den Stern sicher gelöscht

  bool an() const { return lage_ == Leuchtet; }
  void lies(const char* t);                 // aus der Ablage
  bool schreibe(char* z, size_t max) const;  // in die Ablage
  const char* anzuenden(const char* gegend, uint32_t jetzt);  // auch: Gegend ändern. Leer = hat geklappt
  void loeschen(uint32_t jetzt);
  bool faellig(uint32_t jetzt) const { return lage_ != Aus && jetzt >= naechste_; }
  // Meldet oder löscht. Wartet auf das Netz, p ist Platz für die Antwort. tafflyns: so viele wohnen hier. Danach sichern
  void melde(Http& h, char* p, size_t max, uint32_t jetzt, int tafflyns);
  void json(Schreiber& s) const;
  static int stufe(int tafflyns) { return tafflyns <= 0 ? 0 : tafflyns <= 2 ? 1 : tafflyns <= 5 ? 2 : 3; }

 private:
  void vergiss();
  enum Lage { Aus, Leuchtet, Loescht } lage_ = Aus;
  char gegend_[3] = "", samen_[65] = "";     // samen: daraus entsteht der Schlüssel, für jeden Stern ein neuer
  uint32_t naechste_ = 0, letzte_ = 0;       // Uhrzeiten: nächste Meldung, letzte angekommene
  unsigned nr_ = 0;                          // zählt Knopfdrücke: Kommt einer, während eine Meldung läuft, gilt er
  char stern_[320] = "", fehler_[120] = "";  // stern: was der Server darüber gespeichert hat, als JSON
};
