// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
#include "einzug.h"
#include "besuch.h"
#include "bruecke.h"
#include "datenbank.h"
#include "zustand.h"
#include "mesh/plattform.h"
#include <circle/logger.h>
#include <circle/sched/scheduler.h>
#include <circle/timer.h>
#include <circle/util.h>

using namespace tafflyn;

#define LISTE "wesen/einzug.bin"
static const char Von[] = "einzug";
enum : unsigned { ZurApp = 0x80000000 };	// Merker in der Nummer des Auftrags
CEinzug *CEinzug::s_pIch = 0;

struct TKopf { char Art[4]; u16 nGroesse, frei; };	// danach die Einträge. Neue Felder kommen hinten an EinzugEintrag
void BildText (CString *pZiel, const u8 *p, unsigned n);	// bruecke.cpp

void CEinzug::Laden (void)
{
	const int n = datenbank::Groesse (LISTE);
	if (n < 0)	// zum ersten Mal. Liegen aber schon Koffer da, fehlt die Liste nur gerade
	{
		boolean bKoffer = FALSE;
		datenbank::Liste ("wesen/koffer/", [] (const char *, unsigned, void *p) { *(boolean *) p = TRUE; }, &bKoffer);
		m_bBereit = !bKoffer && merke (0, 0);
		if (!m_bBereit) CLogger::Get ()->Write (Von, LogError, "Die Datenbank nimmt keine Bewohner an, es zieht niemand ein");
		return;
	}
	u8 *p = new u8[n + 1];
	const TKopf *k = (const TKopf *) p;
	if (p && datenbank::Lesen (LISTE, p, n) == (unsigned) n && n >= (int) sizeof *k && !memcmp (k->Art, "TEZ1", 4) && k->nGroesse)
	{
		const unsigned nZahl = (n - sizeof *k) / k->nGroesse, nJe = k->nGroesse < sizeof (EinzugEintrag) ? k->nGroesse : sizeof (EinzugEintrag);
		EinzugEintrag *l = new EinzugEintrag[nZahl + 1];
		if (l)
		{
			for (unsigned i = 0; i < nZahl; i++) memcpy (&l[i], p + sizeof *k + i * k->nGroesse, nJe), l[i].name[sizeof l[i].name - 1] = 0;
			m_Einzug.lade (l, nZahl);
			m_bBereit = TRUE;
		}
		delete [] l;
	}
	delete [] p;
	// Nie mit einer leeren Liste weitermachen, wenn es eine gab: Das nächste Speichern würde alle Bewohner vergessen
	if (!m_bBereit) CLogger::Get ()->Write (Von, LogError, "Die Liste der Bewohner ist nicht lesbar, es zieht niemand ein");
}

void CEinzug::Run (void)
{
	Laden ();
	while (1)
	{
		CScheduler::Get ()->MsSleep (500);
		if (!m_bBereit) continue;
		const unsigned t = CTimer::Get ()->GetUptime ();
		if (const u32 n = m_nKlaeren) m_nKlaeren = 0, m_Einzug.entscheide (n, m_bKlaerenWeg);
		if (!m_nBitte && t >= m_nWieder && plattform::uhrzeit () && m_Einzug.schritt () == Einzug::Schritt::Ruhe)
		{
			m_nBitte = CBruecke::Get () ? CBruecke::Get ()->MoechteAusziehen () : 0;
			if (!m_nBitte && CBesuch::Get ()) m_nBitte = CBesuch::Get ()->MoechteAusziehen ();
			if (m_nBitte) m_nWieder = t + 60;	// klappt es nicht, erst nach einer Pause noch einmal
		}
		if (const u32 n = m_nBitte)
		{
			m_nBitte = 0;
			const char *p = m_Einzug.beginne (n, t);
			if (*p) CLogger::Get ()->Write (Von, LogWarning, "%s", p);
		}
		u8 nLage;
		const u8 *p;
		unsigned n;
		if (m_nFrage && (m_nFrage & ZurApp ? CBesuch::Get ()->Fertig (m_nFrage & 0xFFFF, &nLage, &p, &n) : CBruecke::Get ()->FernFertig (m_nFrage, &nLage, &p, &n)))
		{
			const unsigned nNr = m_nFrage;
			m_nFrage = 0;
			const boolean bVorher = m_Einzug.schritt () != Einzug::Schritt::Ruhe;
			m_Einzug.antwort (nNr, nLage, p, n, t);
			if (bVorher && m_Einzug.schritt () == Einzug::Schritt::Ruhe && !*m_Einzug.meldung ()) CLogger::Get ()->Write (Von, LogNotice, "Ein Tafflyn ist in Tafflyns Welt eingezogen");
		}
		m_Einzug.tick (t);
		// Wer jetzt hier wohnt, steht nicht mehr als Tafflyn eines Geräts in der Liste
		const unsigned nUhr = plattform::uhrzeit ();
		for (unsigned i = 0; i < m_Einzug.anzahl (); i++) if (GeradeEingezogen (m_Einzug.eintraege ()[i].id, nUhr) && CBruecke::Get ()) CBruecke::Get ()->Ausgezogen (m_Einzug.eintraege ()[i].id, 4);
	}
}

const char *CEinzug::Bitte (u32 nTafflyn)
{
	if (!m_bBereit) return "Die Liste der Bewohner ist nicht lesbar.";
	if (!nTafflyn) return "Dieses Tafflyn kenne ich nicht.";
	if (!CBruecke::Get () || !CBruecke::Get ()->Offen ()) return "Die Funkbrücke ist gerade nicht verbunden.";
	if (!plattform::uhrzeit ()) return "Die Basis weiß noch nicht, wie spät es ist. Bitte gleich noch einmal.";
	if (m_nBitte || m_Einzug.schritt () != Einzug::Schritt::Ruhe) return "Es zieht gerade schon jemand ein.";
	m_nBitte = nTafflyn;
	return "";
}

const char *CEinzug::Klaere (u32 nKennung, boolean bAusgezogen)
{
	if (!m_bBereit || !nKennung) return "Hier ist nichts zu entscheiden.";
	m_bKlaerenWeg = bAusgezogen;
	m_nKlaeren = nKennung;
	return "";
}

boolean CEinzug::GeradeEingezogen (u32 nTafflyn, unsigned nUhr) const
{
	for (unsigned i = 0; i < m_Einzug.anzahl (); i++)
	{
		const EinzugEintrag &e = m_Einzug.eintraege ()[i];
		if (e.id == nTafflyn && e.lage == EinzugEintrag::Wohnt && nUhr >= e.seit && nUhr - e.seit < 3600) return TRUE;
	}
	return FALSE;
}

void CEinzug::Json (CString *pZiel)
{
	CString T;
	const Einzug::Schritt s = m_Einzug.schritt ();
	T.Format (",\"einzug\":{\"schritt\":%u,\"id\":%u,\"meldung\":", m_nBitte ? 1 : (unsigned) s, m_nBitte ? m_nBitte : s != Einzug::Schritt::Ruhe ? m_Einzug.wer () : 0);
	pZiel->Append (T);
	JsonText (pZiel, m_bBereit ? m_Einzug.meldung () : "Die Liste der Bewohner ist nicht lesbar.");
	pZiel->Append (",\"offen\":[");
	boolean bErster = TRUE;
	for (unsigned i = 0; i < m_Einzug.anzahl (); i++)
	{
		const EinzugEintrag &e = m_Einzug.eintraege ()[i];
		if (!m_Einzug.offen (e)) continue;
		T.Format ("%s{\"wer\":%u,\"id\":%u,\"name\":", bErster ? "" : ",", e.kennung, e.id);
		bErster = FALSE;
		pZiel->Append (T);
		JsonText (pZiel, e.name[0] ? e.name : "Tafflyn");
		pZiel->Append ("}");
	}
	pZiel->Append ("]}");
}

unsigned CEinzug::BewohnerJson (CString *pZiel, boolean bErster)
{
	unsigned n = 0;
	for (unsigned i = 0; i < m_Einzug.anzahl (); i++)
	{
		const EinzugEintrag &e = m_Einzug.eintraege ()[i];
		if (e.lage != EinzugEintrag::Wohnt) continue;
		CString T;
		T.Format ("%s{\"id\":%u,\"seit\":%u,\"erwachsen\":%u,\"her\":0,\"stufe\":%u,\"form\":%u,\"ton\":%u,\"satt\":%u,\"hell\":%u,\"anhang\":%u,\"beruf\":%u,\"lehrling\":%u,\"farbe\":true,\"da\":true,\"wohnt\":true,\"schlaeft\":false,\"tut\":\"\",\"bild\":\"",
			  bErster && !n ? "" : ",", e.kennung, e.seit, e.seit, e.stufe, e.form, e.ton, e.satt, e.hell, e.anhang, e.beruf, e.lehrling);
		n++;
		pZiel->Append (T);
		if (e.bildLen) BildText (pZiel, e.bild, e.bildLen);
		pZiel->Append ("\",\"name\":");
		JsonText (pZiel, e.name[0] ? e.name : "Tafflyn");
		pZiel->Append ("}");
	}
	return n;
}

// ---------------------------------------------------------------- IEinzugHaus
unsigned CEinzug::frage (uint32_t id, uint8_t was, const uint8_t *d, size_t n)
{
	m_nFrage = 0;
	boolean bApp = CBesuch::Get () && CBesuch::Get ()->Kennt (id);	// aus der App, sonst von einem Gerät
	for (unsigned i = 0; i < m_Einzug.anzahl () && !bApp; i++)	// nach einem Neustart meldet sich, wer schon ausgezogen ist, nicht mehr als Gast
		bApp = CBesuch::Get () && m_Einzug.eintraege ()[i].id == id && m_Einzug.eintraege ()[i].lage == EinzugEintrag::Abreise && m_Einzug.eintraege ()[i].vonApp;
	if (bApp)
	{
		if (const unsigned nNr = CBesuch::Get ()->Frage (id, was, d, n)) m_nFrage = nNr | ZurApp;
	}
	else if (CBruecke::Get ()) m_nFrage = CBruecke::Get ()->Fern (id, was, d, n);
	return m_nFrage;
}

static void Name (CString *pZiel, u32 nKennung) { pZiel->Format ("wesen/koffer/%08x", nKennung); }
bool CEinzug::legeKoffer (uint32_t kennung, const uint8_t *d, size_t n)
{
	CString N;
	Name (&N, kennung);
	return datenbank::Schreiben (N, d, n) && datenbank::Groesse (N) == (int) n;
}
bool CEinzug::loescheKoffer (uint32_t kennung)
{
	CString N;
	Name (&N, kennung);
	return datenbank::Loeschen (N);
}
bool CEinzug::merke (const EinzugEintrag *l, size_t n)
{
	const unsigned nGesamt = sizeof (TKopf) + n * sizeof *l;
	u8 *p = new u8[nGesamt];
	if (!p) return false;
	const TKopf k = {{'T', 'E', 'Z', '1'}, sizeof *l, 0};
	memcpy (p, &k, sizeof k);
	if (n) memcpy (p + sizeof k, l, n * sizeof *l);
	const boolean bGut = datenbank::Schreiben (LISTE, p, nGesamt);
	delete [] p;
	return bGut;
}
void CEinzug::aussehen (uint32_t id, EinzugEintrag &e) { if ((!CBesuch::Get () || !CBesuch::Get ()->Aussehen (id, &e)) && CBruecke::Get ()) CBruecke::Get ()->Aussehen (id, &e); }
uint32_t CEinzug::uhr () { return plattform::uhrzeit (); }
