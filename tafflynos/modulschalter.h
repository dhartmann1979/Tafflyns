// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
// Welche Module laufen sollen. Steht auf der SD-Karte, Einstellungen bleiben beim Ausschalten erhalten
#pragma once
#include <circle/string.h>
#include <circle/types.h>

namespace modul
{
enum TModul { Wetter, Sprache, Ki, Google, Haus, Radio, Ansage, Mikro, Ruf, Mesh, Observer, Luecke, Musik, Aprs, Himmel, Zeitung, Kino, Flug, Nachschlagen, Zahl };

boolean Gewaehlt (TModul m);		// der Schalter
boolean An (TModul m);			// läuft wirklich: Was darauf aufbaut, ruht mit
const char *Setzen (const char *pName, boolean bAn);	// schaltet beim Einschalten mit ein, was es braucht. Leer = hat geklappt
const char *Ordnen (const char *pReihe);	// eigene Reihenfolge der Seite, Namen mit Komma. Leer = wie geliefert
void Reihe (CString *pZiel);		// ["radio","wetter",…], leer ohne eigene Reihenfolge
const char *Karten (boolean bSchmal, const char *pLage);	// Karten unter „Ansehen“: „wetter,flug|zeitung“, | trennt Spalten. Leer = automatisch
void KartenJson (CString *pZiel);	// ["breit","schmal"]
void Json (CString *pZiel, boolean (*pFertig) (TModul m) = 0);	// {"wetter":true,…}, mit pFertig statt der Schalter: 0 aus, 1 an, 2 an, aber noch einzurichten
void Kopf (CString *pZiel);		// Zeile für /anmelden.js: was auf den Seiten verschwindet
}
