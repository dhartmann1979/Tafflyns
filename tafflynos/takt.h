// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
// Der Prozessortakt: langsam, wenn wenig zu tun ist, schnell bei Arbeit, und immer in den Grenzen aus /einstellungen#hardware.
// Nur der Prozessor ändert sich, nicht der Kerntakt, an dem WLAN, SD-Karte und Mikrofon hängen
#pragma once
#include <circle/string.h>

namespace takt
{
void Starten (void);				// liest, was dieser Pi kann. Vorher läuft er mit vollem Takt
void Deckeln (unsigned nGrad, boolean bWenigStrom);	// zweimal je Sekunde: Temperatur in Zehntel Grad. Den Rest regelt eine eigene Aufgabe
const char *Setzen (unsigned nVon, unsigned nBis);	// MHz. leer = hat geklappt
void Json (CString *pZiel);
}
