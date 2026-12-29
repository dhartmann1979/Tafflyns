// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
// Was die Teile der Pi-Basis voneinander wissen. Alle laufen als Aufgaben auf einem Kern und geben ihn nur an festen Stellen ab,
// darum braucht hier nichts eine Sperre.
#pragma once
#include <circle/types.h>
#include "tafflyn/netzadresse.hpp"

struct TZustand
{
	boolean bEinrichten;		// eigenes WLAN statt Heimnetz
	boolean bGescheitert;
	unsigned nGrund;		// warum wieder eingerichtet wird, siehe TGrund
	char Zuletzt[33];		// Name des WLANs in wlan.conf
	boolean bKabel;			// im Heimnetz über das Netzwerkkabel
	boolean bUsb;			// USB läuft
	boolean bNeustart;		// jemand hat WLAN-Daten gespeichert
	boolean bAus;			// dabei nicht wieder starten: Der Stecker soll gezogen werden
	unsigned nLetzterBesuch;	// Laufzeit in s, für den neuen Versuch mit dem Heimnetz
	char Land[3];			// für den Funk, aus wlan.conf
	char Marke[33];			// steht in der Seite, jede Änderung muss sie nennen: So kann keine fremde Webseite etwas auslösen
	char IP[16];
};
enum TGrund { GrundKeiner, GrundKeinWlan, GrundKeineAdresse, GrundGewollt };	// steht in einrichten.txt
extern TZustand g_Zustand;

boolean WlanSpeichern (const char *pSSID, const char *pPasswort, const char *pLand);	// SD:/wlan.conf
boolean NetzSpeichern (const tafflyn::Netzadresse &rNetz);			// SD:/netz.txt
void NochmalEinrichten (void);					// Neustart in das Einrichtungs-WLAN
// Was dem System gehört (datenbank::Gehoert), geht in die Datenbank, der Rest auf die SD-Karte
boolean DateiDa (const char *pPfad);
boolean DateiWeg (const char *pPfad);			// TRUE = danach ist sie weg
boolean DateiSchreiben (const char *pPfad, const void *pDaten, unsigned n);	// ganz oder gar nicht
unsigned DateiLesen (const char *pPfad, void *pZiel, unsigned nMax);	// 0 = fehlt, leer oder zu groß
void ZufallsBytes (u8 *pZiel, unsigned n);
