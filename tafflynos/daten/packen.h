// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
// Kleiner gzip-Packer für die Sicherungen. Jedes Programm am PC kann sie öffnen
#pragma once
#include <stddef.h>
#include <stdint.h>

namespace packen
{
size_t platz (size_t n);						// so viel braucht gz() höchstens
size_t gz (const uint8_t *p, size_t n, uint8_t *z, size_t max);		// 0 = passt nicht
size_t groesse (const uint8_t *p, size_t n);				// ausgepackt, laut Datei. 0 = kein gzip
bool aus (const uint8_t *p, size_t n, uint8_t *z, size_t nZiel);	// nZiel = groesse(). Prüft auch die Prüfsumme
uint32_t crc (const uint8_t *p, size_t n);
}
