// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
// Was TafflynMesh vom System braucht: in TafflynOS von Circle, in der Prüfung am PC von Linux
#pragma once
#include <stddef.h>
#include <stdint.h>

namespace plattform {
void zufall(uint8_t* ziel, size_t n);  // sicher genug für Schlüssel
uint32_t uhrzeit();                    // Unixzeit, 0 = noch unbekannt
float grad();
void neustart();
void protokoll(const char* zeile);
}  // namespace plattform

// Eine Verbindung, über die Bytes laufen. Kein Aufruf wartet
class Leitung {
 public:
  virtual ~Leitung() {}
  virtual bool verbunden() = 0;
  virtual int lies(uint8_t* ziel, int max) = 0;  // 0 = nichts da
  virtual bool schreibe(const uint8_t* d, int n) = 0;  // ganz oder gar nicht
  virtual void trenne() = 0;
};

// Ein Weg neben dem Funk, siehe MqttModul: bekommt alles, was gesendet ist, und bringt, was andere darüber senden
class Zweitmodem {
 public:
  virtual ~Zweitmodem() {}
  virtual bool da() = 0;
  virtual void gehoert(const uint8_t* d, int n, uint32_t dauerMs) = 0;  // kam aus der Luft
  virtual void sende(const uint8_t* d, int n, uint32_t dauerMs) = 0;    // ist gerade gefunkt
  virtual int empfange(uint8_t* ziel, bool funk) = 0;  // Platz für 255 Byte, 0 = nichts. funk: Es wird danach auch gefunkt
};
