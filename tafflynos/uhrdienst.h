// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
// Smartwatch direkt an TafflynOS (docs/49-uhr.md), eine Adresse: POST /api/uhr. Die Uhr sieht die bekannten Tafflyns in der Nähe und darf sie
// pflegen, sonst nichts. Anmelden ohne Passwort: Uhr und Basis tauschen Schlüssel, beide zeigen dieselbe Zahl, ein Mensch bestätigt sie im
// Browser. Danach trägt jede Anfrage und jede Antwort eine Prüfsumme. Dasselbe Protokoll wie firmware/components/tafflyn_web/src/uhrzugang.hpp
#pragma once
#include <circle/string.h>
#include <circle/types.h>

struct TUhrWesen { u32 nID; char Name[25], Gedanke[161]; u8 nStufe, nForm, nArt, nBild, Bild[64]; boolean bSchlaeft, bDunkel; };	// füllt CBruecke::FuerUhr

namespace uhr
{
void Laden (void);
// Rückgabe: HTTP-Status. bBild: Die Antwort ist kein JSON, sondern ein PNG in Base64
unsigned Anfrage (const char *pJson, CString *pZiel, boolean *pbBild);

// Für den Browser
void Json (CString *pZiel);			// {"zahl":"1234" oder "","uhren":["…"],"bilder":[…]}. bilder: diese Tafflyns soll er zeichnen
boolean Fragt (void);				// eine Uhr wartet auf den Menschen
boolean Bestaetigen (const char *pZahl);
void Ablehnen (void);
boolean Entfernen (const char *pKennung);
// Zeichnen kann nur der Browser (figuren.wasm ist nicht Teil dieses Programms): sieben Haltungen als PNG in Base64, je eine Zeile
const char *Bilder (const char *pID, const char *pSchluessel, const char *p, unsigned n);
}
