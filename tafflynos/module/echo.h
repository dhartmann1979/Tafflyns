// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
// Alles, was Home Assistant als Lautsprecher kennt. Echos lässt Amazon im Heimnetz niemanden direkt steuern, HomePods sprechen nur verschlüsselt mit Apple-Geräten,
// darum geht beides nur auf diesem Weg. Für Echos muss dort „Alexa Media Player“ (HACS) oder „Alexa Devices“ eingerichtet sein, für HomePods „Apple TV“.
// Eigene Dateien nimmt ein Echo nicht an, die anderen schon. Sonos, Google und DLNA kommen nicht hierher, die spricht TafflynOS selbst an
#pragma once
#include "boxen.h"

class Echo {
 public:
  Echo(Http& h, char* p, size_t max) : http_(h), p_(p), max_(max) {}
  // Alle warten auf das Netz. b[i].id = „e-“ (Echo) oder „h-“ + Name in Home Assistant. -1: keine Antwort
  int liste(const char* haus, const char* schluessel, Box* b, BoxStand* s, int hoechstens);
  bool laut(const char* id, int v);
  bool stumm(const char* id, bool an);
  bool tu(const char* id, const char* dienst);         // media_play, media_pause, media_next_track, media_previous_track
  bool modus(const char* id, bool zufall, bool wieder);
  bool sender(const char* id, const char* name, const char* url);  // beim Echo als gesprochene Bitte
  bool spiele(const char* id, const char* url);        // ein Stück, nicht beim Echo
  bool springe(const char* id, int sekunde);
  bool sage(const char* id, const char* text);         // nur Echo, mit seiner eigenen Stimme
  bool ansage(const char* id, const char* url);        // die anderen. Wer es kann, macht danach selbst weiter

 private:
  int ruf(const char* id, const char* dienst, const char* mehr = "", uint32_t frist = 10000);  // Status, 0 = keine Antwort
  int tuDort(const char* dienst, const char* text, uint32_t frist);
  int vorlage(const char* text);                       // Home Assistant rechnet, die Antwort steht in p_
  bool geraet(const char* id, char* kennung, char* melder);  // Echo: Kennung des Geräts und sein Eintrag für Ansagen
  Http& http_;
  char* p_;
  size_t max_;
  char haus_[128] = "", schluessel_[256] = "";
};
