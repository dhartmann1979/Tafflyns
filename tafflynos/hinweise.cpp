// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
#include "hinweise.h"
#include "besuch.h"
#include "bruecke.h"
#include "einzug.h"
#include "moduldienst.h"
#include "postdienst.h"
#include "uhrdienst.h"
#include "updateliste.h"
#include "tafflyn/matrixfunk.hpp"
#include <circle/timer.h>
#include <circle/util.h>

namespace hinweise
{
static unsigned s_nGefragt;
static CString *s_pZiel;
static Badgeruf::Infos *s_pBadge;	// nur während FuerBadge ()

boolean Gefragt (void) { return s_nGefragt && CTimer::Get ()->GetUptime () - s_nGefragt < 120; }

static void Dazu (const char *pArt, const char *pTitel, const char *pText, const char *pZiel, unsigned nZahl = 1, u32 nBis = 0)
{
	CString T;
	const unsigned l = s_pZiel->GetLength ();
	T.Format ("%s{\"art\":\"%s\",\"zahl\":%u,\"ziel\":\"%s\",\"titel\":", ((const char *) *s_pZiel)[l - 1] == '}' ? "," : "", pArt, nZahl, pZiel);
	s_pZiel->Append (T);
	JsonText (s_pZiel, pTitel);
	s_pZiel->Append (",\"text\":");
	JsonText (s_pZiel, pText);
	if (nBis) T.Format (",\"bis\":%u", (unsigned) nBis), s_pZiel->Append (T);
	s_pZiel->Append ("}");
}

void Anfrage (const char *pName, const char *pTitel, const char *pText)
{
	if (s_pBadge) return s_pBadge->hinweis (Badgeruf::Hinweis::Anfrage, pName, *pTitel == '%' ? " will zu dir" : " weg?");
	CString T;
	T.Format (pTitel, pName);
	Dazu ("anfrage", T, pText, "/");
}
void AkkuLeer (const char *pName, unsigned nAkku)
{
	if (s_pBadge) return s_pBadge->hinweis (Badgeruf::Hinweis::Warnung, pName, ": Akku leer");
	CString T, U;
	T.Format ("Akku von %s ist fast leer", pName);
	U.Format ("Nur noch %u %%. Bitte ans Ladekabel", nAkku);
	Dazu ("achtung", T, U, "/");
}

void Beduerfnis (const char *pName, boolean bKrank)
{
	if (s_pBadge) s_pBadge->hinweis (Badgeruf::Hinweis::Warnung, pName, bKrank ? ": krank" : ": Hunger");
}
void FuerBadge (Badgeruf::Infos &rZiel)
{
	if (const unsigned n = postdienst::Ungelesen ())
	{
		char Von[64];
		CString T;
		postdienst::VonWem (Von, sizeof Von);
		if (n == 1 && *Von) T.Format ("Post von %s", Von);
		else if (n == 1) T = "Neue Post";
		else T.Format ("%u neue Briefe", n);
		rZiel.hinweis (Badgeruf::Hinweis::Post, T);
	}
	s_pBadge = &rZiel;	// ab hier darf keine andere Aufgabe drankommen, sonst landete ihr Json () hier
	if (CBruecke::Get ()) CBruecke::Get ()->Hinweise ();
	if (uhr::Fragt ()) rZiel.hinweis (Badgeruf::Hinweis::Anfrage, "Uhr will dazu");
	if (CEinzug::Get ()) CEinzug::Get ()->Hinweise ();
	if (CBesuch::Get ()) CBesuch::Get ()->Hinweise ();
	s_pBadge = 0;
}

static void Update (const updateliste::TEintrag &E)
{
	using namespace updateliste;
	if (!strcmp (E.pArt, "badge") && E.nAkku != Ohne && E.nAkku <= 5 && !E.bLaedtAkku && E.nVor >= 0 && E.nVor <= 900) AkkuLeer (E.Name, E.nAkku);
	if (!E.bDa || (E.Lage != Bereit && E.Lage != Fehler) || !E.Neu.GetLength ()) return;	// wer weg ist, kann es gerade nicht bekommen
	CString T, U;
	T.Format ("%s hat ein Update", E.Name.GetLength () ? (const char *) E.Name : (const char *) E.Geraet);
	U.Format (E.Lage == Fehler ? "Fassung %s hat noch nicht geklappt" : "Fassung %s ist da", (const char *) E.Neu);
	Dazu ("update", T, U, "/einstellungen#updates");
}

void Json (CString *pZiel)
{
	const unsigned t = CTimer::Get ()->GetUptime ();
	s_nGefragt = t ? t : 1;
	s_pZiel = pZiel;
	pZiel->Append ("{\"hinweise\":[");
	if (CModulDienst::Get ())
	{
		tafflyn::UhrWarnung W[tafflyn::UhrWarnungen::kMax];
		const int n = CModulDienst::Get ()->Warnungsliste (W, tafflyn::UhrWarnungen::kMax);
		for (int i = 0; i < n; i++) Dazu ("achtung", W[i].text, "Quelle: Deutscher Wetterdienst", "/", 1, W[i].bis);
	}
	if (CBruecke *pB = CBruecke::Get ())
	{
		if (pB->Weg () >= 60) Dazu ("achtung", "Die Funkbrücke ist nicht erreichbar", "Solange hört die Basis keine Tafflyns", "/monitor#bruecke");
		pB->Hinweise ();
	}
	if (CBesuch::Get ()) CBesuch::Get ()->Hinweise ();
	if (CEinzug::Get ()) CEinzug::Get ()->Hinweise ();
	if (uhr::Fragt ()) Dazu ("anfrage", "Eine Uhr möchte mitmachen", "Vergleiche die Zahl auf der Startseite", "/");
	if (const unsigned n = postdienst::Ungelesen ())
	{
		CString T;
		if (n == 1) T = "1 neuer Brief"; else T.Format ("%u neue Briefe", n);
		Dazu ("post", T, n == 1 ? "Er wartet auf der Seite Post" : "Sie warten auf der Seite Post", "/post", n);
	}
	updateliste::Alle (Update);
	pZiel->Append ("]}");
}
}
