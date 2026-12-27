// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
// Wer darf die Basis steuern? Ein Passwort, danach bekommt jedes Gerät (Browser, App, GNOME) seinen eigenen Zugang.
// Auf der SD-Karte liegen nur Prüfsummen, weder Passwort noch Zugänge.
#pragma once
#include <circle/string.h>
#include <circle/types.h>

namespace anmeldung
{
void Laden (void);
boolean Gesetzt (void);					// gibt es schon ein Passwort?
const char *Setzen (const char *pPasswort);		// nur solange es keins gibt. Leer = hat geklappt
const char *Aendern (const char *pAlt, const char *pNeu, const char *pZugang);	// meldet alle anderen Geräte ab
// Zugang (32 Hexziffern) nach pZugang. Leer = hat geklappt, sonst der Grund
const char *Anmelden (const char *pPasswort, const char *pGeraet, char *pZugang);
boolean Gilt (const char *pZugang);
void Json (CString *pZiel, const char *pZugang);	// Liste der Geräte
boolean Entfernen (unsigned nNr);
}
