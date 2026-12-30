// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
// Kleiner Bluetooth-LE-Stapel, nur als Zentrale und für eine Verbindung: HCI (H4), L2CAP, GATT-Fragen, Koppeln ohne Zahl (LE Legacy).
// Mehr braucht das runde Badge nicht. Kennt weder Circle noch Linux, prüfen mit pruefen_badge.sh. Den Chip dahinter bedient bluetoothchip.cpp
#pragma once
#include <stddef.h>
#include <stdint.h>

struct Bluetoothumwelt {
  uint32_t (*ms)();
  void (*schlaf)(unsigned ms);
  void (*zufall)(uint8_t* z, unsigned n);
  // Chip an, Leitung auf 115200 Baud. false = hier gibt es keinen. art 0 und 3 = wie für den Rechner vorgesehen, 1 = Flusskontrolle
  // andersherum, 2 = CTS und RTS gar nicht angeschlossen
  bool (*strom)(bool an, unsigned art);
  bool (*schreibe)(const uint8_t* d, unsigned n);           // H4 zum Chip
  unsigned (*lies)(uint8_t* z, unsigned max);               // was da ist, wartet nicht
  unsigned (*tempo)();                                      // so schnell darf die Leitung werden, 0 = bleibt
  void (*stelleTempo)(unsigned baud);
  unsigned (*zusatz)(const char* chip, const uint8_t*& d);  // Firmware-Nachtrag (.hcd), 0 = keiner da
  void (*befund)(const char* text);                         // warum ein Versuch scheiterte, "" = läuft. Darf fehlen
};

class Bluetooth {
 public:
  static constexpr unsigned kMtu = 247;
  // Rufe von takt() aus. Dürfen nichts fragen, nur merken
  struct Ohr {
    virtual void fund(const uint8_t adresse[6], uint8_t typ, int8_t rssi, const uint8_t* d, unsigned n) = 0;  // AA zuerst
    virtual void meldung(uint16_t griff, const uint8_t* d, unsigned n) = 0;
  };
  Bluetooth(const Bluetoothumwelt& u, Ohr& o) : u_(u), ohr_(o) {}

  bool start();                                             // geht gleich, wenn der Chip schon läuft
  void aus();
  bool laeuft() const { return laeuft_; }
  const char* chip() const { return chip_; }
  bool zusatzGeladen() const { return zusatz_; }
  char startart() const { return char('a' + art_); }
  void takt();                                              // oft rufen
  bool suche(bool an);

  void (*nebenbei)() = nullptr;                             // ruft start() beim Warten, es dauert manchmal lange
  // Alles Folgende wartet. weiter() == false bricht ab
  bool (*weiter)() = nullptr;
  bool verbinde(const uint8_t adresse[6], uint8_t typ, unsigned ms);
  void langePakete();                                       // erst wenn alles steht: Manche Gegenstelle verschluckt sich sonst
  void trenne();
  bool verbunden() const { return griff_ != kKein; }
  bool willKoppeln() const { return willKoppeln_; }
  bool koppeln();
  const char* fehler() const { return fehler_; }            // woran verbinde(), koppeln() oder die letzte Frage scheiterte

  static constexpr int kStumm = -1000;                      // keine Antwort oder getrennt
  // 0 = gut, > 0 = Fehler des Badges (ATT)
  int mtuAushandeln();
  unsigned mtu() const { return mtu_; }
  int dienst(uint16_t uuid, uint16_t& ab, uint16_t& bis);   // ab = 0: gibt es nicht
  struct Merkmal { uint16_t griff, uuid; };
  int merkmale(uint16_t ab, uint16_t bis, Merkmal* z, unsigned max, unsigned& n);
  int beschreibung(uint16_t ab, uint16_t bis, uint16_t uuid, uint16_t& griff);
  int schreibe(uint16_t griff, const uint8_t* d, unsigned n);
  bool wirf(uint16_t griff, const uint8_t* d, unsigned n);  // ohne Antwort. false = gerade kein Platz im Chip

  // Rechenwege des Koppelns, einzeln prüfbar. Alles niederwertiges Byte zuerst
  bool c1(uint8_t z[16], const uint8_t r[16], const uint8_t preq[7], const uint8_t pres[7], uint8_t iat, uint8_t rat, const uint8_t ia[6], const uint8_t ra[6]);
  bool s1(uint8_t z[16], const uint8_t srand[16], const uint8_t mrand[16]);

 private:
  static constexpr uint16_t kKein = 0xFFFF;
  int befehl(uint16_t op, const uint8_t* p = nullptr, unsigned n = 0, unsigned ms = 2000);  // Status, -1 = stumm. Antwort danach in antwort_
  bool sendeBefehl(uint16_t op, const uint8_t* p, unsigned n);
  bool versuche(bool nackt);
  bool zuruecksetzen();
  bool ladeZusatz();
  bool aes(uint8_t z[16], const uint8_t k[16], const uint8_t d[16]);
  void ereignis(const uint8_t* p, unsigned n);
  void le(const uint8_t* p, unsigned n);
  void daten(const uint8_t* p, unsigned n);
  void l2cap(uint16_t kanal, const uint8_t* p, unsigned n);
  bool sendeL2cap(uint16_t kanal, const uint8_t* p, unsigned n);
  bool sicherL2cap(uint16_t kanal, const uint8_t* p, unsigned n);
  int frage(const uint8_t* p, unsigned n, uint8_t erwartet);  // Antwort in att_
  bool smp(uint8_t art, unsigned ms);
  bool warte(uint32_t ab, unsigned ms);
  void getrennt() { griff_ = kKein, unterwegs_ = 0, l2n_ = 0, werteOffen_ = false; }

  Bluetoothumwelt u_;
  Ohr& ohr_;
  unsigned art_ = 0;                                        // so antwortete der Chip zuletzt
  uint16_t letzter_ = 0;                                    // jüngster Befehl, für den Befund
  int letzterStatus_ = 0;
  unsigned gehoert_ = 0;                                    // Bytes seit dem Einschalten
  bool laeuft_ = false, sucht_ = false, zusatz_ = false, willKoppeln_ = false;
  char chip_[12] = "";
  uint8_t eigene_[6] = {}, fremde_[6] = {}, fremdTyp_ = 0;

  uint8_t ein_[1100];                                       // von der Leitung
  unsigned nEin_ = 0;
  uint32_t einMs_ = 0;
  uint16_t op_ = 0;                                         // darauf wartet befehl()
  int status_ = -1;
  uint8_t antwort_[64];
  unsigned nAntwort_ = 0;

  uint16_t griff_ = kKein;
  int verbindet_ = -1;                                      // Ausgang von verbinde(): -1 = offen, sonst Status
  int sicher_ = -1;
  unsigned aclLaenge_ = 27, aclZahl_ = 1, unterwegs_ = 0;
  uint8_t l2_[kMtu + 4 + 16];
  unsigned l2n_ = 0;
  uint8_t att_[kMtu], smp_[17];
  unsigned nAtt_ = 0, nSmp_ = 0, mtu_ = 23;
  uint8_t attFrage_ = 0;
  uint8_t neueWerte_[8];                                    // gewünschte Verbindungswerte, übernimmt takt()
  bool neueWerteDa_ = false, werteOffen_ = false;
  uint8_t trennGrund_ = 0;
  char fehler_[56] = "";
};
