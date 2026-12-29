// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
// Öffnet die verschlüsselte Firmware des runden Badges aus dem Release (.tbf, firmware/kapsel/badge/verschluesseln.py). Der geheime Schlüssel
// kommt vom Menschen und liegt nur auf der SD-Karte. Prüfen mit pruefen_badge.sh
#pragma once
#include <stdint.h>

namespace badgedatei {
constexpr unsigned kKopf = 4 + 256 + 12, kSiegel = 16, kSchluesselMax = 1400;
bool schluesselGut(const uint8_t* k, unsigned n);  // PKCS8, RSA mit 2048 Bit
// Entschlüsselt an Ort und Stelle: Danach liegt die Firmware ab d + kKopf, Rückgabe ist ihre Länge. 0 = passt nicht zusammen oder beschädigt
unsigned oeffne(uint8_t* d, unsigned n, const uint8_t* k, unsigned kn);
}
