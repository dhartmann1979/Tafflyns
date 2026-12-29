// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
// Liest aus dem Kopf eines Films Länge, Bild- und Tonformat und das eingebettete Titelbild: MP4/MOV, MKV/WebM, AVI. Vertraut der Datei in nichts.
// Dazu, was Dateinamen und die nfo-Dateien von Kodi, Jellyfin und Emby über einen Film sagen
#pragma once
#include <stddef.h>
#include <stdint.h>

struct Filmrolle {  // eine offene Datei, auch über 4 GB
  virtual ~Filmrolle() = default;
  virtual size_t lies(uint64_t ab, void* z, size_t n) = 0;  // so viel, wie da ist
  uint64_t groesse = 0;
};
struct Filmbau {
  uint32_t dauer = 0;                    // in s, 0 = unbekannt
  int breite = 0, hoehe = 0, kanaele = 0, tonspuren = 0;
  char bild[32] = "", ton[32] = "";      // wie es im Browser heißt: „avc1.640028“, „mp4a.40.2“
  uint64_t bildAb = 0;                   // eingebettetes Titelbild
  uint32_t bildLen = 0;
  bool png = false;
  const char* mime = "";                 // Art der Datei ohne Formate
};
void filmbau(Filmrolle& q, const char* name, Filmbau* b);
const char* filmart(const char* name);   // „mp4“, „mkv“ …, leer: kein Film
const char* filmmime(const char* art);
const char* formatname(const char* art); // „avc1.640028“ -> „H.264“

struct Filmname {
  char titel[120] = "", serie[120] = "", roh[120] = "";  // roh: ganz, wie er dasteht
  int jahr = 0, staffel = -1, folge = 0; // staffel < 0: keine Serie
};
void filmname(const char* datei, Filmname* n);  // Dateiname ohne Ordner
bool staffelordner(const char* name);    // „Staffel 1“, „Season 02“, „S03“, „Specials“

struct Filmblatt {                       // aus einer nfo-Datei
  enum { Nichts, Film, Folge } art = Nichts;
  char titel[120] = "", serie[120] = "", genre[80] = "", inhalt[1200] = "";
  int jahr = 0, staffel = -1, folge = 0;
};
void filmblatt(const char* t, size_t n, Filmblatt* b);  // t endet mit 0
