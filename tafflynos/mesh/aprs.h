// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
// APRS-IS für das Funkland: meldet Stationen mit Ort an einen APRS-Server und hört, wer dort in der Umgebung ist. Ab Werk aus.
// Was andere senden, merkt sich die Basis unverändert, entschlüsselt wird es erst auf der Seite (funkland.html, aprsLies)
#pragma once
#include "mqttnetz.h"

class Aprs {
 public:
  struct Wahl {
    char host[64] = "aprs.die-n8schicht.de", ruf[10] = "", code[6] = "";  // ohne Passcode hört sie nur zu
    uint16_t port = 14580, umkreis = 50;                                  // km, 0 = nichts empfangen
    bool eigene = false, mesh = false, teilnehmer = false;                // was sie meldet: sich selbst, Repeater, Räume und Sensoren, auch Teilnehmer
    bool ort = false;
    int32_t lat = 0, lon = 0;                                             // Millionstel Grad. Hinaus geht immer nur grob()
  };
  struct Werte { uint8_t last, grad, speicher; };  // Prozent, Grad, Prozent
  enum class Lage : uint8_t { Aus, Sucht, Da, Server };
  Aprs(Netzleitung& n, const Wahl& w) : netz_(n), wahl_(w) {}
  ~Aprs() { delete[] f_; }
  void takt(uint32_t ms, const Werte& w);
  void ende() { netz_.trenne(); da_ = false; lage_ = Lage::Aus; }
  Lage lage() const { return lage_; }
  bool darf() const { return darf_; }  // der Server hat den Passcode anerkannt
  uint32_t gesendet() const { return gesendet_; }
  int gehoert() const { return n_; }
  size_t json(char* ziel, size_t max) const;  // {"liste":[[Name, Absender, Ziel, vor s, Ort, Wetter, Status, Messwerte, PARM, UNIT, EQNS], …]}
  static bool rufzeichen(const char* s);
  static int32_t grob(int32_t v) { return (v + (v < 0 ? -5000 : 5000)) / 10000 * 10000; }  // auf 0,01 Grad, rund ein Kilometer

 private:
  static constexpr int kFunde = 250, kGemeldet = 400;
  struct Fund { char name[10], von[10], ziel[10]; uint32_t wann; char ort[200], wetter[100], status[70], mess[70], teile[3][110]; };
  struct Gemeldet { uint8_t id[6]; uint32_t wann; };
  void lies(uint32_t ms);
  void zeile(char* z, uint32_t ms);
  Fund* fund(const char* name, size_t l, uint32_t ms);
  bool sende(const char* fmt, ...) __attribute__((format(printf, 2, 3)));
  bool naechstes(uint32_t ms, const Werte& w);
  bool station(uint32_t ms);
  void scheitere(uint32_t ms, Lage l);
  Netzleitung& netz_;
  const Wahl wahl_;
  Lage lage_ = Lage::Aus;
  bool da_ = false, darf_ = false, zuLang_ = false;
  char puffer_[600];
  size_t p_ = 0;
  uint32_t wieder_ = 0, warte_ = 0, zuletzt_ = 0, sendeAb_ = 0, ortAb_ = 0, messAb_ = 0, namenAb_ = 0, gesendet_ = 0, nr_ = 0;
  uint8_t schritt_ = 0;
  Fund* f_ = nullptr;
  int n_ = 0, gN_ = 0;
  Gemeldet g_[kGemeldet] = {};
};
