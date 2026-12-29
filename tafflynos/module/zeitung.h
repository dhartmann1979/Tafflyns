// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
// Zeitungen aus der Region: RSS oder Atom von Seiten, die jemand einträgt oder die die Basis in der Nähe findet (umgebung.h). Behalten werden nur Überschrift, Uhrzeit und Link (§ 87g UrhG),
// dazu der Name der Zeitung. Vorspann, Text und Bilder liest die Basis nicht. Ab Werk ist das Modul aus, dann wird nichts abgerufen
#pragma once
#include "wetter.h"

class Zeitung {
 public:
  static constexpr int kQuellen = 3, kJe = 8, kZeigen = 9;
  static constexpr size_t kUrl = 256, kTitel = 180, kName = 60;
  struct Meldung { char titel[kTitel] = "", link[kUrl] = ""; uint32_t zeit = 0; };
  struct Quelle {
    char url[kUrl] = "", name[kName] = "", fehler[120] = "";
    bool gefunden = false;  // hat die Basis selbst eingetragen
    uint32_t stand = 0;  // zuletzt gelesen, 0 = nie
    int n = 0, ausgelassen = 0;
    Meldung m[kJe];
  } quelle[kQuellen];
  int n = 0;

  static bool adresse(const char* eingabe, char* ziel, size_t max);  // was jemand eintippt -> https://…, false = keine Adresse im Internet
  static bool fuerKinder(const char* text, bool meldung = true);     // Wortliste, für Meldungen strenger. Sie versteht den Sinn nicht
  static uint32_t zeit(const char* t);                               // RSS oder Atom -> Unix, 0 = unlesbar
  static void klartext(char* t);                                     // ohne HTML, Zeichenverweise aufgelöst, eine Zeile, gültiges UTF-8. Wird nie länger
  int neu(const char* url);                                          // Platz in quelle, -1 = voll, -2 = schon da
  void weg(int i);
  // Wartet auf das Netz. p ist Platz für die ganze Seite. false: später noch einmal
  bool hole(Http& h, int i, char* p, size_t max, uint32_t jetzt);
  bool lies(Quelle& q, char* p, uint32_t jetzt, char* feed);         // true: Es war ein Feed. feed: sonst seine Adresse aus der Webseite, roh
  void json(Schreiber& s, uint32_t jetzt) const;                     // {quellen:[…], meldungen:[{t,q,u,l}]}
};
