// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
// Lautsprecher und Verstärker mit DLNA (UPnP MediaRenderer) direkt im Heimnetz, ohne Konto: Denon und Marantz HEOS, Yamaha MusicCast, WiiM,
// Samsung, Teufel, Bose SoundTouch und viele andere. Sie spielen immer nur ein Stück, die Reihenfolge führt TafflynOS
#pragma once
#include "boxen.h"

class Dlna {
 public:
  static constexpr int kGeraete = 12;
  struct Geraet { Box b; char ort[128] = "", spieler[160] = "", regler[160] = "", funk[256] = ""; int voll = 100; };  // ort: Beschreibung im Heimnetz. voll: seine größte Lautstärke. funk: Adresse des Radiosenders, den wir dort gestartet haben
  Dlna(Http& h, char* p, size_t max) : http_(h), p_(p), max_(max) {}
  Geraet g[kGeraete];
  int n = 0;
  int finde(const char* id) const;

  static const char* ruf();                                               // Frage für 239.255.255.250:1900, die Antwort kommt direkt
  static bool antwort(const char* text, char* ort, size_t max);           // Adresse der Beschreibung. Sonos zählt nicht, den kennt boxen.h besser
  // Alle warten auf das Netz
  bool kennen(const char* ort);                                           // Beschreibung lesen und das Gerät aufnehmen oder auffrischen
  bool schaue(int i, Box& b, BoxStand& s, bool* fremd);                   // fremd: Dort läuft etwas, das nicht von uns kommt
  bool laut(int i, int v);
  bool stumm(int i, bool an);
  bool tu(int i, const char* was);                                        // Play, Pause, Stop
  bool springe(int i, int sekunde);
  bool lade(int i, const BoxTitel& t);
  bool sender(int i, const char* name, const char* url, const char* logo);
  bool ansage(int i, const char* url, unsigned dauerMs, int laut);        // danach läuft weiter, was lief

 private:
  int seife(const char* wohin, const char* dienst, const char* aktion, const char* innen);
  int spieler(int i, const char* aktion, const char* innen = "") { return seife(g[i].spieler, "AVTransport", aktion, innen); }
  int regler(int i, const char* aktion, const char* innen) { return seife(g[i].regler, "RenderingControl", aktion, innen); }
  bool feld(const char* name, char* z, size_t max) const;
  bool los(int i, const char* url, const char* beschreibung);
  Http& http_;
  char* p_;
  size_t max_;
};
