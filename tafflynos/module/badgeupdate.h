// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
// Spielt Firmware auf ein BG02-Badge (docs/67-tafflyns-badge.md), auch auf eins mit der Firmware des Herstellers. Dasselbe Gespräch wie
// BadgeUpdate.java in der Handy-App. Anmeldung und Ablauf nach jieli-ble-badge-research von Electronic Cats (MIT), siehe THIRD_PARTY.md.
// Das Badge fragt selbst nach den Stücken der Datei, in zwei Durchgängen: erst der Lader, dann holt der die Firmware.
#pragma once
#include <stdint.h>

struct Badgedraht {                                        // ae01 hin, ae02 zurück
  virtual bool sende(const uint8_t* d, unsigned n) = 0;    // false = abgerissen
  virtual int lies(uint8_t* z, unsigned max, unsigned ms) = 0;  // nächste Nachricht, 0 = in der Zeit kam nichts, -1 = abgerissen
  virtual void bisGetrennt(unsigned ms) = 0;               // wartet, bis das Badge die Verbindung trennt
  virtual uint32_t ms() = 0;
  virtual void prozent(unsigned p) = 0;                    // so weit ist dieser Durchgang
};

class Badgeupdate {
 public:
  enum Ergebnis { Fertig, Lader, Abgelehnt, Gestoert };    // Abgelehnt: Noch einmal versuchen hilft nicht. Grund steht in fehler()
  explicit Badgeupdate(Badgedraht& d) : d_(d) {}
  Badgeupdate(const Badgeupdate&) = delete;
  ~Badgeupdate();
  bool anmelden(const uint8_t zufall[16]);
  bool istLader();                                         // läuft dort schon der Lader, etwa nach einem Abbruch?
  Ergebnis beginne(const uint8_t* datei, unsigned n);      // erster Durchgang, bei laufender Firmware
  Ergebnis beende(const uint8_t* datei, unsigned n) { return bediene(datei, n); }  // zweiter, mit dem Lader
  const char* fehler() const { return fehler_; }
  bool abgelehnt() const { return abgelehnt_; }            // nach anmelden()
  static void verschluesselt(uint8_t z[16], const uint8_t ein[16]);

 private:
  struct Rahmen { bool frage; uint8_t was, nr; const uint8_t* d; unsigned n; };
  bool genau(uint8_t* z, unsigned n);
  bool sende(uint8_t art, uint8_t was, const uint8_t* vorn, unsigned vn, const uint8_t* d, unsigned n);
  int lies(Rahmen& r, unsigned ms);                        // 1 = da. r gilt bis zum nächsten lies()
  int frage(uint8_t was, const uint8_t* d, unsigned n, Rahmen& r);
  Ergebnis bediene(const uint8_t* datei, unsigned n);
  Ergebnis lage();
  Ergebnis urteil(const Rahmen& r);
  Ergebnis nein(const char* text) { return fehler_ = text, Abgelehnt; }
  Ergebnis weg(int r) { return fehler_ = r < 0 ? "Die Verbindung zum Badge ist abgerissen." : "Das Badge antwortet nicht mehr.", Gestoert; }
  Badgedraht& d_;
  uint8_t rest_[1024];
  unsigned da_ = 0, weg_ = 0;                              // weg_: So viele Bytes vorn gehören zum letzten Rahmen
  uint8_t* aus_ = nullptr;                                 // Platz für einen Rahmen
  unsigned platz_ = 0;
  uint8_t nr_ = 0;
  bool abgelehnt_ = false;
  const char* fehler_ = "";
  char text_[96];
};
