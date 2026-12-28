// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
// WLANs in der Nähe, nur 2,4 GHz. Gesucht wird vor dem Öffnen des Einrichtungs-WLANs, denn beides zugleich kann der Funkchip nicht zuverlässig.
#pragma once
#include <circle/string.h>
#include <circle/types.h>

class CBcm4343Device;

namespace wlansuche
{
enum TArt { Offen, WPA2, NurWPA3, Alt, Firma };	// nur mit WPA2 und Passwort kommt TafflynOS hinein

void Suchen (CBcm4343Device *pFunk);		// dauert knapp fünf Sekunden
void Auswerten (const u8 *p, unsigned n);	// eine Meldung des Funkchips
boolean Dabei (const char *pName);
int ArtVon (const char *pName);		// TArt, -1 = nicht in der Nähe
void Json (CString *pZiel);			// [{"name":"…","stark":-50,"art":1}, …], das stärkste zuerst
}
