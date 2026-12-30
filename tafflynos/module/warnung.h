// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
// Amtliche Wetterwarnungen des Deutschen Wetterdienstes über Bright Sky, für die Laufschrift der LED-Matrix-Uhr (docs/63).
// „Quelle: Deutscher Wetterdienst“ muss dabeistehen, wo sie zu lesen sind
#pragma once
#include "tafflyn/uhrwarnung.hpp"
#include "wetter.h"

class Warnungen {
 public:
  static constexpr uint32_t kFrist = 3 * 3600;  // eine alte Entwarnung wäre gefährlicher als keine Auskunft
  // Wartet auf das Netz. p ist Platz für die Antwort
  bool hole(Http& h, char* p, size_t max, const Wetter::Ort& ort, uint32_t jetzt);
  // Was jetzt gilt, das Schwerste zuerst. -1 = unbekannt
  int gib(tafflyn::UhrWarnung* z, int max, const Wetter::Ort& ort, uint32_t jetzt) const;

 private:
  static constexpr int kMax = 8;
  tafflyn::UhrWarnung w_[kMax];
  int n_ = 0;
  uint32_t stand_ = 0;
  char breite_[16] = "", laenge_[16] = "";  // für diesen Ort
};
