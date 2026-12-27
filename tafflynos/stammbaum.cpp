// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
#include "stammbaum.h"
#include "bruecke.h"
#include "datenbank.h"
#include "meshdienst.h"
#include <circle/string.h>
#include <circle/util.h>

#define ENTDECKT "stammbaum/entdeckt.txt"	// je Zeile: Nummer der Art, Zeit, Name dessen, bei dem sie zuerst zu sehen war
namespace stammbaum
{
enum { Hoechstens = 400, Laenge = 6000, Arten = 64 };

static void Zaehle (const char *, unsigned, void *p) { ++*(unsigned *) p; }

boolean Merken (const char *pJson, unsigned n)
{
	static const char Anfang[] = "{\"art\":";
	if (n < 20 || n > Laenge || strlen (pJson) != n || memcmp (pJson, Anfang, sizeof Anfang - 1) || pJson[n - 1] != '}' || strchr (pJson, '\n')) return FALSE;
	const char *z = pJson + sizeof Anfang - 1;
	char Name[32] = "stammbaum/w";
	unsigned l = strlen (Name);
	while (*z >= '0' && *z <= '9' && l < sizeof Name - 1) Name[l++] = *z++;
	Name[l] = 0;
	if (*z != ',' || l < 12) return FALSE;
	unsigned nDa = 0;
	if (datenbank::Groesse (Name) < 0) datenbank::Liste ("stammbaum/w", Zaehle, &nDa);
	return nDa < Hoechstens && datenbank::Schreiben (Name, pJson, n);
}

static u64 s_nArten;	// was schon entdeckt ist
static boolean s_bGelesen;
static char s_Buch[Arten * 48 + 1];

static void Buch (void)
{
	if (s_bGelesen) return;
	s_bGelesen = TRUE;
	s_Buch[datenbank::Lesen (ENTDECKT, s_Buch, sizeof s_Buch - 1)] = 0;
	for (const char *z = s_Buch; *z; z = strchr (z, '\n') + 1)
	{
		const unsigned a = strtoul (z, 0, 10);
		if (a < Arten) s_nArten |= 1ull << a;
		if (!strchr (z, '\n')) break;
	}
}

void Gesehen (const char *pName, unsigned nStufe, const u8 *pBild, unsigned n)
{
	// Aufbau: 24 Byte Aussehen, 9 Byte Stil, dann die Zusatzgene (erbe.hpp) mit zwei Anlagen, 0 = Tafflyn
	if (!nStufe || n < 36 || !pBild[33] || !*pName) return;		// ein Ei verrät noch nichts
	Buch ();
	for (unsigned i = 34; i < 36; i++)
	{
		const unsigned a = pBild[i] - 1u;
		const unsigned nZeit = plattform::uhrzeit ();
		if (a >= Arten || s_nArten >> a & 1 || !nZeit) continue;
		CString Z;
		Z.Format ("%u %u %.24s\n", a, nZeit, pName);
		if (strlen (s_Buch) + Z.GetLength () >= sizeof s_Buch) return;
		strcat (s_Buch, Z);
		s_nArten |= 1ull << a;
		datenbank::Schreiben (ENTDECKT, s_Buch, strlen (s_Buch));
	}
}

// Erst alle Namen, dann lesen: Während einer Abfrage geht keine zweite
struct TNamen { unsigned n; char Name[Hoechstens][24]; };
static void Sammle (const char *pName, unsigned, void *p)
{
	TNamen &N = *(TNamen *) p;
	if (N.n < Hoechstens && strlen (pName) < sizeof N.Name[0]) strcpy (N.Name[N.n++], pName);
}

unsigned Lesen (unsigned nAb, char *pZiel, unsigned nMax)
{
	Buch ();
	CString A ("{\"entdeckt\":[");
	for (const char *z = s_Buch; *z;)
	{
		char *e;
		const char *pEnde = strchr (z, '\n');
		if (!pEnde) break;
		CString T;
		const unsigned a = strtoul (z, &e, 10), nZeit = strtoul (e, &e, 10);
		char Name[73];
		unsigned l = e < pEnde ? pEnde - e - 1 : 0;
		if (l > sizeof Name - 1) l = sizeof Name - 1;
		memcpy (Name, e + 1, l), Name[l] = 0;
		T.Format ("%s[%u,%u,", z == s_Buch ? "" : ",", a, nZeit);
		A.Append (T), JsonText (&A, Name), A.Append ("]");
		z = pEnde + 1;
	}
	A.Append ("],\"weiter\":");
	const unsigned nKopf = A.GetLength () + 16;	// Zahl, Klammer und Zeilenende kommen noch
	if (nKopf > nMax) return 0;
	static TNamen N;
	N.n = 0;
	datenbank::Liste ("stammbaum/w", Sammle, &N);
	unsigned n = nKopf, i = nAb;
	for (; i < N.n; i++)
	{
		const int l = datenbank::Groesse (N.Name[i]);
		if (l <= 0) continue;
		if (n + l + 2 > nMax) break;
		n += datenbank::Lesen (N.Name[i], pZiel + n, nMax - n - 1);
		pZiel[n++] = '\n';
	}
	CString T;
	T.Format ("%u}", i < N.n ? i : 0);
	A.Append (T);
	memcpy (pZiel, (const char *) A, A.GetLength ());
	memset (pZiel + A.GetLength (), ' ', nKopf - 1 - A.GetLength ());
	pZiel[nKopf - 1] = '\n';
	return n;
}
}
