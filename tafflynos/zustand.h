// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
// Was die Teile der Pi-Basis voneinander wissen. Alle laufen als Aufgaben auf einem Kern und geben ihn nur an festen Stellen ab,
// darum braucht hier nichts eine Sperre.
#pragma once
#include <circle/types.h>

struct TZustand
{
	boolean bEinrichten;		// eigenes WLAN statt Heimnetz
	boolean bGescheitert;
	boolean bNeustart;		// jemand hat WLAN-Daten gespeichert
	unsigned nLetzterBesuch;	// Laufzeit in s, für den neuen Versuch mit dem Heimnetz
	char Marke[33];			// steht in der Seite, jede Änderung muss sie nennen: So kann keine fremde Webseite etwas auslösen
	char IP[16];
};
extern TZustand g_Zustand;

boolean WlanSpeichern (const char *pSSID, const char *pPasswort, const char *pLand);	// SD:/wlan.conf
unsigned DateiLesen (const char *pPfad, void *pZiel, unsigned nMax);	// 0 = fehlt, leer oder zu groß
void ZufallsBytes (u8 *pZiel, unsigned n);
