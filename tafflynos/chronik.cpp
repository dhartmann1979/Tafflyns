// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
#include "chronik.h"
#include "bruecke.h"
#include "datenbank.h"
#include "einzug.h"
#include "mesh/plattform.h"
#include "tafflyn/chronik.hpp"
#include <circle/util.h>

using tafflyn::Chronik;
using tafflyn::ChronikWer;

#define BUCH "stammbaum/chronik.txt"	// je Zeile: Zeit, was (Chronik::Was), Gerät, Beruf vorher, Name
#define HIER "stammbaum/hier.bin"	// wer beim letzten Mal da war
namespace chronik
{
enum { BuchMax = 24000 };
struct TKopf { char Art[4]; u32 nGroesse; };
static Chronik s_Chronik;
static ChronikWer s_Jetzt[Chronik::kLeute];
static boolean s_bGelesen;

static void Laden (void)
{
	s_bGelesen = TRUE;
	const int n = datenbank::Groesse (HIER);
	if (n < (int) sizeof (TKopf)) return;
	u8 *p = new u8[n + 1];
	const TKopf *k = (const TKopf *) p;
	if (p && datenbank::Lesen (HIER, p, n) == (unsigned) n && !memcmp (k->Art, "TCH1", 4) && k->nGroesse == sizeof (ChronikWer))
		s_Chronik.lade ((const ChronikWer *) (p + sizeof *k), (n - sizeof *k) / sizeof (ChronikWer));
	delete [] p;
}

static void Melde (Chronik::Was Was, const ChronikWer &Wer, u8 nVorher, void *p)
{
	CString Z;
	Z.Format ("%u %u %u %u %s\n", plattform::uhrzeit (), (unsigned) Was, Wer.id, (unsigned) nVorher, Wer.name);
	((CString *) p)->Append (Z);
}

static boolean Eintragen (const CString &Neu)
{
	const int nDa = datenbank::Groesse (BUCH);
	const unsigned nAlt = nDa > 0 ? nDa : 0, nNeu = Neu.GetLength ();
	char *p = new char[nAlt + nNeu + 1];
	if (!p) return FALSE;
	boolean bGut = !nAlt || datenbank::Lesen (BUCH, p, nAlt) == nAlt;
	if (bGut)
	{
		memcpy (p + nAlt, (const char *) Neu, nNeu);
		p[nAlt + nNeu] = 0;
		const char *z = p;
		while (strlen (z) > BuchMax && strchr (z, '\n')) z = strchr (z, '\n') + 1;	// das Älteste geht zuerst
		bGut = datenbank::Schreiben (BUCH, z, strlen (z));
	}
	delete [] p;
	return bGut;
}

void Runde (void)
{
	if (!plattform::uhrzeit () || !CBruecke::Get () || !CEinzug::Get ()) return;
	if (!s_bGelesen) Laden ();
	unsigned n = CEinzug::Get ()->Wer (s_Jetzt, Chronik::kLeute);
	n += CBruecke::Get ()->Wer (s_Jetzt + n, Chronik::kLeute - n);
	CString Neu;
	if (!s_Chronik.vergleiche (s_Jetzt, n, Melde, &Neu)) return;
	if (Neu.GetLength () && !Eintragen (Neu)) return;
	const unsigned nLeute = s_Chronik.anzahl () * sizeof (ChronikWer);
	u8 *p = new u8[sizeof (TKopf) + nLeute];
	if (!p) return;
	TKopf *k = (TKopf *) p;
	memcpy (k->Art, "TCH1", 4), k->nGroesse = sizeof (ChronikWer);
	memcpy (p + sizeof *k, s_Chronik.leute (), nLeute);
	datenbank::Schreiben (HIER, p, sizeof *k + nLeute);
	delete [] p;
}

void Json (CString *pZiel)
{
	static const char *const Wort[] = {"", "kam", "heim", "ging", "kind", "beruf", "alt"};
	pZiel->Append ("{\"chronik\":[");
	const int n = datenbank::Groesse (BUCH);
	char *p = n > 0 ? new char[n + 1] : 0;
	if (p)
	{
		p[datenbank::Lesen (BUCH, p, n)] = 0;
		boolean bErster = TRUE;
		for (char *z = p, *pEnde; (pEnde = strchr (z, '\n')); z = pEnde + 1)
		{
			*pEnde = 0;
			char *e;
			const unsigned nZeit = strtoul (z, &e, 10), nWas = strtoul (e, &e, 10), nID = strtoul (e, &e, 10), nVorher = strtoul (e, &e, 10);
			if (!nWas || nWas >= sizeof Wort / sizeof Wort[0] || *e != ' ') continue;
			CString T;
			T.Format ("%s{\"t\":%u,\"a\":\"%s\",\"id\":%u,\"v\":%u,\"n\":", bErster ? "" : ",", nZeit, Wort[nWas], nID, nVorher);
			bErster = FALSE;
			pZiel->Append (T), JsonText (pZiel, e + 1), pZiel->Append ("}");
		}
		delete [] p;
	}
	pZiel->Append ("]}");
}
}
