// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
#pragma once
#include <stddef.h>
#include <stdint.h>
// WAV (16 Bit oder Fließkomma, ein oder zwei Kanäle, beliebige Rate) nach 16 kHz mono, auf gute Lautstärke gebracht und
// ohne Stille an den Rändern. Gibt die Zahl der Werte zurück, 0 = unbrauchbar
size_t wavNach16k(const uint8_t* wav, size_t n, int16_t* aus, size_t max);
