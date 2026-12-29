// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
// Der neueste Stand jedes Tafflyns, von Geräten über die Funkbrücke und aus der App (tafflyn/kofferlager.hpp, docs/65-abgleich.md)
#pragma once
#include <circle/string.h>
#include <circle/types.h>

namespace lager
{
boolean Faellig (u32 nTafflyn, boolean bLaedt);		// FALSE auch, solange die Uhrzeit fehlt
const char *Nimm (const u8 *p, unsigned n, u32 nTafflyn, boolean bApp, u32 nStand = 0);	// nStand: von wann er ist, 0 = von jetzt. Leer = liegt auf der Karte
boolean Fehlt (u32 nKennung, u32 nFassung, u32 nZeit);	// ist der Stand einer anderen Basis jünger als der hier?
struct TStand { u32 nKennung, nFassung, nZeit, nBytes; boolean bApp; };
unsigned Liste (TStand *pZiel, unsigned nMax);
unsigned Lies (u32 nKennung, u8 *pZiel, unsigned nMax);	// der neueste Stand, 0 = fehlt
void Json (CString *pZiel);				// [{"wer":…,"name":…,"zeit":…}]
}
