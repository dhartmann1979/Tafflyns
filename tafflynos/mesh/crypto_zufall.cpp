// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
// rweather/Crypto fragt für neue Schlüssel seinen eigenen Zufall. Hier kommt er vom System
#include <RNG.h>

#include "plattform.h"
RNGClass::RNGClass() {}
RNGClass::~RNGClass() {}
void RNGClass::rand(uint8_t* d, size_t n) { plattform::zufall(d, n); }
RNGClass RNG;
