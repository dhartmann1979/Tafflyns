// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
// Liest Titel, Interpret, Album und wo das Titelbild liegt: MP3 (ID3v2), FLAC, M4A. Vertraut der Datei in nichts
#pragma once
#include <stddef.h>
#include <stdint.h>

struct Quelle {  // eine offene Datei
  virtual ~Quelle() = default;
  virtual size_t lies(uint32_t ab, void* z, size_t n) = 0;  // so viel, wie da ist
  uint32_t groesse = 0;
};
struct Etikett {
  char titel[80] = "", kuenstler[64] = "", album[64] = "";
  int nr = 0, dauer = 0;              // dauer in s, 0 = unbekannt
  uint32_t bildAb = 0, bildLen = 0;   // liegt in der Datei selbst
  bool png = false;
};
void etikett(Quelle& q, Etikett* e);
