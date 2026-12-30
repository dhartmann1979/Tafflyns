// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
// Die vier Leitungen zur Funkbrücke an der Stiftleiste, auf jedem Rechner an denselben Stiften (docs/68-bruecke-am-kabel.md):
//   Stift 8 senden, 10 empfangen, 16 RESET, 18 BOOT. RESET und BOOT ziehen wir nur nach unten, nach oben zieht das Board der Brücke
//   Raspberry Pi Zero W bis 4: Mini-UART an GPIO 14, 15 (der große Anschluss gehört Bluetooth), GPIO 23, 24. Pi 5: PL011 an denselben Stiften
//   Banana Pi M2 Zero: UART3 an PA13, PA14, dazu PA15, PC4. Orange Pi Zero 2: UART5 an PH2, PH3, dazu PC15, PC14
#pragma once
#include <circle/types.h>

namespace kabelleitung
{
boolean Da (void);				// kann dieser Rechner das?
boolean Angesteckt (void);			// zieht jemand Stift 10 nach oben? Nur bei geschlossener Leitung, sendet selbst nichts
boolean Oeffnen (void);
void Schliessen (void);
boolean Offen (void);
void Tempo (unsigned nBaud);
unsigned Hoechstens (void);			// Baud
unsigned Lies (u8 *p, unsigned nMax);		// kehrt sofort zurück
void Schreibe (const u8 *p, unsigned n);	// lässt andere Aufgaben dran, solange der Puffer voll ist
void Leer (void);				// wartet, bis alles hinaus ist, und vergisst Empfangenes
void Halte (boolean bReset, boolean bBoot);	// TRUE = nach unten
boolean OhneProtokoll (void);			// Bluetooth braucht am Pi bis 4 den Anschluss des Protokolls. FALSE = die Stifte gehören gerade der Funkbrücke
void Takt (void);				// Der Prozessortakt hat sich geändert, am Pi hängt das Tempo der Mini-UART daran
}
