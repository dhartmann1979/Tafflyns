// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
// LED-Matrix-Uhr (docs/63): koppelt sich über die Funkbrücke von selbst (tafflyn/matrixfunk.hpp). Menü: /einstellungen#matrixuhr
// Nicht zu verwechseln mit der Smartwatch, die steht in uhrdienst.h
#pragma once
#include <circle/string.h>

namespace matrixdienst
{
typedef boolean TFeld (const char *pForm, const char *pName, char *pZiel, unsigned nMax);
boolean Funk (const u8 *p, unsigned n, s8 nRSSI);		// ein Paket aus dem Funk. TRUE = gehörte hierher
void Takt (void);				// jede Sekunde, solange die Brücke verbunden ist
boolean Da (void);				// mindestens eine ist gekoppelt
void UpdateJson (CString *pZiel);		// für updateliste.h
void Json (CString *pZiel);			// {"uhren":[…]}, Felder in matrixuhr.js
const char *Befehl (const char *pWas, const char *pForm, TFeld *pFeld);	// setze, finden, weg. Rückgabe: Fehler oder ""
}
