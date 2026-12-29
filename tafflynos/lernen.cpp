// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
#include "lernen.h"
#include "bruecke.h"
#include "datenbank.h"
#include "module/lernplan.h"
#include "moduldienst.h"
#include "modulschalter.h"
#include "zustand.h"
#include <circle/logger.h>
#include <circle/sched/scheduler.h>
#include <circle/timer.h>
#include <circle/util.h>

#define FUNDE "nachschlagen/funde.txt"	// Ablage der Datenbank
namespace lernen
{
static const char Von[] = "lernen";
static const Lernumwelt U = {
	[] (uint32_t nID, uint8_t nWas, const char *p, unsigned n) -> unsigned { return CBruecke::Get () ? CBruecke::Get ()->Fern (nID, nWas, p, n) : 0; },
	[] (unsigned nNr, uint8_t *pLage, const uint8_t **pp, unsigned *pn) -> bool { return CBruecke::Get ()->FernFertig (nNr, pLage, pp, pn); },
	[] (const char *pName, void *p, unsigned nMax) -> unsigned { return datenbank::Lesen (pName, p, nMax); },
	[] (const char *pName, const void *p, unsigned n) -> bool { return datenbank::Schreiben (pName, p, n); },
	[] (const char *pName) -> bool { return datenbank::Loeschen (pName); },
	[] (const char *pAnfang, void (*pFund) (const char *, unsigned, void *), void *p) { datenbank::Liste (pAnfang, pFund, p); }
};
static Blaetter s_Blaetter (U);
static Vorleser s_Vorleser (U);
static Nachschlag s_Nachschlag;
static boolean s_bGelesen;

static unsigned Wesen (Lernwesen *pZiel) { return CBruecke::Get () ? CBruecke::Get ()->FuersLernen (pZiel, Blaetter::kWesen) : 0; }

static void Lesen (void)
{
	if (s_bGelesen) return;
	s_bGelesen = TRUE;
	const int n = datenbank::Groesse (FUNDE);
	char *p = n > 0 ? new char[n + 1] : 0;
	if (p && datenbank::Lesen (FUNDE, p, n) == (unsigned) n) p[n] = 0, s_Nachschlag.lies (p);
	delete [] p;
}
static void Sichern (void)
{
	const unsigned MAX = 16000;	// zwölf Funde mit langen Adressen
	char *p = new char[MAX];
	Schreiber s = {p, MAX};
	if (p && (s_Nachschlag.json (s), s.passt ())) datenbank::Schreiben (FUNDE, p, s.n);
	delete [] p;
}

void Takt (unsigned t)
{
	Lernwesen w[Blaetter::kWesen];
	const unsigned n = Wesen (w);
	const boolean bFrei = CBruecke::Get ()->FunkFrei ();
	s_Blaetter.takt (t, w, n, bFrei && (t % 20 == 12 || (s_Blaetter.holt () && t % 4 == 0)));	// wartet ein Mensch darauf, geht es schneller
	if (!s_Vorleser.takt (t, w, n, CBruecke::Get ()->FunkFrei () && t % 20 == 2)) return;
	Lesen ();
	s_Nachschlag.merke (s_Vorleser.fund ());
	Sichern ();
}

void Nachschlagen (Http &H, char *pPuffer, unsigned nMax, unsigned t)
{
	const unsigned nUhr = CTimer::Get ()->GetUniversalTime ();
	Lernwesen w[Blaetter::kWesen];
	Vorleser::Wunsch W;
	if (!modul::An (modul::Nachschlagen)) { s_Vorleser.vergiss (); return; }
	if (s_Nachschlag.ruht (nUhr) || !s_Vorleser.wunsch (t, w, Wesen (w), W)) return;
	static Nachschlag::Fund f;
	f = Nachschlag::Fund ();
	f.zeit = nUhr, f.thema = W.thema;
	u32 z;
	ZufallsBytes ((u8 *) &z, sizeof z);
	boolean bGut = FALSE;
	s_Nachschlag.vergissFehler ();
	if (W.thema == Nachschlag::Nachricht && modul::An (modul::Zeitung))	// was in der eigenen Zeitung steht, geht vor
	{
		const Zeitung &Z = CModulDienst::Get ()->DieZeitung ();
		unsigned nAlle = 0;
		for (int i = 0; i < Z.n; i++) nAlle += Z.quelle[i].n;
		unsigned k = nAlle ? z % nAlle : 0;
		for (int i = 0; i < Z.n && nAlle && !bGut; k -= Z.quelle[i++].n)
			if (k < (unsigned) Z.quelle[i].n)
			{
				const Zeitung::Meldung &M = Z.quelle[i].m[k];
				bGut = Nachschlag::schlagzeile (M.titel, Z.quelle[i].name, f.text);
				if (bGut) kopiere (f.quelle, sizeof f.quelle, Z.quelle[i].name);
				if (bGut && strlen (M.link) < sizeof f.link) strcpy (f.link, M.link);
				break;
			}
	}
	if (W.thema == Nachschlag::Wetterbericht)
	{
		bGut = modul::An (modul::Wetter) && CModulDienst::Get ()->DasWetter ().morgen (f.text, sizeof f.text, nUhr);
		if (bGut) strcpy (f.quelle, "Deutscher Wetterdienst"), strcpy (f.link, "https://www.dwd.de/");
		else f.thema = Nachschlag::Wissen;
	}
	if (!bGut) bGut = s_Nachschlag.hole (H, f.thema, W.hobby, z, pPuffer, nMax, f, nUhr);
	if (bGut) s_Vorleser.bringe (t, f); else s_Vorleser.nichts (t);
	CLogger::Get ()->Write (Von, bGut ? LogNotice : LogWarning, bGut ? "Etwas zum Vorlesen gefunden" : "Nichts zum Vorlesen gefunden");
}

unsigned Json (char *pZiel, unsigned nMax)
{
	Schreiber s = {pZiel, nMax};
	Lesen ();
	s.f ("{");
	s_Blaetter.json (s);
	const boolean bAn = modul::An (modul::Nachschlagen);
	s.f (",\"nachschlagen\":{\"an\":%s,\"fehler\":", bAn ? "true" : "false");
	s.text (bAn ? s_Nachschlag.fehler () : "");
	s.f (",\"funde\":");
	s_Nachschlag.json (s);
	s.f ("}}");
	return s.passt () ? s.n : 0;
}
unsigned Blatt (u32 nTafflyn, unsigned nTag, u8 *pZiel, unsigned nMax) { return s_Blaetter.blatt (nTafflyn, nTag, pZiel, nMax); }
const char *Holen (u32 nTafflyn)
{
	Lernwesen w[Blaetter::kWesen];
	return s_Blaetter.hole (CTimer::Get ()->GetUptime (), nTafflyn, w, Wesen (w));
}
const char *Suchen (u32 nTafflyn)
{
	Lernwesen w[Blaetter::kWesen];
	if (!modul::An (modul::Nachschlagen)) return "Schalte das Modul zuerst ein.";
	if (s_Nachschlag.ruht (CTimer::Get ()->GetUniversalTime ())) return "Wikipedia bittet um eine Pause. Versuch es in einer Stunde noch einmal.";
	return s_Vorleser.jetzt (CTimer::Get ()->GetUptime (), nTafflyn, w, Wesen (w));
}
}
