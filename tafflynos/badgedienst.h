// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
// Runde Badges (docs/67-tafflyns-badge.md): Ihre Tafflyns stehen auf der Startseite wie alle anderen, Suchen und Aufspielen unter Einstellungen (badge.js).
// Es funkt der eingebaute Funkchip (bluetoothchip.cpp, module/badgefunk.cpp), das Gespräch führt module/badgeruf.cpp.
// Bluetooth läuft nur kurz: jede Minute vier Sekunden bei offener Startseite, sonst jede Viertelstunde, dazu solange jemand etwas tut
#pragma once
#include <circle/string.h>
#include <circle/types.h>

namespace badgedienst
{
typedef boolean TFeld (const char *pForm, const char *pName, char *pZiel, unsigned nMax);
void Starten (void);
boolean SpieltAuf (void);			// jetzt nichts neu starten
void Json (CString *pZiel);			// /badge-stand, hält die Verbindung am Leben
void UpdateJson (CString *pZiel);	// für updateliste.h
const char *SpielAuf (const char *pID);	// Adresse in Hex, eins der bekannten. Es wird erst gesucht
const char *Befehl (const char *pWas, const char *pForm, TFeld *pFeld);	// suchen, verbinden, aufspielen, einstellen, neustart, aus, trennen, name, vergessen, koppeln, zahl (ja=1 oder 0), loesen. Rückgabe: Fehler oder ""
// Startseite, Nummern über denen von CBesuch::Pflege
enum { FernAb = 1000000 };
void NachbarnJson (CString *pZiel);	// hängt an die Liste von CBruecke::Json an
boolean Kennt (u32 nID);
unsigned Fern (u32 nID, unsigned nWas, const char *pAuftrag);	// was: 1 Zustand, 6 Tun wie NestFern. 0 = geht gerade nicht
void FernJson (unsigned nNr, CString *pZiel);
}
