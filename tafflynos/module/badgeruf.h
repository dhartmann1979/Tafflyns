// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
// Spricht über die Funkbrücke mit runden Badges (tafflyn/badge_draht.hpp): suchen, Firmware aufspielen, das Tafflyn darauf lesen und pflegen.
// Alles hier wartet, darum nur aus der Aufgabe in badgedienst.cpp rufen. Kennt weder Netz noch SD-Karte, prüfen mit pruefen_badge.sh
#pragma once
#include "badgeupdate.h"
#include "tafflyn/badge_draht.hpp"

struct Badgeumwelt {
  uint32_t (*ms)();
  void (*schlaf)(unsigned ms);
  void (*sende)(const uint8_t* d, unsigned n);              // Inhalt::Badge an die Brücke
  bool (*brueckeDa)();
  void (*zufall)(uint8_t* z, unsigned n);
};

class Badgeruf : Badgedraht {
 public:
  using Art = tafflyn::badge::Badge;
  struct Fund { uint8_t adresse[6], typ; int8_t rssi; Art art; uint32_t ms; };
  static constexpr unsigned kFunde = 12, kStandMax = 200;

  // Was unsere Firmware auf dem Badge sagt, siehe kapsel_leitung.cpp
  struct Stand {
    bool einstellbar, lesbar;                               // „e“ ab Fassung 2.1, „s“ und „p“ ab 2.6
    uint8_t anzeige, hell, ton, akku, laedt;
    char fassung[4];
    uint8_t s[kStandMax];                                   // Paket „s“ ab Byte 2, wie es kam
    unsigned sn;
  };

  explicit Badgeruf(const Badgeumwelt& u) : u_(u) {}
  void empfangen(const uint8_t* d, unsigned n);             // von der Brücke, darf jederzeit kommen

  // Jeder Text ist ein Fehler für den Menschen, leer = hat geklappt
  const char* suche(unsigned sekunden);
  unsigned funde(const Fund*& f) const { return f = f_, nf_; }
  const char* spiele(const Fund& f, const uint8_t* datei, unsigned n);
  uint8_t schritt() const { return schritt_; }              // 0 = verbindet, 1 = Lader, 2 = Firmware
  uint8_t prozent() const { return prozent_; }

  const char* verbinde(const Fund& f);                      // mit unserer Firmware
  bool verbunden() const { return l_.stand == tafflyn::badge::Stand::Verbunden && l_.lauf == w_.lauf; }
  const char* stelle(uint32_t unix, int viertel);           // Uhr, Zeitzone in Viertelstunden
  const char* lies(Stand& s);
  const char* stelleEin(uint8_t anzeige, uint8_t hell, uint8_t ton);
  const char* tu(uint8_t art, uint8_t wert, bool* ging);    // KAPSEL_E_MAHLZEIT … KAPSEL_E_MEDIZIN, 8 = Licht aus, 9 = Licht an
  const char* strom(bool neustart, bool* ging);              // „a“ ab Fassung 2.7: neu starten oder ausschalten. Danach ist die Verbindung weg
  void ruhe();                                              // trennen und Bluetooth aus

 private:
  bool sende(const uint8_t* d, unsigned n) override;
  int lies(uint8_t* z, unsigned max, unsigned ms) override;
  void bisGetrennt(unsigned ms) override;
  uint32_t ms() override { return u_.ms(); }
  void prozent(unsigned p) override { prozent_ = uint8_t(p); }

  void takt();                                              // Wunsch wiederholen, Verlorenes noch einmal senden
  void wunsch(tafflyn::badge::Was was, const Fund* f, tafflyn::badge::Dienst d);
  void wunschSenden();
  const char* oeffne(const Fund& f, tafflyn::badge::Dienst d);
  int frage(const uint8_t* p, unsigned n, uint8_t* z, unsigned max, int male);  // Antwort mit demselben ersten Byte, 0 = keine, -1 = abgerissen
  Badgeupdate::Ergebnis durchgang(const Fund& f, const uint8_t* datei, unsigned n, bool zweiter, bool& verbunden);

  Badgeumwelt u_;
  tafflyn::badge::Wunsch w_;
  tafflyn::badge::Lage l_;
  tafflyn::badge::Sender<tafflyn::badge::kStueck> raus_;
  tafflyn::badge::Empfaenger<tafflyn::badge::kMeldung> rein_;
  uint32_t wunschMs_ = 0, lageMs_ = 0;
  unsigned halb_ = 0;                                       // so viel vom vordersten Stück ist schon gelesen
  Fund f_[kFunde] = {};
  unsigned nf_ = 0;
  uint8_t schritt_ = 0, prozent_ = 0, auftrag_ = 0;
  char text_[256];
};
