// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
// Spricht mit runden Badges (tafflyn/badge_draht.hpp): suchen, Firmware aufspielen, das Tafflyn darauf lesen und pflegen.
// Alles hier wartet, darum nur aus der Aufgabe in badgedienst.cpp rufen. Kennt weder Netz noch SD-Karte, prüfen mit pruefen_badge.sh
#pragma once
#include "badgeupdate.h"
#include "tafflyn/badge_draht.hpp"
#include "tafflyn/kapsel_sprache.hpp"

struct Badgeumwelt {
  uint32_t (*ms)();
  void (*schlaf)(unsigned ms);
  void (*sende)(const uint8_t* d, unsigned n);              // an den Funk: badgefunk.cpp, in TafflynOS Mini badge.cpp
  bool (*funkDa)();                                         // kann dieser Rechner Bluetooth?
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
    bool fein;                                              // ab 4.3 („e“ 2): Bildschirmzeit 15 bis 120 s, Helligkeit und Lautsprecher in Stufen zu 12,5 %, dazu dimm
    uint8_t dimm, bt;                                       // aus, 15, 30, 45, 60 s; Bluetooth
    char fassung[4];
    uint8_t s[kStandMax];                                   // Paket „s“ ab Byte 2, wie es kam
    unsigned sn;
  };

  // Was die Basis dem Badge mitbringt. Welche Firmware was versteht, weiß erzaehle()
  static constexpr unsigned kHimmel = 22, kGaeste = 8, kBild = 64;  // Himmel::kBytes, KAPSEL_FERN_MAX, KAPSEL_AUSSEHEN_MAX
  struct Gast { char name[25]; bool schlaeft; uint8_t bild[kBild], n; };
  using Hinweis = tafflyn::KapselHinweis;                   // Post, Anfrage, Warnung, Update
  struct Zettel { Hinweis art; char text[tafflyn::kKapselHinweisText + 1]; };
  static constexpr unsigned kZettel = tafflyn::kKapselHinweise;
  struct Infos {
    uint8_t himmel[kHimmel];
    bool himmelDa;
    uint8_t art;                                            // 1 = TafflynOS, 2 = TafflynOS Mini
    char name[25];
    Gast gast[kGaeste];
    unsigned gaeste;
    Zettel zettel[kZettel];                                 // was anliegt, das Wichtigste zuerst. Nur für gekoppelte
    unsigned zettelN;
    void hinweis(Hinweis art, const char* text, const char* rest = "");  // kürzt text, nicht rest
  };
  // Wem gehört das Badge? Gekoppelt wird ab Badge-Firmware 4.6
  enum class Bund : uint8_t { ZuAlt, Frei, Unser, Fremd };
  // So oft sieht die Basis von selbst nach: am Ladekabel öfter, dort ist das Badge immer zu erreichen
  static constexpr unsigned kSchauAllein = 900, kSchauKabel = 300;

  explicit Badgeruf(const Badgeumwelt& u, uint8_t lauf = 0) : u_(u) { w_.lauf = lauf; }
  uint8_t lauf() const { return w_.lauf; }                  // damit der nächste Badgeruf weiterzählt: Dieselbe Nummer hält der Funk für denselben Wunsch
  void empfangen(const uint8_t* d, unsigned n);             // vom Funk, darf jederzeit kommen

  // Jeder Text ist ein Fehler für den Menschen, leer = hat geklappt
  const char* suche(unsigned sekunden, const uint8_t* bis = nullptr);  // bis: nicht länger, wenn dieses Badge da ist
  unsigned funde(const Fund*& f) const { return f = f_, nf_; }
  const char* spiele(const Fund& f, const uint8_t* datei, unsigned n);
  uint8_t schritt() const { return schritt_; }              // 0 = verbindet, 1 = Lader, 2 = Firmware
  uint8_t prozent() const { return prozent_; }

  const char* verbinde(const Fund& f);                      // mit unserer Firmware
  bool verbunden() const { return l_.stand == tafflyn::badge::Stand::Verbunden && l_.lauf == w_.lauf; }
  const char* stelle(uint32_t unix, int viertel);           // Uhr, Zeitzone in Viertelstunden
  const char* lies(Stand& s);
  const char* stelleEin(const Stand& s);                    // fein, anzeige, hell, ton, dimm, bt
  const char* erzaehle(const Infos& i, const Stand& s);     // Wetter ab 4.0, Basis und ihre Tafflyns ab 4.5
  // ich: Nummer dieser Basis, bleibt immer gleich. key: 32 Byte vom Koppeln, nullptr = keiner
  const char* gruesse(const Stand& s, uint32_t ich, const uint8_t* key, Bund& b);
  const char* kopple(uint32_t ich, uint8_t key[32]);        // wartet, bis beide Seiten Ja sagen. Danach wieder gruesse()
  int zahl() const { return zahl_; }                        // zum Vergleichen, -1 = gerade keine
  void zahlStimmt(bool ja) { antwort_ = ja ? 1 : 2; }       // vom Menschen, aus jeder Aufgabe
  bool zahlBejaht() const { return antwort_ == 1; }
  const char* loese();                                      // das Badge vergisst diese Basis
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
  int versiegelt(tafflyn::KapselWort w, const uint8_t* d, unsigned n, int male);  // KapselGrund oder wie frage(): -2 = keine Antwort, -1 = abgerissen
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
  tafflyn::KapselSiegel siegel_;                            // gilt, solange die Verbindung steht
  uint32_t zaehler_ = 0;
  volatile int zahl_ = -1;
  volatile uint8_t antwort_ = 0;                            // 0 = der Mensch überlegt, 1 = ja, 2 = nein
};
