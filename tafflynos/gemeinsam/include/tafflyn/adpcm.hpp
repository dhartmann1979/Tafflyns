// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
// Ton auf ein Viertel packen. Ohne Standardbibliothek, läuft auch in TafflynOS
#pragma once

#include <stddef.h>
#include <stdint.h>

namespace tafflyn {

// IMA-ADPCM. Zustand vor dem ersten Wert steht im Paket
struct Adpcm {
  int16_t wert = 0;
  uint8_t stufe = 0;
  void packe(const int16_t* pcm, size_t n, uint8_t* aus);     // n gerade
  void entpacke(const uint8_t* ein, size_t n, int16_t* pcm);  // n = Anzahl Werte, gerade
};

}  // namespace tafflyn
