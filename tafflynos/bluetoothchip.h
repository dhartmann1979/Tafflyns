// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
// Der Bluetooth-Teil des eingebauten Funkchips: Strom, serielle Leitung, Firmware-Nachtrag. Darüber liegt module/bluetooth.cpp.
//   Raspberry Pi Zero W, Zero 2 W, 3, 4: PL011 an GPIO 30 bis 33. Das Protokoll auf den Stiften 14 und 15 endet dann, denn es hat dieselbe Leitung
//   Raspberry Pi 5: eigene Leitung im BCM2712 (UARTA). Banana Pi M2 Zero: UART1 des Allwinner H3
//   Orange Pi Zero 2: dieselbe Leitung wie das WLAN (h3/uwe.cpp), dort gibt es kein Tempo und keinen Nachtrag
// Ein weiterer Rechner braucht nur eine eigene Fassung von TLeitung
#pragma once
#include "module/bluetooth.h"
#include <circle/types.h>

namespace bluetoothchip
{
boolean Da (void);				// hat dieser Rechner einen Funkchip mit Bluetooth, den wir kennen?
Bluetoothumwelt Umwelt (void);
const char *Befund (void);			// warum Bluetooth zuletzt nicht anlief, sonst leer
boolean NachtragNeu (void);			// Der Chip lief ohne Nachtrag an, inzwischen liegt er auf der SD-Karte

// Was aktualisieren.cpp für dieses Modell auf die SD-Karte holt: Dateien von Broadcom/Cypress, darum weder im Programm noch in unserem Release
struct TDatei { const char *pName, *pSumme; };
const TDatei *Dateien (unsigned *pn);
}
