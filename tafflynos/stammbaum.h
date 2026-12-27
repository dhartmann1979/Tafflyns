// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
// Stammbaum und Glossar (/stammbaum): merkt sich, was jedes Tafflyn von seiner Familie erzählt (ahnenJson in tafflyn/wesensbild.hpp), auch
// wenn es längst ausgezogen ist, und welche Arten hier schon zu sehen waren. Zusammengesetzt wird der Baum im Browser
#pragma once
#include <circle/types.h>

namespace stammbaum
{
boolean Merken (const char *pJson, unsigned n);				// was ein Tafflyn erzählt. FALSE = passt nicht
void Gesehen (const char *pName, unsigned nStufe, const u8 *pBild, unsigned n);	// Aussehen eines Tafflyns: Steckt eine neue Art darin?
unsigned Lesen (unsigned nAb, char *pZiel, unsigned nMax);	// Zeilen: erst eine über alles, dann je Tafflyn eine, ab dem nAb-ten
}
