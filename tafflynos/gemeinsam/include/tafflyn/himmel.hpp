// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
// Wetter und Standort für die Tafflyns (docs/58-himmel.md): hinten im Ruf der Basis, und als HIMMEL von Tafflyn zu Tafflyn.
// Sonne und Mond gehen nicht über Funk: Aus Uhrzeit und Ort rechnet sie jeder selbst und kommt auf dasselbe (kalender.hpp).
// Ohne Standardbibliothek, weil derselbe Quelltext in TafflynOS läuft.
#pragma once

#include <stddef.h>
#include <stdint.h>

namespace tafflyn {

enum class WetterBild : uint8_t { Unbekannt, Klar, KlareNacht, Heiter, HeitereNacht, Wolkig, Nebel, Wind, Regen, Schneeregen, Schnee, Hagel, Gewitter, Count };

struct Himmel {
  static constexpr size_t kBytes = 22;
  static constexpr uint8_t kOffen = 0xFF;          // unbekannt, auch bei regenAb: kein Regen in Sicht
  static constexpr int8_t kOhneGrad = -128;
  static constexpr uint32_t kFrist = 3 * 3600;     // so lange gilt das Wetter

  uint32_t stand = 0;                              // Unix-Zeit des Abrufs, 0 = nichts da
  // Ganze Grad, rund 100 km: Für Sonne und Mond genügt das (höchstens vier Minuten daneben), und niemand liest daraus den Wohnort
  int8_t breite = kOhneGrad;
  int16_t laenge = 0;
  WetterBild bild = WetterBild::Unbekannt;
  int8_t grad = kOhneGrad;
  uint8_t feuchte = kOffen, wind = kOffen;         // Prozent, km/h
  int8_t min = kOhneGrad, max = kOhneGrad;         // heute
  uint8_t regen = kOffen;                          // höchste Regenwahrscheinlichkeit heute, Prozent
  int8_t minMorgen = kOhneGrad, maxMorgen = kOhneGrad;
  uint8_t regenMorgen = kOffen;
  uint8_t regenAb = kOffen;                        // Zehn-Minuten-Schritte ab stand
  uint8_t menge = kOffen;                          // Niederschlag gerade, Zehntel mm je Stunde, höchstens 254
  uint8_t wolken = kOffen;                         // Bewölkung, Prozent
  uint8_t kp = kOffen;                             // Erdmagnetfeld in Zehnteln (0..90): ab etwa 70 sieht man in Deutschland Polarlicht

  bool ort() const { return breite != kOhneGrad; }
  bool wetter() const { return stand && grad != kOhneGrad; }
  bool gilt(uint32_t jetzt) const { return stand && stand <= jetzt + 600 && (jetzt < stand || jetzt - stand < kFrist); }

  void packe(uint8_t z[kBytes]) const {
    for (int i = 0; i < 4; ++i) z[i] = static_cast<uint8_t>(stand >> (8 * i));
    z[4] = static_cast<uint8_t>(breite), z[5] = static_cast<uint8_t>(laenge), z[6] = static_cast<uint8_t>(static_cast<uint16_t>(laenge) >> 8);
    z[7] = static_cast<uint8_t>(bild), z[8] = static_cast<uint8_t>(grad), z[9] = feuchte, z[10] = wind;
    z[11] = static_cast<uint8_t>(min), z[12] = static_cast<uint8_t>(max), z[13] = regen;
    z[14] = static_cast<uint8_t>(minMorgen), z[15] = static_cast<uint8_t>(maxMorgen), z[16] = regenMorgen, z[17] = regenAb, z[18] = kp;
    // Eins mehr als der Wert: Ältere Absender lassen hier 0, das heißt unbekannt
    z[19] = menge == kOffen ? 0 : static_cast<uint8_t>(menge + 1), z[20] = wolken == kOffen ? 0 : static_cast<uint8_t>(wolken + 1);
    z[21] = 0;                                     // frei
  }
  // false = unbrauchbar, dann bleibt alles, wie es war. Der Funk ist offen: Jeder Wert wird geprüft
  bool lies(const uint8_t* p, size_t n) {
    if (n < kBytes) return false;
    Himmel h;
    h.stand = p[0] | p[1] << 8 | p[2] << 16 | static_cast<uint32_t>(p[3]) << 24;
    h.breite = static_cast<int8_t>(p[4]), h.laenge = static_cast<int16_t>(p[5] | p[6] << 8);
    h.bild = p[7] < static_cast<uint8_t>(WetterBild::Count) ? static_cast<WetterBild>(p[7]) : WetterBild::Unbekannt;
    h.grad = gradVon(p[8]), h.feuchte = prozent(p[9]), h.wind = p[10];
    h.min = gradVon(p[11]), h.max = gradVon(p[12]), h.regen = prozent(p[13]);
    h.minMorgen = gradVon(p[14]), h.maxMorgen = gradVon(p[15]), h.regenMorgen = prozent(p[16]), h.regenAb = p[17];
    h.kp = p[18] <= 90 ? p[18] : kOffen;
    h.menge = p[19] ? static_cast<uint8_t>(p[19] - 1) : kOffen, h.wolken = p[20] ? prozent(static_cast<uint8_t>(p[20] - 1)) : kOffen;
    if (!h.stand || (h.ort() && (h.breite < -90 || h.breite > 90 || h.laenge < -180 || h.laenge > 180)) || (!h.ort() && !h.wetter())) return false;
    *this = h;
    return true;
  }

 private:
  static int8_t gradVon(uint8_t b) { const int8_t g = static_cast<int8_t>(b); return g < -90 || g > 60 ? kOhneGrad : g; }
  static uint8_t prozent(uint8_t b) { return b <= 100 ? b : kOffen; }
};

}  // namespace tafflyn
