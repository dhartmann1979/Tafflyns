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

struct Mp3Bau {  // wie eine MP3 aufgebaut ist
  uint32_t ab = 0, bytes = 0;  // erster Rahmen mit Ton, Länge des Tons
  uint32_t rahmen = 0;         // Anzahl
  int hz = 0, kanaele = 0, pro = 0;  // pro: Werte je Rahmen und Kanal
  bool tabelle = false;
  uint8_t stellen[100];        // wo im Ton jedes Hundertstel der Zeit liegt, in 1/256
  int dauer() const { return hz ? static_cast<int>(static_cast<uint64_t>(rahmen) * static_cast<uint32_t>(pro) / static_cast<uint32_t>(hz)) : 0; }
  uint32_t stelle(uint32_t nr) const;  // ungefähr das Byte, an dem Rahmen nr beginnt
};
bool mp3bau(Quelle& q, Mp3Bau* b);
