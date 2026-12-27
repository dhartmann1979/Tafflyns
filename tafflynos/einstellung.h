// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
// Einstellungen der Basis selbst, in SD:/system.txt. Datei löschen = Vorgaben
#pragma once
#include <circle/types.h>

namespace einstellung
{
void Laden (void);			// früh beim Start. Führt auch „Alles zurücksetzen“ aus, wenn es vorgemerkt ist
boolean Auto (void);			// Updates von selbst
const char *Zeitserver (void);
const char *SetzeAuto (boolean bAn);	// leer = hat geklappt
const char *SetzeZeitserver (const char *pName);
unsigned TaktVon (void);			// MHz, 0 = so weit der Pi kann
unsigned TaktBis (void);
const char *SetzeTakt (unsigned nVon, unsigned nBis);
boolean Zuruecksetzen (void);		// merkt es für den nächsten Start vor
}
