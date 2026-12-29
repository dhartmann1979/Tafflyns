// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
// Kleiner MQTT-Teilnehmer (3.1.1, nur QoS 0) auf einer Leitung. Wartet nie.
#pragma once
#include <stddef.h>
#include <stdint.h>

#include "plattform.h"

class Mqtt {
 public:
  struct Anmeldung {
    const char* kennung = "";       // höchstens 128 Zeichen
    const char* nutzer = "";        // leer = ohne Anmeldung
    const char* passwort = "";
    const char* willeThema = "";    // schickt der Server, wenn die Verbindung abreißt
    const char* wille = "";
    bool willeBleibt = false;
  };
  enum class Stand : uint8_t { Aus, Wartet, Da, Abgelehnt };  // abgelehnt: Name oder Passwort stimmt nicht
  using Empfang = void (*)(void* wer, const char* thema, const uint8_t* d, size_t n);

  void empfaenger(Empfang f, void* wer) { f_ = f, wer_ = wer; }
  void beginne(Leitung& l, const Anmeldung& a, uint32_t ms);  // auf einer frischen Leitung
  void takt(uint32_t ms);                                     // so oft wie möglich
  void beende();                                              // meldet sich ab und trennt
  bool abonniere(const char* thema);
  bool sende(const char* thema, const void* d, size_t n, bool bleibt = false);
  Stand stand() const { return stand_; }
  bool da() const { return stand_ == Stand::Da; }

 private:
  static constexpr uint16_t kHalten = 30;  // Sekunden
  static constexpr size_t kThema = 128, kLesen = 1300, kSchreiben = 1700;
  void paket(uint8_t art);
  void ende(Stand s);
  bool raus(uint8_t art, size_t n);  // Inhalt steht ab b_ + 5
  size_t text(size_t n, const char* s);
  size_t text(size_t n, const void* s, size_t l);

  Leitung* l_ = nullptr;
  Empfang f_ = nullptr;
  void* wer_ = nullptr;
  Stand stand_ = Stand::Aus;
  uint8_t lage_ = 0, art_ = 0, e_[kLesen + 1], b_[kSchreiben];
  uint32_t len_ = 0, da_ = 0, gehoert_ = 0, frage_ = 0;
  uint16_t nr_ = 0;
};
