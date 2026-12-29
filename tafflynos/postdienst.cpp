// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
#include "postdienst.h"
#include "bruecke.h"
#include "mesh/plattform.h"
#include "mesh/tafflynmesh.h"
#include "post/postwerk.h"
#include "zustand.h"
#include <circle/logger.h>
#include <circle/sched/mutex.h>
#include <circle/util.h>

#define DATEI "SD:/mesh/post.bin"

unsigned long millis (void);	// meshdienst.cpp

namespace postdienst
{
static const char Von[] = "post";
static postwerk::Werk *s_pWerk = 0;
static CMutex *s_pMutex = 0;	// Speichern gibt den Prozessor ab, solange darf keine Webseite hinein
static struct { u32 nID; unsigned nNr; } s_Frage;	// Auftrag bei einem Tafflyn, höchstens einer
static u8 s_Paket[16][256];	// gehört, aber noch nicht verarbeitet. Der Repeater wartet nie auf die Post
static unsigned s_nLang[16], s_nRein = 0, s_nRaus = 0;

struct CSperre { CSperre (void) { s_pMutex->Acquire (); } ~CSperre (void) { s_pMutex->Release (); } };

static void Hoere (const uint8_t *p, int n)
{
	if (n < 3 || n > 255 || s_nRein - s_nRaus == 16) return;	// voll: Es wird wiederholt
	memcpy (s_Paket[s_nRein % 16], p, n);
	s_nLang[s_nRein++ % 16] = n;
}
static unsigned Fragen (unsigned nTafflyn, const char *p, unsigned n)
{
	CBruecke *pB = CBruecke::Get ();
	return pB && (s_Frage.nNr = pB->Fern (nTafflyn, 6, p, n)) ? s_Frage.nID = nTafflyn, s_Frage.nNr : 0;
}

void Starten (void)
{
	const unsigned nMax = 200000;
	u8 *p = new u8[nMax];
	const unsigned n = p ? DateiLesen (DATEI, p, nMax) : 0;
	if (!n && DateiDa (DATEI)) CLogger::Get ()->Write (Von, LogError, "Die Post ist unlesbar");
	const postwerk::Werk::Umwelt U = {
		[] (const uint8_t *d, size_t l) -> bool { return DateiSchreiben (DATEI, d, l); },
		tafflynmesh::sende,
		[] (uint8_t *d, size_t l) { ZufallsBytes (d, l); },
		[] () -> unsigned { return plattform::uhrzeit (); },
		Fragen
	};
	s_pMutex = new CMutex;
	s_pWerk = new postwerk::Werk (U, p, n);
	delete [] p;
	tafflynmesh::mithoerer (Hoere);
}

void Takt (void)
{
	if (!s_pWerk) return;
	CSperre S;
	const unsigned t = millis ();
	for (; s_nRaus != s_nRein; s_nRaus++) s_pWerk->gehoert (s_Paket[s_nRaus % 16], s_nLang[s_nRaus % 16], t);
	const tafflynmesh::Funkwerte f = tafflynmesh::funkwerte ();
	s_pWerk->takt (t, f.bereit);
	CBruecke *pB = CBruecke::Get ();
	static unsigned nAb = 0;
	if (t - nAb < 1000 || !pB) return;
	nAb = t;
	s_pWerk->funkwerte (f.hz, f.bandbreite, f.sf, f.cr);
	u32 nID;
	const char *pName;
	boolean bDa;
	const unsigned nZahl = pB->Hier (0, 0, 0, 0);
	if (!nZahl) s_pWerk->hier (0, 0, 0, "", false);
	for (unsigned i = 0; i < nZahl; i++) pB->Hier (i, &nID, &pName, &bDa), s_pWerk->hier (i, nZahl, nID, pName, bDa);
	if (s_Frage.nNr)
	{
		u8 nLage;
		const u8 *p;
		unsigned n;
		if (!pB->FernFertig (s_Frage.nNr, &nLage, &p, &n)) return;
		const unsigned nNr = s_Frage.nNr;
		s_Frage.nNr = 0;
		if (nLage == 1 || nLage == 2) s_pWerk->antwort (s_Frage.nID, nNr, nLage == 1, p ? p : (const u8 *) "", n, t);
		else s_pWerk->stumm (s_Frage.nID, nNr, t);
	}
	s_pWerk->bote (t);
}

boolean Json (char *pZiel, unsigned *pLaenge)
{
	if (!s_pWerk)
	{
		static const char Nichts[] = "{\"da\":false,\"karte\":\"\",\"meldung\":\"\",\"freunde\":[],\"briefe\":[]}";
		if (*pLaenge < sizeof Nichts) return FALSE;
		memcpy (pZiel, Nichts, *pLaenge = sizeof Nichts - 1);
		return TRUE;
	}
	CSperre S;
	return (*pLaenge = s_pWerk->json (pZiel, *pLaenge)) != 0;
}

const char *Befehl (const char *pWas, const char *pForm, boolean (*pFeld) (const char *, const char *, char *, unsigned))
{
	if (!s_pWerk) return "Die Post braucht das Modul TafflynMesh und ein Funkmodem.";
	static const char Fehlt[] = "Angaben fehlen oder sind zu lang.";
	CSperre S;
	static char a[1000], b[200], c[16];
	const unsigned t = millis ();
	if (!strcmp (pWas, "freund")) return pFeld (pForm, "karte", a, sizeof a) && pFeld (pForm, "name", b, sizeof b) ? s_pWerk->freund (a, b) : Fehlt;
	if (!strcmp (pWas, "freund-weg")) return pFeld (pForm, "id", c, sizeof c) ? s_pWerk->freundWeg (strtoul (c, 0, 10)) : Fehlt;
	if (!strcmp (pWas, "schreiben"))
		return pFeld (pForm, "freund", b, sizeof b) && pFeld (pForm, "an", c, sizeof c) && pFeld (pForm, "text", a, sizeof a) ? s_pWerk->schreibe (strtoul (b, 0, 10), strtoul (c, 0, 10), a, t) : "Der Brief ist zu lang.";
	if (!pFeld (pForm, "nr", b, sizeof b)) return Fehlt;
	if (!strcmp (pWas, "gelesen")) return s_pWerk->gelesen (b);
	if (!strcmp (pWas, "nochmal")) return s_pWerk->nochmal (b, t);
	if (!strcmp (pWas, "weg")) return s_pWerk->loesche (b);
	return Fehlt;
}
}
