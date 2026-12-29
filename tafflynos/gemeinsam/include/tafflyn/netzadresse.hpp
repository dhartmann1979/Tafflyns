// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
// Was beim Einrichten des WLANs geprüft wird, gleich für TafflynOS und die Funkbrücke. Ohne Standardbibliothek von C++, für Circle.
#pragma once

#include <stdint.h>

namespace tafflyn {

struct Netzadresse {
  bool fest = false;  // false: Der Router vergibt die Adresse (DHCP)
  uint8_t ip[4] = {}, maske[4] = {}, router[4] = {}, dns[4] = {};
};

// Leerer DNS-Server = der Router. Antwort leer = gut und `fest`, sonst ein Satz für den Menschen
const char* netzadressePruefen(Netzadresse& z, const char* ip, const char* maske, const char* router, const char* dns);

// Länder, die der Funk von Pi und ESP32 kennt, zwei Großbuchstaben. Dieselbe Liste steht in pi/assistent.js
extern const char kLaender[];
bool landGueltig(const char* land);

}  // namespace tafflyn
