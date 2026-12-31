// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
// Was gerade anliegt, für die Box hinter dem Schriftzug (hinweisbox() in anmelden.js): Post, Updates, Anfragen, Warnungen
#pragma once
#include <circle/string.h>
#include <circle/types.h>
#include "module/badgeruf.h"

namespace hinweise
{
void Json (CString *pZiel);	// /hinweise-stand: {"hinweise":[{"art","zahl","ziel","titel","text","bis"}]}. bis: Unix-Zeit, nur bei Wetterwarnungen. art: achtung, anfrage, post, update
void Anfrage (const char *pName, const char *pTitel, const char *pText);	// nur während Json (). pTitel mit einem %s für den Namen
void AkkuLeer (const char *pName, unsigned nAkku);
void Beduerfnis (const char *pName, boolean bKrank);	// hat Hunger oder ist krank. Steht nur auf dem Badge, die Startseite zeigt es ohnehin
void FuerBadge (Badgeruf::Infos &rZiel);			// dasselbe ganz kurz, für gekoppelte Badges
boolean Gefragt (void);		// jemand hat TafflynOS gerade offen: Dann lohnt es sich, die amtlichen Warnungen zu holen
}
