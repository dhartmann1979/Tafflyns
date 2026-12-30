// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
#include "einzug.h"
#include "hinweise.h"
#include "besuch.h"
#include "bruecke.h"
#include "chronik.h"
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
	unsigned nRunde = 0, nChronik = 60;	// erst, wenn nach dem Start alles gelesen ist
	while (1)
	{
		CScheduler::Get ()->MsSleep (m_pKoffer ? 20 : 500);
		if (!m_bBereit) continue;
		Rueckweg (CTimer::Get ()->GetUptime ());
		if (m_pKoffer && ++nRunde % 25) continue;
		const unsigned t = CTimer::Get ()->GetUptime ();
		if (const u32 n = m_nKlaeren) m_nKlaeren = 0, m_Einzug.entscheide (n, m_bKlaerenWeg);
		if (!m_nBitte && t >= m_nWieder && plattform::uhrzeit () && m_Einzug.schritt () == Einzug::Schritt::Ruhe)
		{
			m_nBitte = CBruecke::Get () ? CBruecke::Get ()->MoechteAusziehen () : 0;
			if (!m_nBitte && CBesuch::Get ()) m_nBitte = CBesuch::Get ()->MoechteAusziehen ();
			if (m_nBitte) m_nWieder = t + 60;	// klappt es nicht, erst nach einer Pause noch einmal
			if (const char *p = m_nBitte ? Hindernis (m_nBitte) : ""; *p) m_pRueckMeldung = p, m_nBitte = 0;
			// Wer schon Ja gesagt hatte und wegen des Fehlers bis Tafflyns 1.17.1 dort weiterlebt, kommt jetzt nach
			for (unsigned i = 0; i < m_Einzug.anzahl () && !m_nBitte && t >= m_nDoppelt; i++)
			{
				const EinzugEintrag &e = m_Einzug.eintraege ()[i];
				if (!Doppelt (e) || *Hindernis (e.id)) continue;
				m_nBitte = e.id, m_nDoppelt = t + m_nPause;
				if (m_nPause < 6 * 3600) m_nPause *= 2;
			}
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
			if (bVorher && m_Einzug.schritt () == Einzug::Schritt::Ruhe && !*m_Einzug.meldung ()) CLogger::Get ()->Write (Von, LogNotice, "Ein Tafflyn ist in Tafflyns Welt eingezogen"), m_nDoppelt = 0, m_nPause = 600;
		}
		m_Einzug.tick (t);
		// Wer jetzt hier wohnt, steht nicht mehr als Tafflyn eines Geräts in der Liste
		const unsigned nUhr = plattform::uhrzeit ();
		for (unsigned i = 0; i < m_Einzug.anzahl (); i++) if (GeradeEingezogen (m_Einzug.eintraege ()[i].id, nUhr) && CBruecke::Get ()) CBruecke::Get ()->Ausgezogen (m_Einzug.eintraege ()[i].id, 4);
		if (t >= nChronik) nChronik = t + 60, chronik::Runde ();
	}
}

// ---------------------------------------------------------------- Rückweg auf ein leeres Gerät oder in die App
void CEinzug::KofferWeg (void)
{
	delete [] m_pKoffer;
	m_pKoffer = 0, m_nKoffer = 0, m_nBitten = 0, m_nAngebot = 0;
}
void CEinzug::Rueckweg (unsigned nJetzt)
{
	if (const u32 n = m_nZurueck)
	{
		const char *p = m_Einzug.zurueck (n);
		m_pRueckMeldung = p, m_nZurueck = 0;
	}
	if (const u32 n = m_nBleibt) m_pRueckMeldung = m_Einzug.bleibtDoch (n), m_nBleibt = 0;
	const EinzugEintrag *e = m_Einzug.rueckweg ();
	if (m_pKoffer && (!e || e->kennung != m_Angebot.kennung)) KofferWeg ();
	if (e && !m_pKoffer)		// auch nach einem Neustart
	{
		CString N;
		N.Format ("wesen/koffer/%08x", e->kennung);
		const int n = datenbank::Groesse (N);
		u8 *p = n > 0 && n <= (int) besuch::kKofferMax ? new u8[n] : 0;
		if (!p || datenbank::Lesen (N, p, n) != (unsigned) n || !rueckwegAus (*e, p, n, m_Angebot))
		{
			delete [] p;
			m_pRueckMeldung = "Sein Koffer ist gerade nicht lesbar. Es bleibt in Tafflyns Welt.";
			if (*m_Einzug.bleibtDoch (e->kennung)) CScheduler::Get ()->MsSleep (2000);	// der Koffer ging schon hinaus, das klärt der Mensch
			return;
		}
		m_pKoffer = p, m_nKoffer = n;
	}
	// Bitten in der Reihenfolge, in der sie kamen. Dazwischen darf das Speichern dauern
	for (unsigned k = 0; k < m_nBitten; k++)
	{
		const TBitte B = m_Bitte[k];
		CBesuch *pBesuch = CBesuch::Get ();
		if (B.nWas == 17)
		{
			const EinzugEintrag *w = m_Einzug.rueckweg ();
			const boolean bDran = w && w->kennung == B.nKennung;
			if (bDran && m_Einzug.angekommen (B.nKennung, B.nWert))
			{
				CLogger::Get ()->Write (Von, LogNotice, "Ein Tafflyn ist aus Tafflyns Welt zurückgezogen");
				KofferWeg ();
			}
			else if (bDran) continue;
			if (B.bApp && pBesuch) pBesuch->Antworte (B.Frage, B.IP, B.nPort, (const u8 *) "ja", 2, 0);	// auch wenn die erste Antwort verloren ging
			break;
		}
		if (!m_pKoffer || B.nKennung != m_Angebot.kennung || B.nWert >= m_nKoffer) continue;
		const unsigned nBis = B.nWert + B.n;
		if (!m_Einzug.gib (B.nKennung, B.nAn, nBis, m_nKoffer, nJetzt)) continue;
		for (unsigned i = B.nWert; i < nBis && i < m_nKoffer;)
			if (B.bApp)
			{
				if (pBesuch) pBesuch->Antworte (B.Frage, B.IP, B.nPort, m_pKoffer, m_nKoffer, i);
				i += besuch::kStueck;
			}
			else
			{
				const unsigned l = m_nKoffer - i < draht::kKofferStueck ? m_nKoffer - i : draht::kKofferStueck;
				if (CBruecke::Get ()) CBruecke::Get ()->Koffer (m_Angebot.kennung, i, m_Angebot.fassung, m_pKoffer + i, l);
				i += l;
			}
	}
	m_nBitten = 0;
	CBruecke *pB = CBruecke::Get ();
	if (!pB || !pB->Offen ()) { m_bLeer = FALSE, m_nAngebot = 0; return; }
	const u32 nAn = m_Einzug.vergeben (nJetzt);
	if (m_pKoffer)
	{
		if (m_nAngebot && nJetzt - m_nAngebot < 5 && nAn == m_Angebot.an) return;
		m_Angebot.an = nAn, m_nAngebot = nJetzt, m_bLeer = FALSE;
		pB->Rueckweg (&m_Angebot);
	}
	else if (!m_bLeer) pB->Rueckweg (0), m_bLeer = TRUE;	// ging das verloren, vergisst die Brücke es nach zwanzig Sekunden
}
void CEinzug::KofferBitte (u32 nKennung, u32 nAn, u32 nStelle, unsigned n, const CIPAddress *pIP, u16 nPort, const besuch::Frage *pFrage)
{
	if (!m_pKoffer || nKennung != m_Angebot.kennung || !nAn || !n || n > 16 * draht::kKofferStueck || m_nBitten == sizeof m_Bitte / sizeof m_Bitte[0]) return;
	TBitte &B = m_Bitte[m_nBitten++];
	B.nWas = 7, B.nKennung = nKennung, B.nAn = nAn, B.nWert = nStelle, B.n = n, B.bApp = pIP != 0;
	if (pIP) B.IP = *pIP, B.nPort = nPort, B.Frage = *pFrage;
}
void CEinzug::Angekommen (u32 nKennung, u32 nAn, u32 nFassung, const CIPAddress *pIP, u16 nPort, const besuch::Frage *pFrage)
{
	if (!m_bBereit || m_nBitten == sizeof m_Bitte / sizeof m_Bitte[0]) return;
	TBitte &B = m_Bitte[m_nBitten++];
	B.nWas = 17, B.nKennung = nKennung, B.nAn = nAn, B.nWert = nFassung, B.n = 0, B.bApp = pIP != 0;
	if (pIP) B.IP = *pIP, B.nPort = nPort, B.Frage = *pFrage;
}
boolean CEinzug::Angebot (draht::Rueckweg *r, u32 nFuer)
{
	if (!m_pKoffer) return FALSE;
	const u32 nAn = m_Einzug.vergeben (CTimer::Get ()->GetUptime ());
	if (nAn && nAn != nFuer) return FALSE;
	*r = m_Angebot;
	return TRUE;
}
const char *CEinzug::Zurueck (u32 nKennung)
{
	if (!m_bBereit) return "Die Liste der Bewohner ist nicht lesbar.";
	for (unsigned i = 0; i < m_Einzug.anzahl (); i++)
		if (m_Einzug.eintraege ()[i].kennung == nKennung && m_Einzug.eintraege ()[i].lage == EinzugEintrag::Wohnt)
		{
			if (m_nZurueck || m_Einzug.rueckweg ()) return "Es packt schon ein anderes Tafflyn den Koffer.";
			m_pRueckMeldung = "";
			m_nZurueck = nKennung;
			return "";
		}
	return "Es wohnt nicht in Tafflyns Welt.";
}
const char *CEinzug::BleibtDoch (u32 nKennung)
{
	const EinzugEintrag *e = m_Einzug.rueckweg ();
	if (!e || e->kennung != nKennung) return "Hier ist nichts zu entscheiden.";
	if (e->gefragt) return "Sein Koffer ist schon auf dem Weg. Sieh bitte dort nach, ob es angekommen ist.";
	m_nBleibt = nKennung;
	return "";
}

const char *CEinzug::Hindernis (u32 nTafflyn) const
{
	if (CBesuch::Get () && CBesuch::Get ()->Kennt (nTafflyn)) return "";	// in der App gab es den Fehler nie
	const u32 v = CBruecke::Get () ? CBruecke::Get ()->Fassung (nTafflyn) : 0;
	if (!v) return "Sein Gerät hat sich noch nicht richtig gemeldet. Bitte in einer Minute noch einmal.";
	return v < kAbreiseAb ? "Sein Gerät braucht zuerst Tafflyns 1.17.2 oder neuer, sonst lebt es danach doppelt." : "";
}
boolean CEinzug::Doppelt (const EinzugEintrag &e) const
{
	const unsigned nUhr = plattform::uhrzeit ();	// nach dem Einzug funkt das Gerät noch kurz weiter
	return e.lage == EinzugEintrag::Wohnt && nUhr > e.seit + 180 && CBruecke::Get () && CBruecke::Get ()->Hoert (e.id);
}

const char *CEinzug::Bitte (u32 nTafflyn)
{
	if (!m_bBereit) return "Die Liste der Bewohner ist nicht lesbar.";
	if (!nTafflyn) return "Dieses Tafflyn kenne ich nicht.";
	if (!CBruecke::Get () || !CBruecke::Get ()->Offen ()) return "Die Funkbrücke ist gerade nicht verbunden.";
	if (!plattform::uhrzeit ()) return "Die Basis weiß noch nicht, wie spät es ist. Bitte gleich noch einmal.";
	if (m_nBitte || m_Einzug.schritt () != Einzug::Schritt::Ruhe) return "Es zieht gerade schon jemand ein.";
	if (const char *p = Hindernis (nTafflyn); *p) return p;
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
	pZiel->Append ("],\"doppelt\":[");	// alt: Das Gerät braucht erst ein Update, sonst holt die Basis es von selbst nach
	bErster = TRUE;
	for (unsigned i = 0; i < m_Einzug.anzahl (); i++)
	{
		const EinzugEintrag &e = m_Einzug.eintraege ()[i];
		if (!Doppelt (e)) continue;
		const u32 v = CBruecke::Get ()->Fassung (e.id);
		if (m_nPause > 600 && !(v && v < kAbreiseAb)) continue;	// schon versucht, dann steht der Grund in der Meldung
		T.Format ("%s{\"id\":%u,\"alt\":%s,\"name\":", bErster ? "" : ",", e.id, v && v < kAbreiseAb ? "true" : "false");
		bErster = FALSE;
		pZiel->Append (T);
		JsonText (pZiel, e.name[0] ? e.name : "Tafflyn");
		pZiel->Append ("}");
	}
	pZiel->Append ("]");
	if (const EinzugEintrag *e = m_Einzug.rueckweg ())
	{
		const unsigned t = CTimer::Get ()->GetUptime ();
		// lage 0 wartet, 1 zieht gerade um, 2 niemand weiß, ob es ankam
		T.Format (",\"rueck\":{\"wer\":%u,\"lage\":%u,\"name\":", e->kennung, m_Einzug.ungewiss (*e, t) ? 2 : m_Einzug.vergeben (t) ? 1 : 0);
		pZiel->Append (T);
		JsonText (pZiel, e->name[0] ? e->name : "Tafflyn");
		pZiel->Append ("}");
	}
	pZiel->Append (",\"rueckmeldung\":");
	JsonText (pZiel, m_pRueckMeldung);
	pZiel->Append ("}");
}

void CEinzug::Hinweise (void) const
{
	for (unsigned i = 0; i < m_Einzug.anzahl (); i++)
	{
		const EinzugEintrag &e = m_Einzug.eintraege ()[i];
		if (m_Einzug.offen (e)) hinweise::Anfrage (e.name[0] ? e.name : "Tafflyn", "Ist %s ausgezogen?", "Sieh am Gerät nach und antworte auf der Startseite");
	}
}
unsigned CEinzug::BewohnerJson (CString *pZiel, boolean bErster)
{
	unsigned n = 0;
	for (unsigned i = 0; i < m_Einzug.anzahl (); i++)
	{
		const EinzugEintrag &e = m_Einzug.eintraege ()[i];
		if (e.lage != EinzugEintrag::Wohnt && e.lage != EinzugEintrag::Rueckweg) continue;
		CString T;
		T.Format ("%s{\"id\":%u,\"geraet\":%u,\"seit\":%u,\"erwachsen\":%u,\"her\":0,\"stufe\":%u,\"form\":%u,\"ton\":%u,\"satt\":%u,\"hell\":%u,\"anhang\":%u,\"beruf\":%u,\"lehrling\":%u,\"farbe\":true,\"da\":true,\"wohnt\":true,\"schlaeft\":false,\"tut\":\"\",\"bild\":\"",
			  bErster && !n ? "" : ",", e.kennung, e.id, e.seit, e.seit, e.stufe, e.form, e.ton, e.satt, e.hell, e.anhang, e.beruf, e.lehrling);
		n++;
		pZiel->Append (T);
		if (e.bildLen) BildText (pZiel, e.bild, e.bildLen);
		pZiel->Append ("\",\"name\":");
		JsonText (pZiel, e.name[0] ? e.name : "Tafflyn");
		pZiel->Append ("}");
	}
	return n;
}

unsigned CEinzug::Wer (ChronikWer *pZiel, unsigned nMax) const
{
	unsigned n = 0;
	for (unsigned i = 0; i < m_Einzug.anzahl () && n < nMax; i++)
	{
		const EinzugEintrag &e = m_Einzug.eintraege ()[i];
		if (e.lage != EinzugEintrag::Wohnt && e.lage != EinzugEintrag::Rueckweg) continue;
		ChronikWer &w = pZiel[n++];
		w = ChronikWer ();
		w.id = e.id, w.kennung = e.kennung, w.stufe = e.stufe, w.beruf = e.beruf;
		strcpy (w.name, e.name);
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
	// Ein Bewohner, der auf dem Gerät weiterlebte, bringt einen neueren Koffer. Der bisherige bleibt daneben liegen
	for (unsigned i = 0; i < m_Einzug.anzahl (); i++)
	{
		if (m_Einzug.eintraege ()[i].kennung != kennung || m_Einzug.eintraege ()[i].lage != EinzugEintrag::Wohnt) continue;
		const int nAlt = datenbank::Groesse (N);
		u8 *p = nAlt > 0 ? new u8[nAlt] : 0;
		CString A;
		A.Format ("%s-vorher", (const char *) N);
		const boolean bGut = nAlt <= 0 || (p && datenbank::Lesen (N, p, nAlt) == (unsigned) nAlt && datenbank::Schreiben (A, p, nAlt));
		delete [] p;
		if (!bGut) return false;
	}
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
