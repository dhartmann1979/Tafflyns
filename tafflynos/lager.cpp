// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
#include "lager.h"
#include "bruecke.h"
#include "datenbank.h"
#include "mesh/plattform.h"
#include "tafflyn/kofferlager.hpp"
#include <circle/logger.h>
#include <circle/util.h>

using namespace tafflyn;

#define LISTE "wesen/lager.bin"
static const char Von[] = "lager";
namespace lager
{
struct TKopf { char Art[4]; u16 nGroesse, frei; };	// danach die Einträge. Neue Felder kommen hinten an LagerEintrag

static void Name (CString *pZiel, u32 nKennung, boolean bVorher) { pZiel->Format ("wesen/lager/%08x%s", nKennung, bVorher ? "-vorher" : ""); }

class CKarte : public ILagerKarte
{
public:
	bool lege (uint32_t kennung, const uint8_t *d, size_t n, bool vorher) override
	{
		CString N, V;
		Name (&N, kennung, FALSE), Name (&V, kennung, TRUE);
		if (vorher)
		{
			const int nAlt = datenbank::Groesse (N);
			u8 *p = nAlt > 0 ? new u8[nAlt] : 0;
			const boolean bGut = nAlt <= 0 || (p && datenbank::Lesen (N, p, nAlt) == (unsigned) nAlt && datenbank::Schreiben (V, p, nAlt));
			delete [] p;
			if (!bGut) return false;
		}
		return datenbank::Schreiben (N, d, n) && datenbank::Groesse (N) == (int) n;
	}
	bool merke (const LagerEintrag *l, size_t n) override
	{
		const unsigned nGesamt = sizeof (TKopf) + n * sizeof *l;
		u8 *p = new u8[nGesamt];
		if (!p) return false;
		const TKopf k = {{'T', 'L', 'G', '1'}, sizeof *l, 0};
		memcpy (p, &k, sizeof k);
		memcpy (p + sizeof k, l, n * sizeof *l);
		const boolean bGut = datenbank::Schreiben (LISTE, p, nGesamt);
		delete [] p;
		return bGut;
	}
};

static KofferLager *Das (void)		// 0 = die Liste ist nicht lesbar, dann lieber nichts überschreiben
{
	static CKarte Karte;
	static KofferLager *s_p;
	static boolean s_bGelesen;
	if (s_bGelesen) return s_p;
	s_bGelesen = TRUE;
	const int n = datenbank::Groesse (LISTE);
	if (n <= 0) return s_p = new KofferLager (Karte);
	u8 *p = new u8[n];
	const TKopf *k = (const TKopf *) p;
	if (p && datenbank::Lesen (LISTE, p, n) == (unsigned) n && n >= (int) sizeof *k && !memcmp (k->Art, "TLG1", 4) && k->nGroesse)
	{
		const unsigned nZahl = (n - sizeof *k) / k->nGroesse, nJe = k->nGroesse < sizeof (LagerEintrag) ? k->nGroesse : sizeof (LagerEintrag);
		LagerEintrag *l = new LagerEintrag[nZahl + 1];
		for (unsigned i = 0; i < nZahl; i++) memcpy (&l[i], p + sizeof *k + i * k->nGroesse, nJe);
		s_p = new KofferLager (Karte);
		s_p->lade (l, nZahl);
		delete [] l;
	}
	else CLogger::Get ()->Write (Von, LogError, "Die Liste der gesicherten Tafflyns ist nicht lesbar");
	delete [] p;
	return s_p;
}

boolean Faellig (u32 nTafflyn, boolean bLaedt)
{
	const unsigned nUhr = plattform::uhrzeit ();
	return nUhr && Das () && Das ()->faellig (nTafflyn, bLaedt, nUhr);
}

boolean Fehlt (u32 nKennung, u32 nFassung, u32 nZeit)
{
	KofferLager *q = Das ();
	if (!q || !plattform::uhrzeit ()) return FALSE;
	for (unsigned i = 0; i < q->anzahl (); i++)
	{
		const LagerEintrag &e = q->eintraege ()[i];
		if (e.kennung == nKennung) return nFassung > e.fassung || (nFassung == e.fassung && nZeit > e.zeit);
	}
	return TRUE;
}
const char *Nimm (const u8 *p, unsigned n, u32 nTafflyn, boolean bApp, u32 nStand)
{
	const unsigned nUhr = plattform::uhrzeit ();
	if (!nUhr) return "Die Basis weiß noch nicht, wie spät es ist.";
	if (!Das ()) return "Die Liste der gesicherten Tafflyns ist nicht lesbar.";
	const char *pFehler = lagerText (Das ()->nimm (p, n, nTafflyn, bApp ? LagerEintrag::App : LagerEintrag::Geraet, nUhr, nStand));
	if (*pFehler) CLogger::Get ()->Write (Von, LogWarning, "Tafflyn nicht gesichert: %s", pFehler);
	return pFehler;
}

unsigned Liste (TStand *pZiel, unsigned nMax)
{
	unsigned n = 0;
	for (; Das () && n < Das ()->anzahl () && n < nMax; n++)
	{
		const LagerEintrag &e = Das ()->eintraege ()[n];
		pZiel[n] = {e.kennung, e.fassung, e.zeit, e.bytes, e.quelle == LagerEintrag::App};
	}
	return n;
}
unsigned Lies (u32 nKennung, u8 *pZiel, unsigned nMax)
{
	CString N;
	Name (&N, nKennung, FALSE);
	return datenbank::Lesen (N, pZiel, nMax);
}

void Json (CString *pZiel)
{
	pZiel->Append ("[");
	for (unsigned i = 0; Das () && i < Das ()->anzahl (); i++)
	{
		const LagerEintrag &e = Das ()->eintraege ()[i];
		CString T;
		T.Format ("%s{\"wer\":%u,\"id\":%u,\"zeit\":%u,\"vorher\":%u,\"bytes\":%u,\"tage\":%u,\"stufe\":%u,\"form\":%u,\"app\":%s,\"name\":", i ? "," : "", e.kennung, e.id, e.zeit, e.vorher, e.bytes, e.tage, e.stufe, e.form,
			  e.quelle == LagerEintrag::App ? "true" : "false");
		pZiel->Append (T);
		JsonText (pZiel, e.name[0] ? e.name : "Tafflyn");
		pZiel->Append ("}");
	}
	pZiel->Append ("]");
}
}
