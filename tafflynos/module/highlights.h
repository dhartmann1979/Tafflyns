// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
// YouTube-Highlights fürs Kino: die beliebtesten der letzten Videos eines Kanals oder einer Playlist, aus dem Feed, den YouTube dafür anbietet (ohne Konto, ohne Schlüssel).
// Gespielt wird im offiziellen Spieler im Browser. Der Feed fällt zeitweise aus, darum bleibt die letzte Liste stehen
#pragma once
#include "wetter.h"

struct Highlights {
  static constexpr int kMax = 16, kVideos = 8;
  static constexpr size_t kPuffer = 3u << 20;  // so groß kann die Seite eines Kanals werden
  struct Video { char id[12] = "", titel[110] = ""; uint32_t zeit = 0, aufrufe = 0; };
  struct Kanal {
    char id[80] = "", name[64] = "";  // id: „c“ und ein Kanal, „l“ und eine Playlist, „v“ und ein Video
    uint32_t geholt = 0;              // Unixzeit der letzten guten Antwort
    Video v[kVideos];
    int n = 0;
  };
  Kanal k[kMax];
  int n = 0;

  // Beide warten auf das Netz. fehler: leer, wenn es geklappt hat
  const char* neu(Http& h, char* p, size_t max, const char* link, const char* name);
  bool erneuere(Http& h, char* p, size_t max, Kanal* z);  // true: neue Liste
  bool weg(int nr);
  void lade(char* text);
  bool merke(Schreiber& s) const;
  void json(Schreiber& s, uint32_t jetzt) const;          // [{n,liste,fehler,l:[[id,titel,zeit,aufrufe]]}]
};
