// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
// Zuhören: Aus dem, was Tafflyns einander über Funk sagen, werden Sätze zum Mitlesen (docs/59-zuhoeren.md).
// Läuft gleich auf TafflynOS, in der App und auf den Geräten, darum ohne Standardbibliothek.
// Erfunden wird nichts: Jeder Satz steht für ein echtes Paket oder für die Antwort, die das andere Tafflyn darauf immer gibt.
// Was in Briefen steht, bleibt unter den beiden, hier heißt es nur, dass einer kam.
#pragma once

#include <cstddef>
#include <cstdint>

namespace tafflyn {
namespace gespraech {

struct Zeile {
  uint32_t nr = 0;            // fortlaufend ab 1
  uint32_t von = 0, an = 0;   // Kennungen, an 0 = an alle
  uint32_t um = 0;            // Uhr des Zuhörers in Sekunden
  char vonName[13] = {}, anName[13] = {};  // leer = noch nicht vorgestellt
  char text[160] = {};
};

class Lauscher {
 public:
#ifdef ESP_PLATFORM
  static constexpr int kZeilen = 6, kNamen = 16, kSchon = 32;  // am Tafflyn stehen nur die letzten beiden Sätze auf dem Bild
#else
  static constexpr int kZeilen = 40, kNamen = 32, kSchon = 48;
#endif
  void gruppe(const char* passwort);  // nur die eigene Gruppe, "" = die offene
  // Jedes gehörte oder selbst gesendete Paket. Rückgabe: so viele Zeilen kamen dazu
  int hoere(const uint8_t* p, size_t n, uint32_t sekunden);
  int zahl() const { return zahl_; }
  const Zeile& zeile(int i) const { return z_[(anfang_ + i) % kZeilen]; }  // 0 = die älteste
  uint32_t letzte() const { return nr_; }

 private:
  struct Name { uint32_t id = 0, um = 0; char text[13] = {}; };
  struct Schon { uint32_t von = 0; uint16_t nr = 0; uint8_t art = 0; };
  void nenne(uint32_t id, const char* name, uint32_t um);
  const char* name(uint32_t id) const;
  bool schon(uint32_t von, uint16_t nr, uint8_t art);
  void sage(uint32_t von, uint32_t an, uint32_t um, const char* vor, const char* was = "", const char* nach = "");
  Zeile z_[kZeilen];
  Name n_[kNamen];
  Schon s_[kSchon];
  int anfang_ = 0, zahl_ = 0, sPlatz_ = 0;
  uint32_t nr_ = 0;
  char pw_[65] = {};
};

}  // namespace gespraech
}  // namespace tafflyn
