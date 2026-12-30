// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
// Das eigene Bluetooth der Basis als Gegenstück zu badgeruf.cpp: sucht Badges, hält die Verbindung, reicht Bytes durch.
// Spricht dieselbe Sprache wie firmware/funkbruecke/main/badge.cpp (tafflyn/badge_draht.hpp). run() endet nie und braucht eine eigene Aufgabe
#pragma once
#include "bluetooth.h"
#include "tafflyn/badge_draht.hpp"

class Badgefunk : Bluetooth::Ohr {
 public:
  Badgefunk(const Bluetoothumwelt& u, void (*sag)(const uint8_t* d, unsigned n)) : u_(u), sag_(sag), bt_(u, *this) { s_ = this; }
  void empfangen(const uint8_t* d, unsigned n);             // vom Badgeruf
  void lauf();                                              // einmal nachsehen und den Wunsch erfüllen, immer wieder rufen
  const Bluetooth& chip() const { return bt_; }
  const char* befund() const { return befund_; }            // woran das letzte Verbinden scheiterte, je Anlauf
  bool ruht() const { return !neu_ && w_.was == tafflyn::badge::Was::Aus; }
  void neustart() { if (ruht()) bt_.aus(); }                // beim nächsten Wunsch frisch einschalten

 private:
  void fund(const uint8_t adresse[6], uint8_t typ, int8_t rssi, const uint8_t* d, unsigned n) override;
  void meldung(uint16_t griff, const uint8_t* d, unsigned n) override;
  bool gilt();                                              // der Wunsch, an dem wir arbeiten
  void lage();
  void stand(tafflyn::badge::Stand s, tafflyn::badge::Grund g = tafflyn::badge::Grund::Keiner);
  tafflyn::badge::Grund oeffne(const tafflyn::badge::Wunsch& w);
  void reiche();
  void stelle();
  void uebernimm();                                         // der jüngste Wunsch gilt

  Bluetoothumwelt u_;
  void (*sag_)(const uint8_t* d, unsigned n);
  Bluetooth bt_;
  static Badgefunk* s_;
  tafflyn::badge::Wunsch w_;
  tafflyn::badge::Lage l_;
  uint32_t wunschMs_ = 0, lageMs_ = 0;
  bool neu_ = false;
  tafflyn::badge::Empfaenger<tafflyn::badge::kStueck> rein_;
  tafflyn::badge::Sender<tafflyn::badge::kMeldung> raus_;
  struct { uint8_t adresse[6]; tafflyn::badge::Badge art; uint32_t ms; } f_[12] = {};
  unsigned nf_ = 0;
  uint16_t hin_ = 0, zurueck_ = 0;
  uint8_t puffer_[4096];                                    // vom Badge, wartet auf Platz im Fenster: Länge, Bytes
  unsigned nPuffer_ = 0;
  bool ueber_ = false;
  char befund_[240] = "";
};
