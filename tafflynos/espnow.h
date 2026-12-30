// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
// ESP-NOW über den eingebauten Funkchip statt über eine Funkbrücke, als Versuch (docs/69-espnow-eingebaut.md). Ab Werk aus.
// Zum Messen spielt die gekoppelte Funkbrücke die Gegenstelle: Beide schicken sich numerierte Pakete und zählen, was ankommt
#pragma once
#include <circle/string.h>
#include <circle/types.h>

namespace espnow
{
constexpr unsigned kKopf = 24, kDazu = 15, kNutzlast = 250;	// 802.11, danach Kategorie, Element und Fassung
constexpr unsigned kRahmenMax = kKopf + kDazu + kNutzlast;
unsigned Baue (u8 *pZiel, const u8 *pVon, const u8 *pAn, const void *p, unsigned n);	// pZiel: kRahmenMax. Fassung 1, die versteht jeder ESP32
unsigned Lies (const u8 *p, unsigned n, u8 *pZiel);			// Nutzlast (bis kNutzlast), 0 = kein ESP-NOW

// Auf den Ausweichfassungen mit Linux gibt es den Versuch nicht, die Einstellungen zeigen ihn dann nicht
#if defined TAFFLYN_LINUX && !defined TAFFLYN_NATIV
	#define TAFFLYN_OHNE_ESPNOW
#endif
#ifndef TAFFLYN_PROBE
boolean An (void);			// eingeschaltet, gilt ab dem Start
void Vorbereiten (void);		// der Funkchip ist an, aber noch nicht im Heimnetz
void Starten (void);
const char *Schalten (boolean bAn);	// startet neu
const char *Messen (void);
void Ergebnis (const u8 *p, unsigned n);	// von der Funkbrücke, Inhalt::Probe
void Json (CString *pZiel);
#endif
}
