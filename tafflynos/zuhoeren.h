// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
// Zuhören (/post#zuhoeren): was die Tafflyns auf den Geräten und aus der App einander erzählen, als Sätze (tafflyn/gespraech.hpp).
// Bleibt nur im Speicher, nach einem Neustart fängt es leer an
#pragma once
#include <circle/string.h>

namespace zuhoeren
{
void Hoere (const u8 *p, unsigned n);	// jedes Paket der Tafflyns, von der Brücke oder von einem Gast
void Json (CString *pZiel);		// {"zeilen":[…]}, die älteste zuerst
}
