// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
// Schlägt für die Tafflyns nach: Wissen, Musik und Hobbys bei Wikipedia, Rezepte im Kochbuch von Wikibooks (docs/33-nachschlagen.md).
// Beides steht unter CC BY-SA 4.0: Titel und Link müssen dabeistehen, dazu der Hinweis auf die Kürzung. Ab Werk ist das Modul aus, dann wird nichts abgerufen
#pragma once
#include "wetter.h"

class Nachschlag {
 public:
  enum Thema : uint8_t { Nachricht, Wissen, Rezept, Musik, Hobby, Wetterbericht, kThemen };  // Nummern wie im Funk (tafflyn/hobby.hpp)
  static constexpr int kFunde = 12, kHobbys = 5;
  static constexpr size_t kText = 176;  // Byte, mehr passt nicht in einen Auftrag per Funk
  struct Fund {
    uint32_t id = 0, zeit = 0;          // für wen und wann
    uint8_t thema = Wissen;
    char name[25] = "", text[kText + 1] = "", titel[160] = "", quelle[60] = "", link[256] = "";  // quelle: Zeitung oder Wetterdienst, sonst leer
  } fund[kFunde];                       // neuester zuerst
  int n = 0;

  // Wartet auf das Netz. p ist Platz für die Antwort. Setzt text und titel, false: nichts Brauchbares
  bool hole(Http& h, uint8_t thema, int hobby, uint32_t zufall, char* p, size_t max, Fund& f, uint32_t jetzt);
  bool ruht(uint32_t jetzt) const { return jetzt < ruheBis_; }  // der Dienst bat um eine Pause
  const char* fehler() const { return fehler_; }
  void vergissFehler() { fehler_[0] = 0; }
  void merke(const Fund& f);
  void json(Schreiber& s) const;        // [{…}], so liegt es auch in der Datenbank
  void lies(const char* t);

  static bool aus(uint8_t thema, const char* titel, char* text, uint32_t zufall, char* z);  // Klartext eines Artikels -> höchstens kText Byte. Verändert text
  static bool schlagzeile(const char* titel, const char* quelle, char* z);
  static void kurz(char* t, size_t max);  // ganze Sätze, sonst bis zum letzten Wort mit „…“
  static void glatt(char* t);             // ohne weiche Trennstellen, Klammern und doppelte Leerzeichen

 private:
  int frage(Http& h, const char* url, char* p, size_t max);
  uint32_t ruheBis_ = 0;
  char fehler_[100] = "";
};
