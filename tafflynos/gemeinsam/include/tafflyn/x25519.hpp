// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
// X25519-Schlüsseltausch (RFC 7748) für das Koppeln von Tafflyn und Fahrmodul (docs/13).
// Portabel (läuft am PC und auf beiden ESP32), konstante Laufzeit, keine Tabellen.
#pragma once

#include <cstdint>

namespace tafflyn {

// out = skalar * punkt (beide 32 Byte, little endian). Der Skalar wird nach RFC 7748 „geklemmt“.
void x25519(uint8_t out[32], const uint8_t skalar[32], const uint8_t punkt[32]);
// öffentlicher Schlüssel zum geheimen: out = skalar * 9
void x25519Basis(uint8_t out[32], const uint8_t skalar[32]);

}  // namespace tafflyn
