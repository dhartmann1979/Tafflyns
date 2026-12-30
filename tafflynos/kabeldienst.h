// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
// Die Funkbrücke am Kabel (docs/68-bruecke-am-kabel.md): hält die Leitung, gibt ihr Dateien vom Archiv auf der SD-Karte und rettet sie, wenn sie gar nicht mehr startet.
// Was in den Paketen steht, macht weiter bruecke.cpp. Für sie ist das Kabel nur eine weitere Adresse
#pragma once
#include <circle/net/ipaddress.h>
#include <circle/string.h>

namespace kabeldienst
{
void Starten (void);
boolean Istes (const CIPAddress &r);		// die Adresse, die für das Kabel steht
const CIPAddress &Adresse (void);
boolean Da (void);				// am anderen Ende antwortet jemand
void Senden (const u8 *p, unsigned n);
unsigned Datei (const u8 *p, unsigned n, u8 *pZiel);	// beantwortet draht::Inhalt::Datei. Ziel: kDateiKopf + kDateiStueck
void Suchen (void);				// gleich nachsehen, ob etwas angeschlossen ist
boolean VonSelbst (void);			// darf sich eine neue Brücke am Kabel ohne Knopfdruck verbinden?
void Merke (const u8 *pKennung, boolean bVonSelbst);
const char *Retten (void);			// Firmware frisch aufspielen. Leer = es geht los
void Json (CString *pZiel);
}
