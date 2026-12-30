// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
// Eine Wetterwarnung für die Matrix-Uhr (docs/63-matrix-uhr.md). Für sich, weil in TafflynOS auch der Teil ohne Standardbibliothek sie braucht
#pragma once

#include <stddef.h>
#include <stdint.h>

namespace tafflyn {

struct UhrWarnung {
  static constexpr size_t kText = 120;
  uint8_t stufe = 0;                        // 1 gering, 2 markant, 3 Unwetter, 4 extrem
  uint32_t ab = 0, bis = 0;                 // Unix-Zeit, 0 = nicht angegeben
  char text[kText + 1] = "";                // UTF-8
  void setze(const char* titel);            // ohne „Amtliche“, gekürzt an einer Wortgrenze
  bool operator==(const UhrWarnung& a) const;
};

}  // namespace tafflyn
