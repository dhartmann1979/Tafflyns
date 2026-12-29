// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
// Kleiner gzip-Packer für die Sicherungen. Jedes Programm am PC kann sie öffnen
#pragma once
#include <stddef.h>
#include <stdint.h>

namespace packen
{
size_t platz (size_t n);						// so viel braucht gz() höchstens
size_t gz (const uint8_t *p, size_t n, uint8_t *z, size_t max);		// 0 = passt nicht
typedef bool TRaus (void *param, const uint8_t *p, size_t n);		// false bricht ab
bool gz (const uint8_t *p, size_t n, TRaus *f, void *param);		// dasselbe in Stücken bis 16 KB, braucht rund 350 KB Speicher
size_t groesse (const uint8_t *p, size_t n);				// ausgepackt, laut Datei. 0 = kein gzip
bool aus (const uint8_t *p, size_t n, uint8_t *z, size_t nZiel);	// nZiel = groesse(). Prüft auch die Prüfsumme
bool strom (const uint8_t *p, size_t n, uint8_t *z, size_t nZiel);	// nur der gepackte Strom, ohne Kopf und Prüfsumme
uint32_t crc (const uint8_t *p, size_t n);
uint32_t crcDahinter (uint32_t a, uint32_t b, size_t n);		// Prüfsumme zweier Teile hintereinander, n = Länge des zweiten
}
