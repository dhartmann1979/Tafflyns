// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
// Mehrere TafflynOS halten sich gleich (docs/65-abgleich.md): über einen MQTT-Server oder direkt im Heimnetz. Beide Wege tragen dieselben Pakete.
// Wer den Code kennt, gehört dazu. Aus ihm entstehen Schlüssel und Treffpunkt, darum sieht der Server weder Inhalt noch Namen.
// Der Standort geht nie über den Server, er gilt nur unter Basen im selben Heimnetz.
// Paket: „AG1“ | Art | von (4) | an (4, 0 = alle) | Unix-Zeit (4) | Zufall (8) | Inhalt, AES-256-CTR | Siegel (16, HMAC-SHA256 über alles davor)
// Nur Logik ohne Verbindung und Uhr, pruefen_fern.cpp spielt damit mehrere Basen durch.
#pragma once
#include <stddef.h>
#include <stdint.h>

class Fern {
 public:
  static constexpr size_t kPaket = 1150, kStueck = 1024, kKopf = 24, kSiegel = 16, kInhalt = kPaket - kKopf - kSiegel;
  static constexpr int kBasen = 8, kListe = 60, kCode = 20;  // Zeichen ohne Striche, je 5 Bit
  static constexpr uint32_t kMax = 200u << 10;
  struct Eintrag { uint32_t kennung, fassung, zeit, bytes; bool app; };  // app: lebt in einer App, sonst auf einem Gerät
  enum Weg : uint8_t { Heimnetz = 1, Server = 2 };

  // Die Basis, auf der es läuft
  class Haus {
   public:
    virtual ~Haus() {}
    virtual int liste(Eintrag* z, int max) = 0;                                              // was hier liegt
    virtual bool lies(uint32_t kennung, uint32_t ab, uint8_t* z, size_t n) = 0;
    virtual bool fehlt(const Eintrag& e) = 0;                                                // hier nicht oder nur älter da
    virtual void nimm(const Eintrag& e, const uint8_t* d) = 0;                               // vollständig, geprüft wird es dort
    virtual size_t wahl(bool mitOrt, uint8_t* z, size_t max) = 0;                            // Einstellungen, beliebige Bytes
    virtual void wahlDa(const uint8_t* d, size_t n, bool mitOrt) = 0;
    virtual void sende(uint8_t wege, const uint8_t* p, size_t n) = 0;                        // Wege: Heimnetz | Server
    virtual void zufall(uint8_t* z, size_t n) = 0;
  };
  struct Basis { uint32_t id, gehoert, fertig; uint8_t weg; char name[33]; };  // gehoert und fertig: Laufzeit in ms, fertig 0 = noch nie

  Fern(Haus& h, uint32_t id, const char* name);
  ~Fern() { delete[] puffer_; }
  Fern(const Fern&) = delete;
  Fern& operator=(const Fern&) = delete;
  static void neuerCode(const uint8_t* zufall13, char* z);  // „ABCD-EFGH-…“, 25 Byte
  static bool ordne(const char* roh, char* z);              // Eingetipptes: klein, ohne Striche, O statt 0. false = kein Code
  bool code(const char* c);                                 // leer = aus
  bool an() const { return an_; }
  const char* treffpunkt() const { return treff_; }         // für das MQTT-Thema
  void takt(uint32_t ms, uint32_t uhr);                     // uhr: Unix-Zeit, 0 = unbekannt
  void empfang(uint8_t weg, const uint8_t* p, size_t n, uint32_t ms, uint32_t uhr);
  void melde() { gemeldet_ = 0; }                           // gleich allen sagen, was hier liegt
  int basen() const { return n_; }
  const Basis& basis(int i) const { return b_[i]; }
  bool holt() const { return puffer_ != nullptr; }

 private:
  enum : uint8_t { Hallo = 1, Liste = 2, Frage = 3, Stueck = 4 };
  void raus(uint8_t art, uint32_t an, uint8_t wege, const uint8_t* d, size_t n);
  void siegel(const uint8_t* p, size_t n, uint8_t* z) const;
  void mische(const uint8_t* kopf, uint8_t* d, size_t n) const;
  void vorstellen(uint32_t an, uint8_t wege);
  void frage(uint32_t ms);
  void weiter(uint32_t ms);
  void fertig();
  Basis* wer(uint32_t id);

  Haus& h_;
  uint32_t id_, uhr_ = 0, gemeldet_ = 0, summe_ = 0;
  int nochmal_ = 0;  // Neues wird dreimal gemeldet, falls ein Paket verloren geht
  char name_[33], treff_[33] = "";
  bool an_ = false;
  uint8_t inhalt_[32], siegel_[32];
  Basis b_[kBasen];
  int n_ = 0;
  // Was noch zu holen ist. Es läuft immer nur eins
  struct Wunsch { Eintrag e; uint32_t von; uint8_t weg; } w_[kListe];
  int wn_ = 0;
  uint8_t* puffer_ = nullptr;
  Wunsch jetzt_ = {};
  uint32_t da_ = 0, gefragt_ = 0;
  int versuche_ = 0;
};
