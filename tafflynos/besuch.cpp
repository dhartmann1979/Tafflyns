// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
#include "besuch.h"
#include "hinweise.h"
#include "bruecke.h"
#include "einzug.h"
#include "moduldienst.h"
#include "stammbaum.h"
#include "zuhoeren.h"
#include "zustand.h"
#include <circle/logger.h>
#include <circle/net/in.h>
#include <circle/netdevice.h>
#include <circle/timer.h>
#include <circle/util.h>

namespace b = tafflyn::besuch;
CBesuch *CBesuch::s_pIch = 0;
static const char Von[] = "besuch";

void CBesuch::Run (void)
{
	m_pSocket = new CSocket (m_pNetz, IPPROTO_UDP);
	if (m_pSocket->Bind (b::kPort) < 0 || m_pSocket->SetOptionBroadcast (TRUE) < 0) { CLogger::Get ()->Write (Von, LogError, "Anschluss belegt"); return; }
	m_pSocket->SetOptionReceiveTimeout (2000000);
	ZufallsBytes (m_Geheim, sizeof m_Geheim);
	static u8 p[FRAME_BUFFER_SIZE];
	while (1)
	{
		CIPAddress IP;
		u16 nPort = 0;
		const int n = m_pSocket->ReceiveFrom (p, sizeof p, 0, &IP, &nPort);
		if (n > 0) Empfangen (p, n, IP, nPort);
		const unsigned t = CTimer::Get ()->GetUptime ();
		for (unsigned i = 0; i < m_nGaeste;)
			if (t > m_Gast[i].nZuletzt + Frist) { CLogger::Get ()->Write (Von, LogNotice, "Ein Tafflyn ist wieder weg"); m_Gast[i] = m_Gast[--m_nGaeste]; }
			else i++;
		PflegeTakt ();
		if (m_nGaeste && t >= m_nHimmel) m_nHimmel = t + 30, Himmel ();
	}
}

void CBesuch::Himmel (void)
{
	u8 h[tafflyn::Himmel::kBytes], z[b::kKopf + b::kHimmelPaket];
	if (!CModulDienst::Get () || !CModulDienst::Get ()->Himmel (h)) return;
	b::kopf (z, b::Art::Funk);
	const u32 nID = 0x54484D4C;	// steht für die Basis, kein Tafflyn. Die Laufnummer beginnt mit der Uhrzeit, sonst gälte sie nach einem Neustart als schon gehört
	const u32 nUhr = CTimer::Get ()->GetUniversalTime ();
	if (!m_nHimmelNr) m_nHimmelNr = nUhr / 30;
	const unsigned n = b::kKopf + b::baueHimmel (z + b::kKopf, h, nID, m_nHimmelNr++ & 0xFFFF, nUhr);
	for (unsigned i = 0; i < m_nGaeste; i++)
	{
		boolean bSchon = FALSE;
		for (unsigned k = 0; k < i && !bSchon; k++) bSchon = m_Gast[k].IP == m_Gast[i].IP && m_Gast[k].nPort == m_Gast[i].nPort;
		if (!bSchon) m_pSocket->SendTo (z, n, MSG_DONTWAIT, m_Gast[i].IP, m_Gast[i].nPort);
	}
}

// So heißt eine App beim Rückweg. Geräte haben ihre Kennung im Funk, gleich sein kann das nur durch großen Zufall
static u32 AppNr (const CIPAddress &rIP)
{
	u32 h = 2166136261u;
	for (unsigned i = 0; i < rIP.GetSize (); i++) h = (h ^ rIP.Get ()[i]) * 16777619u;
	return h | 1;
}

void CBesuch::Empfangen (u8 *p, unsigned n, const CIPAddress &rVon, u16 nPort)
{
	b::Art a;
	if (!b::lies (p, n, a)) return;
	const unsigned t = CTimer::Get ()->GetUptime ();
	if (a == b::Art::Suche)
	{
		TApp *x = &m_App[0];
		for (TApp &y : m_App) if (y.nPort == nPort && y.IP == rVon) { x = &y; break; } else if (y.nZuletzt < x->nZuletzt) x = &y;
		x->IP = rVon, x->nPort = nPort, x->nZuletzt = t;
		static const char Name[] = "TafflynOS";
		u8 z[b::kKopf + sizeof Name];
		b::kopf (z, b::Art::Hier);
		memcpy (z + b::kKopf, Name, sizeof Name - 1);
		m_pSocket->SendTo (z, b::kKopf + sizeof Name - 1, MSG_DONTWAIT, rVon, nPort);
		if (!CEinzug::Get ()) return;
		u8 a[b::kMax];
		tafflyn::draht::Rueckweg r;
		if (CEinzug::Get ()->Angebot (&r, AppNr (rVon))) m_pSocket->SendTo (a, b::baueRueckweg (a, r), MSG_DONTWAIT, rVon, nPort);
		if (!CEinzug::Get ()->Bietet ()) return;
		m_pSocket->SendTo (a, b::baueAngebot (a), MSG_DONTWAIT, rVon, nPort);
		return;
	}
	if (a == b::Art::Gast)
	{
		static b::Gast G;
		if (!b::liesGast (p, n, G)) return;
		unsigned i = 0;
		while (i < m_nGaeste && m_Gast[i].g.id != G.id) i++;
		if (i == m_nGaeste)
		{
			if (i == Hoechstens) return;
			CLogger::Get ()->Write (Von, LogNotice, "Ein Tafflyn ist zu Besuch");
			m_nGaeste++, m_Gast[i].nSekunde = m_Gast[i].nPakete = 0;
		}
		TGast &x = m_Gast[i];
		stammbaum::Gesehen (G.name, G.stufe, G.bild, G.bildLen);
		x.g = G, x.IP = rVon, x.nPort = nPort, x.nZuletzt = t, x.nAb = CTimer::GetClockTicks64 ();
		return;
	}
	if (a == b::Art::Weg && n == b::kKopf + 4)
	{
		const u32 nID = p[4] | p[5] << 8 | p[6] << 16 | (u32) p[7] << 24;
		for (unsigned i = 0; i < m_nGaeste; i++) if (m_Gast[i].g.id == nID && m_Gast[i].IP == rVon) { m_Gast[i] = m_Gast[--m_nGaeste]; break; }
		return;
	}
	if (a == b::Art::Ahnen)
	{
		// Die Stücke kommen der Reihe nach. Fehlt eines, klappt es eine Minute später
		static char Text[b::kAhnenMax + 1];
		static u32 nVon;
		static unsigned nDa;
		b::AhnenTeil T;
		if (!b::liesAhnen (p, n, T)) return;
		boolean bGast = FALSE;
		for (unsigned i = 0; i < m_nGaeste; i++) if (m_Gast[i].g.id == T.id && m_Gast[i].IP == rVon) bGast = TRUE;
		if (!T.ab) nVon = T.id, nDa = 0;
		if (!bGast || nVon != T.id || nDa != T.ab) return;
		memcpy (Text + nDa, T.text, T.n), Text[nDa += T.n] = 0;
		if (nDa == T.gesamt) stammbaum::Merken (Text, nDa), nVon = 0;
		return;
	}
	if (a == b::Art::Antwort)
	{
		bool bWeiter = false;
		if (m_nZugPort == nPort && m_ZugIP == rVon && m_Holer.nimm (p, n, bWeiter)) m_nZugSeit = t;
		if (bWeiter) Bitte ();
		if (m_nPflegePort != nPort || !(m_PflegeIP == rVon) || !m_Pflege.nimm (p, n, bWeiter)) return;
		if (TAuftrag *A = Dran (); A && A->bLaeuft)
		{
			A->nSeit = CTimer::GetClockTicks64 ();
			if (bWeiter) PflegeFrage (*A, FALSE);
		}
		PflegeTakt ();
		return;
	}
	if (a == b::Art::Frage)	// eine App holt ein Tafflyn aus der Welt zurück
	{
		b::Frage f;
		tafflyn::draht::Rueckweg r;
		if (!CEinzug::Get () || !b::liesFrage (p, n, f)) return;
		// Ein anderer als der, der den Koffer bekommt, tauscht hier nicht den Schlüssel aus. Ist es schon gestrichen, fehlt ihm vielleicht nur die Antwort
		if (f.was != 17 && (!CEinzug::Get ()->Angebot (&r, AppNr (rVon)) || r.kennung != f.id)) return;
		u8 z[32];
		ZufallsBytes (z, sizeof z);
		if (!m_Geber.nimm (p, f, z)) return;
		if (f.was == 7) CEinzug::Get ()->KofferBitte (f.id, AppNr (rVon), f.ab, b::kSchub * b::kStueck, &rVon, nPort, &f);
		else if (f.l == 4) CEinzug::Get ()->Angekommen (f.id, AppNr (rVon), f.daten[0] | f.daten[1] << 8 | f.daten[2] << 16 | (u32) f.daten[3] << 24, &rVon, nPort, &f);
		return;
	}
	if (a != b::Art::Funk || !b::darf (p + b::kKopf, n - b::kKopf)) return;
	u8 *q = p + b::kKopf;
	const unsigned l = n - b::kKopf;
	for (unsigned i = 0; i < m_nGaeste; i++)	// nur für Tafflyns, die von dort auch gemeldet sind
	{
		TGast &x = m_Gast[i];
		if (x.g.id != b::absender (q) || x.IP != rVon) continue;
		if (x.nSekunde != t) x.nSekunde = t, x.nPakete = 0;
		if (++x.nPakete > 40) return;
		CBruecke *pB = CBruecke::Get ();
		const char *pGruppe = pB ? pB->Gruppe () : "";
		if (!b::umschreiben (q, l, pGruppe, pGruppe) && !b::umschreiben (q, l, "", pGruppe)) return;
		zuhoeren::Hoere (q, l);
		if (pB && pB->Offen ()) pB->Funk (q, l);
		Weiter (q, l, pGruppe, &rVon, nPort);
		return;
	}
}

// ---------------------------------------------------------------- Auszug aus der App
void CBesuch::Bitte (void)
{
	u8 z[b::kMax];
	const unsigned n = m_Holer.frage (z);
	if (m_pSocket) m_pSocket->SendTo (z, n, MSG_DONTWAIT, m_ZugIP, m_nZugPort);
}
void CBesuch::Antworte (const b::Frage &f, const CIPAddress &rIP, u16 nPort, const u8 *p, unsigned nGesamt, u32 nAb)
{
	u8 z[b::kMax];
	const unsigned n = m_Geber.antwort (z, f, 1, p, nGesamt, nAb);
	if (n && m_pSocket) m_pSocket->SendTo (z, n, MSG_DONTWAIT, rIP, nPort);
}
u32 CBesuch::MoechteAusziehen (void) const
{
	for (unsigned i = 0; i < m_nGaeste; i++) if (m_Gast[i].g.merkmal & 4) return m_Gast[i].g.id;
	return 0;
}
boolean CBesuch::Kennt (u32 nTafflyn) const
{
	for (unsigned i = 0; i < m_nGaeste; i++) if (m_Gast[i].g.id == nTafflyn && m_Gast[i].g.merkmal & 4) return TRUE;
	return m_nZugPort && m_Holer.id () == nTafflyn;
}
unsigned CBesuch::Frage (u32 nTafflyn, u8 nWas, const u8 *d, unsigned n)
{
	if (!Kennt (nTafflyn))
	{
		const unsigned t = CTimer::Get ()->GetUptime ();
		const TApp *x = 0;
		for (unsigned i = 1; i <= 4 && !x; i++) if (const TApp &y = m_App[(m_nZugNr + i) % 4]; y.nPort && t - y.nZuletzt < Frist) x = &y;
		if (!x) return 0;
		m_ZugIP = x->IP, m_nZugPort = x->nPort;
	}
	else for (unsigned i = 0; i < m_nGaeste; i++) if (m_Gast[i].g.id == nTafflyn) m_ZugIP = m_Gast[i].IP, m_nZugPort = m_Gast[i].nPort;
	if (!(++m_nZugNr & 0xFFFF)) m_nZugNr++;
	m_nZugSeit = CTimer::Get ()->GetUptime ();
	m_Holer.beginne (nTafflyn, m_nZugNr & 0xFFFF, nWas, d, n, m_Geheim);
	Bitte ();
	return m_nZugNr & 0xFFFF;
}
boolean CBesuch::Fertig (unsigned nNr, u8 *pLage, const u8 **ppDaten, unsigned *pn)
{
	*pLage = 3, *ppDaten = 0, *pn = 0;
	if (m_Holer.nr () != nNr) return TRUE;
	if (m_Holer.fertig ()) { *pLage = m_Holer.lage (), *ppDaten = m_Holer.daten (), *pn = m_Holer.laenge (); if (*pLage != 1) m_nZugPort = 0; return TRUE; }
	if (CTimer::Get ()->GetUptime () - m_nZugSeit > 30) return m_nZugPort = 0, TRUE;	// vielleicht weiß es eine andere App
	Bitte ();	// gefragt wird alle halbe Sekunde: Ein Stück ging unterwegs verloren
	return FALSE;
}
boolean CBesuch::Aussehen (u32 nTafflyn, tafflyn::EinzugEintrag *e) const
{
	for (unsigned i = 0; i < m_nGaeste; i++)
	{
		const b::Gast &g = m_Gast[i].g;
		if (g.id != nTafflyn || !Kennt (nTafflyn)) continue;
		e->vonApp = 1, e->ton = g.ton, e->satt = g.satt, e->hell = g.hell, e->anhang = g.anhang, e->beruf = g.beruf, e->lehrling = g.lehrling;
		if ((e->bildLen = g.bildLen)) memcpy (e->bild, g.bild, g.bildLen);
		return TRUE;
	}
	return FALSE;
}

// ---------------------------------------------------------------- Pflegen
int CBesuch::GastMit (u32 nTafflyn, u8 nMerkmal) const
{
	for (unsigned i = 0; i < m_nGaeste; i++) if (m_Gast[i].g.id == nTafflyn && m_Gast[i].g.merkmal & nMerkmal) return i;
	return -1;
}
CBesuch::TAuftrag *CBesuch::Dran (void)
{
	TAuftrag *A = 0;
	for (TAuftrag &a : m_Auftrag) if (a.nNr && !a.bFertig && (!A || a.nNr < A->nNr)) A = &a;
	return A;
}
void CBesuch::PflegeEnde (TAuftrag &A, u8 nLage, const void *p, unsigned n)
{
	if (n && (A.p = new char[n + 1])) memcpy (A.p, p, n), A.p[A.n = n] = 0;
	A.nLage = nLage, A.bFertig = TRUE;
}
void CBesuch::PflegeFrage (TAuftrag &A, boolean bNeu)
{
	if (bNeu)
	{
		m_nPflegeNr = b::kPflegeNr | ((m_nPflegeNr + 1) & 0x7FFF);
		if (A.bGruss) m_Pflege.beginne (A.nID, m_nPflegeNr, b::kGruss, 0, 0, m_Geheim);
		else m_Pflege.beginne (A.nID, m_nPflegeNr, A.nWas, A.d, A.nLaenge, m_Geheim);
	}
	u8 z[b::kMax];
	A.nGefragt = CTimer::GetClockTicks64 ();
	if (m_pSocket) m_pSocket->SendTo (z, m_Pflege.frage (z), MSG_DONTWAIT, m_PflegeIP, m_nPflegePort);
}
void CBesuch::PflegeTakt (void)
{
	while (TAuftrag *A = Dran ())
	{
		const u64 t = CTimer::GetClockTicks64 ();
		if (!A->bLaeuft)
		{
			const int i = GastMit (A->nID, b::kPflegbar);
			if (i < 0) { PflegeEnde (*A, 3, 0, 0); continue; }
			m_PflegeIP = m_Gast[i].IP, m_nPflegePort = m_Gast[i].nPort;
			A->bLaeuft = A->bGruss = TRUE, A->nSeit = t;
			PflegeFrage (*A, TRUE);
			return;
		}
		if (m_Pflege.fertig ())
		{
			if (!A->bGruss) { PflegeEnde (*A, m_Pflege.lage (), m_Pflege.daten (), m_Pflege.laenge ()); continue; }
			A->bGruss = FALSE, A->nSeit = t;
			PflegeFrage (*A, TRUE);
			return;
		}
		if (t - A->nSeit > 12000000) { PflegeEnde (*A, A->bGruss || A->nWas != b::kTun ? 3 : 5, 0, 0); continue; }	// 5: Vielleicht hat es noch geklappt
		if (t - A->nGefragt > 900000) PflegeFrage (*A, FALSE);	// ein Stück ging unterwegs verloren
		return;
	}
}
unsigned CBesuch::Pflege (u32 nTafflyn, u8 nWas, const void *pAngaben, unsigned n)
{
	if ((nWas != b::kZustand && nWas != b::kTun) || n > AngabenMax) return 0;
	TAuftrag *A = 0;					// der älteste, der fertig ist
	for (TAuftrag &a : m_Auftrag) if ((!a.nNr || a.bFertig) && (!A || a.nNr < A->nNr)) A = &a;
	if (!A) return 0;
	delete [] A->p;
	*A = {};
	A->nID = nTafflyn, A->nNr = PflegeAb + ++m_nAuftrag, A->nWas = nWas, A->nLaenge = n;
	memcpy (A->d, pAngaben, n);
	const unsigned nNr = A->nNr;
	PflegeTakt ();
	return nNr;
}
void CBesuch::PflegeJson (unsigned nNr, CString *pZiel)
{
	PflegeTakt ();
	for (const TAuftrag &A : m_Auftrag)
	{
		if (!nNr || A.nNr != nNr) continue;
		CString T;
		T.Format ("{\"lage\":%u,\"fertig\":%s,\"da\":%u,\"antwort\":", (unsigned) A.nLage, A.bFertig ? "true" : "false", A.n);
		pZiel->Append (T);
		if (A.bFertig && A.nLage == 1 && A.nWas == b::kZustand && A.n && *A.p == '{') pZiel->Append (A.p);	// schon JSON
		else JsonText (pZiel, A.bFertig && A.p ? A.p : "");
		pZiel->Append ("}");
		return;
	}
	pZiel->Append ("{\"lage\":4,\"fertig\":true,\"da\":0,\"antwort\":\"\"}");
}

// Die App spricht in der öffentlichen Gruppe. Hat die Funkbrücke eine eigene, schreibt die Basis um
void CBesuch::Weiter (const u8 *p, unsigned n, const char *pGruppe, const CIPAddress *pAusser, u16 nAusser)
{
	u8 z[b::kKopf + 250];
	boolean bFertig = FALSE;
	for (unsigned i = 0; i < m_nGaeste; i++)
	{
		const TGast &x = m_Gast[i];
		boolean bSchon = pAusser && x.IP == *pAusser && x.nPort == nAusser;
		for (unsigned k = 0; k < i && !bSchon; k++) bSchon = m_Gast[k].IP == x.IP && m_Gast[k].nPort == x.nPort;	// eine App, mehrere Tafflyns
		if (bSchon) continue;
		if (!bFertig)
		{
			b::kopf (z, b::Art::Funk);
			memcpy (z + b::kKopf, p, n);
			if (!b::umschreiben (z + b::kKopf, n, pGruppe, "")) return;
			bFertig = TRUE;
		}
		m_pSocket->SendTo (z, b::kKopf + n, MSG_DONTWAIT, x.IP, x.nPort);
	}
}
void CBesuch::Funk (const u8 *p, unsigned n)
{
	if (m_nGaeste && b::darf (p, n)) Weiter (p, n, CBruecke::Get ()->Gruppe (), 0, 0);
}

static void Hex (CString *pZiel, const u8 *p, unsigned n)
{
	char h[129] = "";
	for (unsigned i = 0; i < n; i++) h[2 * i] = "0123456789abcdef"[p[i] >> 4], h[2 * i + 1] = "0123456789abcdef"[p[i] & 15], h[2 * i + 2] = 0;
	pZiel->Append (h);
}
void CBesuch::Hinweise (void) const
{
	for (unsigned i = 0; i < m_nGaeste; i++) if (m_Gast[i].g.akku <= 5 && !(m_Gast[i].g.merkmal & 2)) hinweise::AkkuLeer (m_Gast[i].g.name, m_Gast[i].g.akku);
}
void CBesuch::NachbarnJson (CString *pZiel, boolean bErster)
{
	CString T;
	for (unsigned i = 0; i < m_nGaeste; i++)
	{
		const b::Gast &g = m_Gast[i].g;
		const unsigned nHer = (CTimer::GetClockTicks64 () - m_Gast[i].nAb) / 1000;
		pZiel->Append (bErster ? "{\"besuch\":" : ",{\"besuch\":");
		bErster = FALSE;
		JsonText (pZiel, g.wo[0] ? g.wo : "Tafflyns-App");
		if (g.merkmal & b::kPflegbar) pZiel->Append (",\"pflege\":true");
		if (g.merkmal & b::kDunkel) pZiel->Append (",\"dunkel\":true");
		T.Format (",\"rssi\":0,\"her\":%u,\"akku\":%d,\"schlaeft\":%s,\"laedt\":%s,\"art\":%u,\"id\":%u,\"tutms\":%u,\"name\":", nHer / 1000, g.akku > 100 ? -1 : (int) g.akku,
			  g.merkmal & 1 ? "true" : "false", g.merkmal & 2 ? "true" : "false", (unsigned) g.art, (unsigned) g.id, (unsigned) (g.tutSeit % 1000000) * 1000 + nHer);
		pZiel->Append (T);
		JsonText (pZiel, g.name);
		pZiel->Append (",\"tut\":");
		JsonText (pZiel, g.tut);
		pZiel->Append (",\"gedanke\":");
		JsonText (pZiel, g.gedanke);
		if (g.regungNr)
		{
			T.Format (",\"regungnr\":%u,\"regungms\":%u,\"regung\":", (unsigned) g.regungNr, g.regungVor * 100u + nHer);
			pZiel->Append (T);
			JsonText (pZiel, g.regung);
		}
		pZiel->Append (",\"bild\":\"");
		Hex (pZiel, g.bild, g.bildLen);
		pZiel->Append ("\"}");
	}
}
void CBesuch::BewohnerJson (CString *pZiel, boolean bErster)
{
	CString T;
	for (unsigned i = 0; i < m_nGaeste; i++)
	{
		const b::Gast &g = m_Gast[i].g;
		T.Format ("%s{\"id\":%u,\"seit\":0,\"erwachsen\":0,\"her\":0,\"stufe\":%u,\"form\":%u,\"ton\":%u,\"satt\":%u,\"hell\":%u,\"anhang\":%u,\"beruf\":%u,\"lehrling\":%u,\"farbe\":true,\"da\":true,\"schlaeft\":%s,\"bild\":\"",
			  bErster ? "" : ",", (unsigned) g.id, (unsigned) g.stufe, (unsigned) g.form, (unsigned) g.ton, (unsigned) g.satt, (unsigned) g.hell, (unsigned) g.anhang, (unsigned) g.beruf, (unsigned) g.lehrling, g.merkmal & 1 ? "true" : "false");
		bErster = FALSE;
		pZiel->Append (T);
		Hex (pZiel, g.bild, g.bildLen);
		pZiel->Append ("\",\"name\":");
		JsonText (pZiel, g.name[0] ? g.name : "Tafflyn");
		pZiel->Append (",\"tut\":");
		JsonText (pZiel, g.tut);
		pZiel->Append (",\"besuch\":");
		JsonText (pZiel, g.wo[0] ? g.wo : "Tafflyns-App");
		pZiel->Append ("}");
	}
}
