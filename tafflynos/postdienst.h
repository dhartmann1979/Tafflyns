// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
// Die Eltern-Post (post/postwerk.h) in TafflynOS: Funk über TafflynMesh, Briefe zum Tafflyn über die Funkbrücke. Läuft in der Aufgabe von CMeshDienst
#pragma once
#include <circle/string.h>
#include <circle/types.h>

namespace postdienst
{
void Starten (void);		// sobald TafflynMesh läuft
void Takt (void);
boolean Json (char *pZiel, unsigned *pLaenge);	// /post-stand
const char *Befehl (const char *pWas, const char *pForm, boolean (*pFeld) (const char *, const char *, char *, unsigned));	// /post-…, leer = hat geklappt
}
