// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
// Die Eltern-Post (post/postwerk.h) in TafflynOS: Funk über TafflynMesh, Briefe zum Tafflyn über die Funkbrücke. Läuft in der Aufgabe von CMeshDienst
#pragma once
#include <circle/string.h>
#include <circle/types.h>

namespace postdienst
{
void Starten (void);		// sobald TafflynMesh läuft
void Takt (void);
// Für TafflynOS Mini (minibasis.cpp). Fassung der Texte: postwerk.h
unsigned Freunde (char *pZiel, unsigned nMax);
unsigned Briefe (char *pZiel, unsigned nMax);
const char *Schreiben (u32 nFreund, u32 nVon, u32 nAn, const char *pText);	// leer = hat geklappt
void Gast (unsigned nMini, unsigned i, u32 nID, const char *pName);	// wer an dieser Mini wohnt, alle nacheinander. nID 0: Ende der Liste, i ist ihre Länge
void GaesteWarten (boolean bWarten);	// gleich nach dem Start: Freunde sollen nicht erst eine kürzere Liste bekommen
unsigned Ungelesen (void);
void VonWem (char *pZiel, unsigned nMax);	// Absender des neuesten ungelesenen Briefs, leer = unbekannt
boolean Json (char *pZiel, unsigned *pLaenge);	// /post-stand
const char *Befehl (const char *pWas, const char *pForm, boolean (*pFeld) (const char *, const char *, char *, unsigned));	// /post-…, leer = hat geklappt
}
