// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
// Echo-Lautsprecher über Home Assistant. Amazon lässt sie im Heimnetz niemanden direkt steuern, darum geht es nur auf diesem Weg:
// Dort muss „Alexa Media Player“ (HACS) oder „Alexa Devices“ eingerichtet sein. Eigene Dateien nehmen diese Geräte nicht an
#pragma once
#include "boxen.h"

class Echo {
 public:
  Echo(Http& h, char* p, size_t max) : http_(h), p_(p), max_(max) {}
  // Alle warten auf das Netz. b[i].id = „e-“ + Name in Home Assistant. -1: keine Antwort
  int liste(const char* haus, const char* schluessel, Box* b, BoxStand* s, int hoechstens);
  bool laut(const char* id, int v);
  bool stumm(const char* id, bool an);
  bool tu(const char* id, const char* dienst);         // media_play, media_pause, media_next_track, media_previous_track
  bool modus(const char* id, bool zufall, bool wieder);
  bool sender(const char* id, const char* name);       // als gesprochene Bitte

 private:
  bool ruf(const char* id, const char* dienst, const char* mehr = "");
  Http& http_;
  char* p_;
  size_t max_;
  char haus_[128] = "", schluessel_[256] = "";
};
