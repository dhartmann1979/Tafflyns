// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
// Einstellungen, Updates: jedes Gerät, das seine Firmware über diese Basis bekommt, mit Fassung, Messwerten und Fortschritt.
// Jeder Dienst kennt seine Geräte selbst und hängt sie mit Dazu() an. Die Seite dazu ist updates.js
#pragma once
#include <circle/string.h>
#include <circle/types.h>

namespace updateliste
{
enum TLage { Aktuell, Bereit, Laedt, Wartet, StartetNeu, Fehler };	// kennt updates.js
enum { Ohne = -100000 };			// diesen Wert gibt es nicht
struct TEintrag
{
	const char *pArt, *pWeg;		// basis, bruecke, mini, tafflyn, modem, matrixuhr, badge. internet, wlan, funk, bt, mesh
	CString ID, Name, Geraet, Fassung, Neu, Text;
	TLage Lage = Aktuell;
	int nProzent = -1, nVor = -1;		// -1 = unbekannt. nVor: Sekunden, seit es zuletzt da war
	boolean bDa = TRUE, bKnopf = FALSE, bLaedtAkku = FALSE;
	int nAkku = Ohne, nLast = Ohne, nGrad = Ohne, nFrei = Ohne, nRSSI = Ohne, nSeit = Ohne;	// Prozent, Promille, Zehntelgrad, KB, dBm, Sekunden
	TEintrag (const char *a, const char *w) : pArt (a), pWeg (w) {}
};
void Dazu (CString *pZiel, const TEintrag &E);
void Alle (void (*pWer) (const TEintrag &E));	// dieselben Geräte für hinweise.cpp, ohne dass die Liste als angesehen gilt
void Json (CString *pZiel);			// /update-stand
const char *Befehl (const char *pArt, const char *pID);	// „Jetzt aktualisieren“. Rückgabe: Fehler oder ""
boolean Offen (void);				// jemand sieht sich die Liste gerade an: Dann lohnt es sich, die Geräte nach ihren Werten zu fragen
void Fassung (CString *pZiel, u32 v);		// 0x011D00 = „1.29.0“, 0 = leer
u32 Zahl (const char *p);			// umgekehrt, 0 = keine Fassung
}
