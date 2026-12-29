// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
// Welche Teile eine Seite zeigt und in welcher Reihenfolge: „flug,-wetter,fest“, ein Minus blendet aus. Leer = wie geliefert.
// „wer“ ist die Reihenfolge der Tafflyns auf der Startseite, nach Kennung. Ohne Circle, geprüft in pruefen_ansicht.cpp
#pragma once
#include <string.h>

namespace ansicht
{
enum { Seiten = 6, Laenge = 200, Tafflyns = 16 };
struct TSeite { const char *pName; const char *pTeile; unsigned nBloecke; };	// von den ersten nBloecke bleibt mindestens einer sichtbar
static const TSeite S[Seiten] = {
	{"dash", "uhr,taf,wetter,wiese,blase", 2}, {"taf", "tagebuch,lernkurve,ueben,spielen,nachgeschlagen,stammbaum", 6}, {"himmel", "wetter,flug,fest", 3},
	{"zeitung", "zeil,quelle", 2}, {"post", "briefe,ohr", 2}, {"wer", "", 0}};

inline unsigned Bis (const char *p) { unsigned n = 0; while (p[n] && p[n] != ',') n++; return n; }	// Circle kennt weder strcspn noch strspn
inline bool Zahl (const char *p, unsigned n) { while (n) if (p[--n] < '0' || p[n] > '9') return false; return true; }
inline int Seite (const char *pName, unsigned n)
{
	for (int i = 0; i < Seiten; i++) if (strlen (S[i].pName) == n && !strncmp (S[i].pName, pName, n)) return i;
	return -1;
}
// Nummer des Teils in der Liste, sonst -1
inline int Teil (const char *pListe, const char *p, unsigned n)
{
	int i = 0;
	for (const char *z = pListe; *z && n; i++)
	{
		unsigned l = Bis (z);
		if (l == n && !strncmp (z, p, n)) return i;
		z += l + (z[l] == ',');
	}
	return -1;
}
// Nur Bekanntes, jedes einmal. Fehlen darf etwas: Was später dazukommt, zeigt die Seite am Ende
inline bool Gut (int nSeite, const char *p)
{
	if (nSeite < 0 || nSeite >= Seiten || strlen (p) >= Laenge) return false;
	if (!*p) return true;
	unsigned nDa = 0, nWeg = 0, nZahl = 0;
	for (const char *z = p;;)
	{
		const bool bWeg = *z == '-';
		if (bWeg) z++;
		const unsigned l = Bis (z);
		if (nSeite == Seiten - 1)
		{
			if (bWeg || !l || l > 10 || !Zahl (z, l) || ++nZahl > Tafflyns) return false;
			for (const char *v = p; v < z; v += Bis (v) + 1) if (Bis (v) == l && !strncmp (v, z, l)) return false;
		}
		else
		{
			const int i = Teil (S[nSeite].pTeile, z, l);
			if (i < 0 || nDa >> i & 1) return false;
			nDa |= 1u << i;
			if (bWeg) nWeg |= 1u << i;
		}
		if (!z[l]) break;
		z += l + 1;
	}
	const unsigned nAlle = (1u << S[nSeite].nBloecke) - 1;
	return !nAlle || (nWeg & nAlle) != nAlle;
}
}
