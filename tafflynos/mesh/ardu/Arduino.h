// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
// Das bisschen Arduino, das der Repeater von MeshCore braucht. So läuft er unverändert in TafflynOS und am PC.
#pragma once
#include <ctype.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef uint8_t byte;
typedef bool boolean;
#define PROGMEM
#define pgm_read_byte(p) (*(const uint8_t*)(p))
#define F(s) (s)

unsigned long millis();
unsigned long micros();
void delay(unsigned long ms);
long random(long bis);
long random(long von, long bis);
void randomSeed(unsigned long);
char* ltoa(long v, char* z, int basis);
#ifndef __NEWLIB__  // dort gibt es das schon
char* itoa(int v, char* z, int basis);
#endif
template <class A, class B, class C> inline A constrain(A v, B a, C b) { return v < a ? static_cast<A>(a) : v > b ? static_cast<A>(b) : v; }
#ifndef TAFFLYN_STD_MINMAX
template <class A, class B> constexpr auto min(A a, B b) -> decltype(a < b ? a : b) { return a < b ? a : b; }
template <class A, class B> constexpr auto max(A a, B b) -> decltype(a < b ? a : b) { return a > b ? a : b; }
#endif
#ifndef __GLIBCXX__  // ohne C++-Bibliothek kennt abs() sonst nur ganze Zahlen
inline float abs(float v) { return fabsf(v); }
inline double abs(double v) { return fabs(v); }
#endif
#include "Stream.h"
class Protokoll : public Stream {  // Serial: geht ins Protokoll
 public:
  void begin(unsigned long) {}
  size_t write(uint8_t b) override;
};
extern Protokoll Serial;
