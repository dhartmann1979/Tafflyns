// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
// Besuch: Tafflyns aus der Tafflyns-App (Handy, PC) sind auf TafflynOS zu sehen und treffen über die Funkbrücke die Tafflyns auf den Geräten.
// UDP im Heimnetz, ohne Anmeldung (docs/55-besuch.md). Ohne Standardbibliothek, wie draht.hpp
//   App -> Rundruf: Suche. Basis -> App: Hier (Name). Danach App -> Basis: Gast alle zwei Sekunden, Funk in beide Richtungen, zum Schluss Weg.
//   Jede Minute Ahnen: seine Familie für den Stammbaum, in Stücken. Ältere Basen überhören das
#pragma once

#include <stddef.h>
#include <stdint.h>

namespace tafflyn::besuch {

constexpr uint16_t kPort = 4291;
constexpr size_t kKopf = 4;           // 'T' 'G' Fassung Art
constexpr size_t kMax = 600;
enum class Art : uint8_t { Suche = 1, Hier, Gast, Funk, Weg, Ahnen };

// Was die Basis zeigt. Texte sind UTF-8, enden mit 0 und sind nach liesGast() sauber
struct Gast {
  uint32_t id = 0;
  uint8_t stufe = 0, form = 0, ton = 0, satt = 0, hell = 0, anhang = 255, beruf = 0, lehrling = 0;  // wie Bewohner in draht.hpp
  uint8_t akku = 255, merkmal = 0, art = 0;       // merkmal: 1 = schläft, 2 = lädt. art: des Gedankens (Moment::Art)
  uint32_t tutSeit = 0;                           // Sekunden
  uint16_t regungNr = 0, regungVor = 0;           // Zehntelsekunden
  uint8_t bildLen = 0, bild[64] = {};             // Aussehen für den Zeichner
  char name[25] = "", wo[33] = "", tut[61] = "", gedanke[161] = "", regung[24] = "";
};
size_t kopf(uint8_t* z, Art a);                                    // 4
bool lies(const uint8_t* p, size_t n, Art& a);
size_t baueGast(uint8_t* z, const Gast& g);                        // Ziel kMax, mit Kopf
bool liesGast(const uint8_t* p, size_t n, Gast& g);                // mit Kopf

// Nur was Tafflyns einander sagen, kommt über den Besuch hinaus oder herein. Nie Basen, Fernwartung, Updates, Module, Radio
bool darf(const uint8_t* paket, size_t n);
inline uint32_t absender(const uint8_t* p) { return p[8] | p[9] << 8 | p[10] << 16 | static_cast<uint32_t>(p[11]) << 24; }
// Unterschreibt ein Paket aus der Gruppe „von“ neu für die Gruppe „nach“ (Passwörter, leer = öffentliche Gruppe). false: gehört nicht dorthin
bool umschreiben(uint8_t* p, size_t n, const char* von, const char* nach);

// Ahnen: Kennung, Anfang dieses Stücks, Länge des Ganzen, dann ein Stück von ahnenJson()
struct AhnenTeil { uint32_t id = 0; size_t ab = 0, gesamt = 0, n = 0; const char* text = nullptr; };
constexpr size_t kAhnenMax = 6000, kAhnenTeil = 500;
bool liesAhnen(const uint8_t* p, size_t n, AhnenTeil& t);          // mit Kopf

}  // namespace tafflyn::besuch
