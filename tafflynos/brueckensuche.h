// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
// Holt eine neue Funkbrücke ins WLAN: TafflynOS startet dafür neu, geht als Gast in ihr offenes Einrichtungs-WLAN, trägt dort das eigene WLAN ein,
// wie es sonst ein Handy macht, und startet noch einmal. Danach verbindet sich CBruecke mit ihr. Bluetooth kann Circle nicht.
// Beides zugleich, Heimnetz und Gast, kann der Funkchip nicht. Am Netzwerkkabel geht es genauso.
#pragma once
#include <circle/types.h>

class CBcm4343Device;
class CNetDevice;

namespace brueckensuche
{
enum TLage : u8 { Funk, NichtDa, Zu, NichtHinein, Abgelehnt, Passwort, WlanFehlt, Uebergeben, Drin };	// ab Uebergeben hat sie die Daten
struct TErgebnis { char Art[4]; u8 nLage; u8 ID[6]; u8 frei; };	// ID: Kennung der Brücke in draht.hpp

boolean Kann (void);			// FALSE: Diese Fassung hat keinen eigenen Funk
void WlanName (char *pZiel);		// 33 Byte. Leer: Name oder Passwort stehen nicht lesbar in wlan.conf
const char *Beauftragen (const char *pName, const char *pPasswort);	// leerer Name: das eigene WLAN. Text = Fehler, sonst neu starten
boolean Wlan (char *pName, char *pWort);	// 33 und 64 Byte. Das eigene WLAN samt Passwort, für die Brücke am Kabel. FALSE: steht nicht lesbar in wlan.conf
boolean Faellig (void);			// beim Start: Es gibt einen Auftrag
void Ausfuehren (CBcm4343Device *pFunk);	// danach neu starten. pFunk 0: Funk ging nicht an
boolean Ergebnis (TErgebnis *pZiel);	// TRUE nur einmal je Suche
const char *Text (u8 nLage);		// warum es nicht ging

// Bestätigt das Koppeln auf der Seite der Brücke, wenn dort dieselbe Zahl steht
boolean Bestaetigen (const u8 *pIP, unsigned nZahl);
}
