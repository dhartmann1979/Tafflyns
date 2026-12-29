// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
// Seite „Tafflyns“: holt die Tagebuchblätter der Tafflyns über die Funkbrücke in die Datenbank und schlägt für sie nach (module/lernplan.h)
#pragma once
#include <circle/string.h>
#include <circle/types.h>

class Http;

namespace lernen
{
void Takt (unsigned nJetzt);					// jede Sekunde aus der Aufgabe von CBruecke
void Nachschlagen (Http &rHttp, char *pPuffer, unsigned nMax, unsigned nJetzt);	// aus der Aufgabe von CModulDienst, wartet auf das Internet
unsigned Json (char *pZiel, unsigned nMax);			// /lernen-stand, 0 = passt nicht
unsigned Blatt (u32 nTafflyn, unsigned nTag, u8 *pZiel, unsigned nMax);	// 0 = fehlt
const char *Holen (u32 nTafflyn);				// Tagebuch jetzt, leer = kommt
const char *Suchen (u32 nTafflyn);				// jetzt etwas nachschlagen, leer = kommt
}
