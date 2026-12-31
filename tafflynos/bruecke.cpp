// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
#include "bruecke.h"
#include "hinweise.h"
#include "espnow.h"
#include "besuch.h"
#include "brueckensuche.h"
#include "einzug.h"
#include "kernel.h"
#include "lager.h"
#include "lernen.h"
#include "module/lernplan.h"
#include "funkradio.h"
#include "kabeldienst.h"
#include "badgedienst.h"
#include "matrixdienst.h"
#include "meshdienst.h"
#include "moduldienst.h"
#include "modulschalter.h"
#include "stammbaum.h"
#include "tafflynruf.h"
#include "updateliste.h"
#include "sprache/http.h"
#include "zuhoeren.h"
#include "zustand.h"
#include "tafflyn/crypto.hpp"
#include "tafflyn/x25519.hpp"
#include <circle/logger.h>
#include <circle/net/in.h>
#include <circle/netdevice.h>
#include <circle/timer.h>
#include <circle/util.h>
#include <fatfs/ff.h>

using namespace tafflyn;
namespace d = tafflyn::draht;

#define KOPPLUNG "SD:/bruecke.bin"
static const char Von[] = "bruecke";
CBruecke *CBruecke::s_pIch = 0;

struct TGemerkt { char Art[4]; u8 Partner[6]; char Name[25]; u8 frei; u8 Schluessel[32]; };	// 68 Byte

void JsonText (CString *pZiel, const char *pText)
{
	pZiel->Append ("\"");
	for (; *pText; pText++)
	{
		char z[7] = {*pText, 0};
		if (*pText == '"' || *pText == '\\' || *pText == '<' || (u8) *pText < 32)
		{
			const u8 b = (u8) *pText;
			z[0] = '\\'; z[1] = 'u'; z[2] = z[3] = '0'; z[4] = "0123456789abcdef"[b >> 4]; z[5] = "0123456789abcdef"[b & 15]; z[6] = 0;
		}
		pZiel->Append (z);
	}
	pZiel->Append ("\"");
}

static void Hex (char *pZiel, const u8 *p, unsigned n)
{
	for (unsigned i = 0; i < n; i++) *pZiel++ = "0123456789abcdef"[p[i] >> 4], *pZiel++ = "0123456789abcdef"[p[i] & 15];
	*pZiel = 0;
}

CBruecke::CBruecke (CNetSubSystem *pNetz)
:	m_pNetz (pNetz), m_pSocket (0), m_nFunde (0), m_bGekoppelt (FALSE), m_PartnerName (), m_Schluessel (), m_Kopplung (Ruhe), m_Holen (HolenNicht), m_nHolenSeit (0), m_nBestaetigt (0), m_bZiel (FALSE), m_Ziel (), m_pHolenText (""), m_HolenName (), m_HolenWort (), m_nKopplungSeit (0),
	m_pHinweis (""), m_bMenschJa (FALSE), m_bBrueckeJa (FALSE), m_nKabel (0), m_nGehoert (0), m_nLetzteSuche (0), m_nLetzterGruss (0), m_nLetzterTakt (0),
	m_nFrei (0), m_nKleinster (0), m_nLaufzeit (0), m_nPakete (0), m_bWerte (FALSE), m_nVerbunden (0), m_nKanal (0), m_nNachbarn (0), m_nGemeldet (0), m_bListeDa (FALSE), m_Bewohner (), m_nBewohner (0), m_nBuchAlt (0), m_bBuchGelesen (FALSE), m_Fern (), m_Regung (), m_nGeraete (0), m_Neuling (), m_nNeueste (0), m_nGeprueftVor (0xFFFFFFFF), m_Gruppe (), m_nFern (0), m_nAhnenNr (0), m_Ahnen (), m_nSicherNr (0), m_SicherPause (), m_nWerteNr (0), m_TWerte ()
{
	SetName ("bruecke");
	pNetz->GetNetDeviceLayer ()->GetMACAddress ()->CopyTo (m_ID);
	TGemerkt g;
	if (DateiLesen (KOPPLUNG, &g, sizeof g) == sizeof g && !memcmp (g.Art, "TDB1", 4))
	{
		m_bGekoppelt = TRUE;
		memcpy (m_Partner, g.Partner, 6);
		memcpy (m_PartnerName, g.Name, sizeof m_PartnerName - 1);
		memcpy (m_Schluessel.k, g.Schluessel, 32);
		m_Sitzung.setze (m_Schluessel, true);
	}
	brueckensuche::TErgebnis E;
	if (brueckensuche::Ergebnis (&E))
	{
		if (E.nLage < brueckensuche::Uebergeben) m_pHolenText = brueckensuche::Text (E.nLage);
		else memcpy (m_Ziel, E.ID, 6), m_bZiel = TRUE, m_Holen = HolenVerbinden, m_nHolenSeit = CTimer::Get ()->GetUptime ();
	}
}

void CBruecke::Senden (const u8 *p, unsigned n, const CIPAddress &rAn) 
{
	if (!n || !rAn.IsSet ()) return;
	if (kabeldienst::Istes (rAn)) kabeldienst::Senden (p, n);
	else if (m_pSocket) m_pSocket->SendTo (p, n, MSG_DONTWAIT, rAn, d::kPort);
}
void CBruecke::Suche (const CIPAddress &rAn) { u8 z[d::kPaketMax]; Senden (z, d::baue (z, d::Art::Suche, m_ID), rAn); }

void CBruecke::Run (void)
{
	m_pSocket = new CSocket (m_pNetz, IPPROTO_UDP);
	if (m_pSocket->Bind (d::kPort) < 0 || m_pSocket->SetOptionBroadcast (TRUE) < 0) { CLogger::Get ()->Write (Von, LogError, "Anschluss belegt"); return; }
	m_pSocket->SetOptionReceiveTimeout (200000);
	static u8 p[FRAME_BUFFER_SIZE];
	while (1)
	{
		CIPAddress IP;
		u16 nPort;
		const int n = m_pSocket->ReceiveFrom (p, sizeof p, 0, &IP, &nPort);
		if (n > 0 && !kabeldienst::Istes (IP)) Empfangen (p, n, IP);
		Takt (CTimer::Get ()->GetUptime ());
	}
}

void CBruecke::Takt (unsigned t)
{
	if (t == m_nLetzterTakt) return;
	m_nLetzterTakt = t;
	u8 z[d::kPaketMax];
	if (m_Sitzung.offen () && t - m_nGehoert > 20) { m_Sitzung.schliesse (); m_nGemeldet = 0; CLogger::Get ()->Write (Von, LogNotice, "Bruecke antwortet nicht mehr"); }
	KabelTakt (t);
	if (m_Holen != HolenNicht) HolenTakt (t);
	NachbarnAltern (t);
	// Lebenszeichen: Daran merkt die Brücke, dass wir noch da sind
	if (m_Sitzung.offen () && t % 5 == 0) { u8 r[d::kPaketMax]; Senden (r, m_Sitzung.sende (r, m_ID, d::Inhalt::Stand, "", 0), m_IP); }
	if (m_Sitzung.offen () && t % 5 == 1)	// was Tafflyns hier bekommen
	{
		const u8 a = (CSprachDienst::Get () && CSprachDienst::Get ()->NimmtBefehle () ? 1 : 0) | (CFunkRadio::Get () && CFunkRadio::Get ()->Bietet () ? 2 : 0) | (CEinzug::Get () && CEinzug::Get ()->Bietet () ? 4 : 0);
		Senden (z, m_Sitzung.sende (z, m_ID, d::Inhalt::Sprache, &a, 1), m_IP);
	}
	if (m_Sitzung.offen () && t % 10 == 3 && CModulDienst::Get ())	// Wetter und Ort, die Brücke hängt sie an ihren Ruf
	{
		u8 h[tafflyn::Himmel::kBytes];
		const unsigned l = CModulDienst::Get ()->Himmel (h);
		Senden (z, m_Sitzung.sende (z, m_ID, d::Inhalt::Himmel, h, l), m_IP);
	}
	if (m_Sitzung.offen ()) matrixdienst::Takt ();
	if (m_Sitzung.offen () && t % 20 == 7) Ahnen (t);
	if (m_Sitzung.offen () && t % 20 == 17) Sichern (t);
	if (m_Sitzung.offen () && t % 2) WerteHolen (t);
	if (m_Sitzung.offen ()) lernen::Takt (t);
	// Solange etwas fehlt, alle 5 s rufen, sonst jede Minute, damit die Liste stimmt
	if (!m_nLetzteSuche || t - m_nLetzteSuche >= (m_Sitzung.offen () ? 60u : 5u))
	{
		m_nLetzteSuche = t;
		CIPAddress Alle;
		Alle.SetBroadcast ();
		Suche (Alle);
	}
	for (unsigned i = 0; i < m_nFunde;) if (t - m_Fund[i].nGesehen > 150) m_Fund[i] = m_Fund[--m_nFunde]; else i++;
	if (m_Kopplung != Ruhe && t - m_nKopplungSeit > 120) { m_Kopplung = Ruhe; m_pHinweis = "Nicht rechtzeitig bestätigt. Bitte noch einmal koppeln."; }
	if (m_Kopplung == WartetPubB && t > m_nKopplungSeit && (t - m_nKopplungSeit) % 3 == 0)	// ging vielleicht verloren
	{
		u8 f[32];
		d::festlegung (f, m_Pub);
		Senden (z, d::baue (z, d::Art::Fest, m_ID, f, 32), m_NeuIP);
	}
	if (m_bGekoppelt && !m_Sitzung.offen () && m_IP.IsSet () && t - m_nLetzterGruss >= 3)
	{
		m_nLetzterGruss = t;
		u8 r[16];
		ZufallsBytes (r, sizeof r);
		Senden (z, m_Sitzung.gruss (z, m_ID, r), m_IP);
	}
}

// Solange das Kabel lebt, geht alles darüber. Wird es still, übernimmt sofort das WLAN: Die Sitzung ist dieselbe, die Brücke antwortet immer dorthin, woher wir zuletzt kamen
void CBruecke::KabelTakt (unsigned t)
{
	if (kabeldienst::Istes (m_IP) && t - m_nKabel >= 4)
	{
		m_IP = m_WlanIP;
		m_nLetzteSuche = 0;			// vielleicht hat sie inzwischen eine andere Adresse
		CLogger::Get ()->Write (Von, LogWarning, "Kabel zur Bruecke still, weiter ueber WLAN");
	}
	if (!m_bGekoppelt && m_Kopplung == Ruhe && m_Holen == HolenNicht && kabeldienst::VonSelbst ())	// Was hier angeschlossen ist, gehört hierher
		for (unsigned i = 0; i < m_nFunde; i++) if (kabeldienst::Istes (m_Fund[i].IP) && t - m_Fund[i].nGesehen < 3) { Verknuepfen (m_Fund[i]); break; }
	if (!m_Sitzung.offen () || !kabeldienst::Istes (m_IP)) return;
	u8 z[d::kPaketMax];
	const u32 nUhr = plattform::uhrzeit ();
	const unsigned nSeit = t - m_nVerbunden;
	if (nUhr && nSeit % 60 == 1)			// ohne Internet hat sie sonst keine
	{
		const u8 u[4] = {(u8) nUhr, (u8) (nUhr >> 8), (u8) (nUhr >> 16), (u8) (nUhr >> 24)};
		Senden (z, m_Sitzung.sende (z, m_ID, d::Inhalt::Uhr, u, 4), m_IP);
	}
	if (nSeit == 3)					// ihr Rückweg, falls das Kabel einmal abgeht
	{
		char Name[33], Wort[64];
		if (brueckensuche::Wlan (Name, Wort))
		{
			u8 w[2 + 32 + 63];
			const unsigned a = strlen (Name), b = strlen (Wort);
			w[0] = a, memcpy (w + 1, Name, a), w[1 + a] = b, memcpy (w + 2 + a, Wort, b);
			Senden (z, m_Sitzung.sende (z, m_ID, d::Inhalt::Wlan, w, 2 + a + b), m_IP);
			memset (w, 0, sizeof w);
		}
		memset (Wort, 0, sizeof Wort);
	}
}

boolean CBruecke::Empfangen (const u8 *p, unsigned n, const CIPAddress &rVon)
{
	d::Paket P;
	if (!d::lies (p, n, P) || !memcmp (P.von, m_ID, 6)) return FALSE;
	const boolean bKabel = kabeldienst::Istes (rVon);
	const unsigned t = CTimer::Get ()->GetUptime ();
	if (bKabel) m_nKabel = t;
	const boolean bPartner = m_bGekoppelt && !memcmp (P.von, m_Partner, 6);
	const boolean bNeu = m_Kopplung != Ruhe && !memcmp (P.von, m_NeuID, 6);
	u8 z[d::kPaketMax];
	switch (P.art)
	{
	case d::Art::Hier: {
		d::Hier H;
		if (!d::liesHier (P, H)) return FALSE;
		unsigned i = 0;
		while (i < m_nFunde && memcmp (m_Fund[i].ID, P.von, 6)) i++;
		if (i == sizeof m_Fund / sizeof m_Fund[0]) return FALSE;
		if (i == m_nFunde) { m_nFunde++; memcpy (m_Fund[i].ID, P.von, 6); }
		if (bPartner && !bKabel) m_WlanIP = rVon;
		if (bPartner && bKabel) kabeldienst::Merke (P.von, TRUE);
		if (!bKabel && kabeldienst::Istes (m_Fund[i].IP) && t - m_Fund[i].nGesehen < 4) break;	// am Kabel antwortet sie auch
		m_Fund[i].IP = rVon; m_Fund[i].nGesehen = t; m_Fund[i].Hier = H;
		if (bPartner && (bKabel || !m_Sitzung.offen () || !m_IP.IsSet ())) m_IP = rVon;
		break; }
	case d::Art::PubB:
		if (!bNeu || m_Kopplung != WartetPubB || P.n != 32) return FALSE;
		if (!d::vereinbare (m_Neu, m_Geheim, P.daten, m_ID, m_NeuID, m_Pub, P.daten)) return FALSE;
		m_Kopplung = Vergleich;
		if (bKabel) m_bMenschJa = TRUE;	// da gibt es nichts zu verwechseln
		Senden (z, d::baue (z, d::Art::PubP, m_ID, m_Pub, 32), rVon);
		break;
	case d::Art::Ja:
		if (!bNeu || m_Kopplung != Vergleich || !d::jaGilt (P, m_Neu)) return FALSE;
		m_bBrueckeJa = TRUE;
		PruefeFertig ();
		break;
	case d::Art::Nein:
		if (bNeu) { m_Kopplung = Ruhe; m_pHinweis = "An der Brücke abgelehnt."; }
		break;
	case d::Art::Willkommen:
		if (bPartner && m_Sitzung.nimmWillkommen (P)) { m_IP = rVon; m_nGehoert = m_nVerbunden = t; m_nLaufzeit = 0; m_bWerte = FALSE; CLogger::Get ()->Write (Von, LogNotice, "Verbunden mit %s", m_PartnerName); }
		break;
	case d::Art::Daten: {
		d::Inhalt i;
		const u8 *pInhalt;
		size_t nInhalt;
		if (!bPartner || !m_Sitzung.empfange (p, n, P, i, pInhalt, nInhalt)) return FALSE;
		m_nGehoert = t;
		if (!bKabel) m_WlanIP = rVon;
		if (bKabel || !kabeldienst::Istes (m_IP)) m_IP = rVon;	// Nachzügler aus dem WLAN ändern den Weg nicht
		Daten (i, pInhalt, nInhalt);
		break; }
	default: break;
	}
	return TRUE;
}

void CBruecke::Daten (d::Inhalt i, const u8 *p, unsigned n)
{
	auto zahl = [] (const u8 *q) { return (u32) q[0] | (u32) q[1] << 8 | (u32) q[2] << 16 | (u32) q[3] << 24; };
	if (i == d::Inhalt::Stand && n >= 13) m_nFrei = zahl (p), m_nKleinster = zahl (p + 4), m_nLaufzeit = zahl (p + 8), m_nKanal = p[12], m_bOhneDisplay = n >= 15 && p[14] & 1;
	if (i == d::Inhalt::Stand && n >= 15 && n - 15 < sizeof m_Version) memcpy (m_Version, p + 15, n - 15), m_Version[n - 15] = 0;
	if (i == d::Inhalt::Stand) m_bListeDa = FALSE;	// ein neuer Bericht beginnt, seine Liste folgt
	if (i == d::Inhalt::Anfragen)
	{
		m_nAnfragen = 0;
		for (unsigned k = 0; k + 7 <= n && m_nAnfragen < sizeof m_Anfrage / sizeof m_Anfrage[0];)
		{
			const unsigned l = p[k+6];
			if (l > 24 || k + 7 + l > n) break;
			TAnfrage &A = m_Anfrage[m_nAnfragen++];
			A.nID = zahl (p + k), A.nZahl = p[k+4] | p[k+5] << 8;
			memcpy (A.Name, p + k + 7, l), A.Name[l] = 0;
			k += 7 + l;
		}
	}
	if (i == d::Inhalt::Leben && n >= 6 && m_bListeDa && p[0] < m_nGemeldet)
	{
		TNachbar &N = m_Nachbar[p[0]];
		const unsigned a = p[4], b = 5 + a < n ? p[5 + a] : 255;
		if (a < sizeof N.Tut && b < sizeof N.Gedanke && 6 + a + b == n)
		{
			N.nAkku = p[1], N.nMerkmal = p[2], N.nArt = p[3];
			// Eine frisch gestartete Brücke weiß es noch nicht, dann gilt das Letzte weiter
			if (a || m_nLaufzeit > 180) memcpy (N.Tut, p + 5, a), N.Tut[a] = 0;
			memcpy (N.Gedanke, p + 6 + a, b), N.Gedanke[b] = 0;
		}
	}
	else if (i == d::Inhalt::Werte) { d::HardwareWerte W; if (d::liesWerte (p, n, W)) m_Werte = W, m_bWerte = TRUE; }
	else if (i == d::Inhalt::Bewohner && n >= 14) Bewohner (p, n);
	else if (i == d::Inhalt::Regung && n >= 12)
	{
		const u32 nID = zahl (p);
		const u64 t = CTimer::GetClockTicks64 ();
		TRegung *r = 0;
		for (TRegung &q : m_Regung) if (q.nID == nID) r = &q;
		if (!r) { r = m_Regung; for (TRegung &q : m_Regung) if (q.nTutAb < r->nTutAb) r = &q; *r = {}; r->nID = nID; }
		const u16 nNr = p[8] | p[9] << 8;
		const u64 nTut = (u64) zahl (p + 4) * 1000000, nVor = (u64) (p[10] | p[11] << 8) * 100000;
		// Die Brücke zählt in Sekunden. Kleine Sprünge übergehen, sonst zuckt das Bild
		const u64 nTutAb = t > nTut ? t - nTut : 0;
		if (nTutAb > r->nTutAb + 2500000 || nTutAb + 2500000 < r->nTutAb) r->nTutAb = nTutAb;
		if (nNr != r->nNr)
		{
			r->nNr = nNr, r->nAb = t > nVor ? t - nVor : 0;
			const unsigned l = n - 12 < sizeof r->Was ? n - 12 : sizeof r->Was - 1;
			memcpy (r->Was, p + 12, l), r->Was[l] = 0;
		}
	}
	else if (i == d::Inhalt::Fern && n >= 12 && n <= d::kPaketMax)
	{
		static u8 Klar[d::kPaketMax];
		memcpy (Klar, p, n);
		for (const TFern &F : m_Fern) if (F.nNr == (unsigned) (p[4] | p[5] << 8) && F.nWas == 7) m_Sitzung.schleier (Klar, n);
		FernDaten (Klar, n);
	}
	else if (i == d::Inhalt::Rueckweg && n >= 13 && CEinzug::Get ())
	{
		if (p[0] == 1 && n == 15) CEinzug::Get ()->KofferBitte (zahl (p + 1), zahl (p + 5), zahl (p + 9), p[13] | p[14] << 8);
		if (p[0] == 2) CEinzug::Get ()->Angekommen (zahl (p + 1), zahl (p + 5), zahl (p + 9));
	}
	else if (i == d::Inhalt::Neuling && n >= 9)
	{
		const u32 nID = zahl (p);
		const unsigned a = p[7], t = CTimer::Get ()->GetUptime ();
		if (a > 15 || n < 9 + a) return;
		const unsigned b = p[8 + a];
		if (b > 24 || n != 9 + a + b) return;
		TNeuling *q = m_Neuling;
		for (TNeuling &x : m_Neuling) if (x.nGesehen < q->nGesehen) q = &x;	// der am längsten stille Platz
		for (TNeuling &x : m_Neuling) if (x.nID == nID) q = &x;
		if (q->nID != nID) memset (q, 0, sizeof *q), q->nID = nID;
		q->nRSSI = (s8) p[4], q->nZahl = p[5] | p[6] << 8, q->nGesehen = t;
		memcpy (q->Art, p + 8, a), q->Art[a] = 0, memcpy (q->Name, p + 9 + a, b), q->Name[b] = 0;
	}
	else if (i == d::Inhalt::Gruppe && n < sizeof m_Gruppe) memcpy (m_Gruppe, p, n), m_Gruppe[n] = 0;
	else if (i == d::Inhalt::Geraet && n >= 12)
	{
		const u32 nID = zahl (p);
		if (!nID) { m_nNeueste = zahl (p + 4), m_nGeprueftVor = zahl (p + 8); return; }
		if (n < 14 || n - 14 >= sizeof m_Geraet[0].Board) return;
		unsigned k = 0;
		while (k < m_nGeraete && m_Geraet[k].nID != nID) k++;
		if (k == sizeof m_Geraet / sizeof m_Geraet[0]) return;
		if (k == m_nGeraete) m_nGeraete++;
		TGeraet &G = m_Geraet[k];
		G.nID = nID, G.nVersion = zahl (p + 4), G.nNeu = zahl (p + 8), G.nLage = p[12], G.nProzent = p[13], G.nGesehen = CTimer::Get ()->GetUptime ();
		memcpy (G.Board, p + 14, n - 14), G.Board[n - 14] = 0;
	}
	else if (i == d::Inhalt::FunkRein)
	{
		m_nPakete++;
		if (n > 7 && matrixdienst::Funk (p + 7, n - 7, (s8) p[0])) return;
		if (n > 7) zuhoeren::Hoere (p + 7, n - 7);
		if (n > 7 && CBesuch::Get ()) CBesuch::Get ()->Funk (p + 7, n - 7);
		if (n > 7 && CFunkRadio::Get () && CFunkRadio::Get ()->Funk (p + 7, n - 7)) return;
		if (n > 7 && CTafflynRuf::Get ()) CTafflynRuf::Get ()->Funk (p + 7, n - 7);
	}
	else if (i == d::Inhalt::Sprache && n >= 42 && CTafflynRuf::Get ())
	{
		u8 k[32];
		memcpy (k, p + 8, 32);
		m_Sitzung.verhuelle (k, zahl (p));
		const unsigned l = p[40] | p[41] << 8;
		CTafflynRuf::Get ()->Schluessel (zahl (p), zahl (p + 4), k, (const char *) p + 42, l <= n - 42 ? l : 0);
	}
	else if (i == d::Inhalt::Datei && kabeldienst::Istes (m_IP))
	{
		u8 w[d::kDateiKopf + d::kDateiStueck], z[d::kPaketMax];
		if (const unsigned l = kabeldienst::Datei (p, n, w)) Senden (z, m_Sitzung.sende (z, m_ID, d::Inhalt::Datei, w, l), m_IP);
	}
	else if (i == d::Inhalt::Nachbarn) Nachbarn (p, n);
	else if (i == d::Inhalt::Probe) espnow::Ergebnis (p, n);
}

static const unsigned kVeraltet = 300;	// Sekunden bis außer Reichweite, wie Station::kVeraltetMs auf der Brücke
// Die Liste nennt nur Namen und Empfang, alles andere folgt in eigenen Paketen. Was wir schon wissen, bleibt darum stehen,
// sonst wäre jedes Tafflyn bei jedem Bericht kurz ohne Bild und Tätigkeit
void CBruecke::Nachbarn (const u8 *p, unsigned n)
{
	const unsigned nMax = sizeof m_Nachbar / sizeof m_Nachbar[0], t = CTimer::Get ()->GetUptime ();
	static TNachbar Alt[sizeof m_Nachbar / sizeof m_Nachbar[0]];
	const unsigned nAlt = m_nNachbarn;
	memcpy (Alt, m_Nachbar, sizeof Alt);
	boolean bWeiter[nMax] = {};
	m_nNachbarn = 0;
	for (unsigned k = 0; k + 3 <= n && m_nNachbarn < nMax;)
	{
		const unsigned l = p[k+2];
		if (l > 24 || k + 3 + l > n) break;
		TNachbar &N = m_Nachbar[m_nNachbarn++];
		unsigned a = 0;
		while (a < nAlt && (bWeiter[a] || strlen (Alt[a].Name) != l || memcmp (Alt[a].Name, p + k + 3, l))) a++;
		if (a < nAlt) N = Alt[a], bWeiter[a] = TRUE;
		else
		{
			memset (&N, 0, sizeof N);
			memcpy (N.Name, p + k + 3, l);
			N.nAkku = 255, N.nSeit = t;
		}
		N.rssi = (s8) p[k], N.nGehoert = t > p[k+1] ? t - p[k+1] : 0;
		k += 3 + l;
	}
	m_nGemeldet = m_nNachbarn, m_bListeDa = TRUE;
	// Nach einem Neustart muss die Brücke erst wieder alle hören. Wer eben noch da war, bleibt so lange stehen
	if (m_nLaufzeit <= kVeraltet) for (unsigned a = 0; a < nAlt && m_nNachbarn < nMax; a++) if (!bWeiter[a] && Alt[a].nID) m_Nachbar[m_nNachbarn++] = Alt[a];
	NachbarnAltern (t);
}
void CBruecke::NachbarnAltern (unsigned t)
{
	if (!m_Sitzung.offen () && t - m_nGehoert > 90) m_nNachbarn = 0;	// länger dauert kein Neustart der Brücke
	for (unsigned i = m_nGemeldet; i < m_nNachbarn;)
	{
		if (t - m_Nachbar[i].nGehoert <= kVeraltet) { i++; continue; }
		m_nNachbarn--;
		for (unsigned k = i; k < m_nNachbarn; k++) m_Nachbar[k] = m_Nachbar[k+1];
	}
}

// ---------------------------------------------------------------- Wer in Tafflyns Welt wohnt: nur echte, bekannte Tafflyns
#define BUCH SD "/wesen/bewohner.txt"
void CBruecke::Buch (void)	// Kennung, Zeiten, Werte, zuletzt der Name. Je Zeile einer
{
	m_bBuchGelesen = TRUE;
	static char t[40 * 250 + 1];
	t[DateiLesen (BUCH, t, sizeof t - 1)] = 0;
	for (char *z = t, *pNaechste; *z && m_nBewohner < sizeof m_Bewohner / sizeof m_Bewohner[0]; z = pNaechste)
	{
		pNaechste = strchr (z, '\n');
		if (!pNaechste) break;
		*pNaechste++ = 0;
		u32 w[13] = {};
		unsigned k = 0;
		for (; k < 13 && *z >= '0' && *z <= '9'; k++) { while (*z >= '0' && *z <= '9') w[k] = w[k] * 10 + *z++ - '0'; if (*z == ' ') z++; }
		if (k < 13 || !w[0] || !*z) continue;
		u8 Bild[64];
		unsigned nBild = 0;
		if (*z == '-') z++;
		else for (; nBild < 64; nBild++, z += 2)
		{
			const auto h = [] (char c) { return c >= '0' && c <= '9' ? c - '0' : c >= 'a' && c <= 'f' ? c - 'a' + 10 : -1; };
			if (h (z[0]) < 0 || h (z[1]) < 0) break;
			Bild[nBild] = h (z[0]) << 4 | h (z[1]);
		}
		if (*z++ != ' ' || !*z || strlen (z) > 24) continue;
		TBewohner &B = m_Bewohner[m_nBewohner++];
		B.nID = w[0], B.nSeit = w[1], B.nErwachsen = w[2], B.nZuletzt = w[3], B.nStufe = w[4], B.nForm = w[5], B.nTon = w[6], B.nSatt = w[7], B.nHell = w[8], B.nAnhang = w[9], B.nBeruf = w[10], B.nLehrling = w[11], B.bAussehen = w[12], B.nBild = nBild;
		memcpy (B.Bild, Bild, nBild);
		strcpy (B.Name, z);
	}
}
void BildText (CString *pZiel, const u8 *p, unsigned n)
{
	char h[129] = "-";
	for (unsigned i = 0; i < n; i++) h[2 * i] = "0123456789abcdef"[p[i] >> 4], h[2 * i + 1] = "0123456789abcdef"[p[i] & 15], h[2 * i + 2] = 0;
	pZiel->Append (h);
}
void CBruecke::Bewohner (const u8 *p, unsigned n)
{
	if (!m_bListeDa || p[0] >= m_nGemeldet) return;
	TNachbar &Nb = m_Nachbar[p[0]];
	const u32 nNb = (u32) p[1] | (u32) p[2] << 8 | (u32) p[3] << 16 | (u32) p[4] << 24;
	if (Nb.nID != nNb) Nb.nID = nNb, Nb.nBild = 0;	// ein anderes mit demselben Namen
	for (unsigned k = m_nGemeldet; k < m_nNachbarn; k++)	// umbenannt: unter dem alten Namen ist es weg
		if (m_Nachbar[k].nID == nNb) { m_Nachbar[k] = m_Nachbar[--m_nNachbarn]; break; }
	if (n > 15 && p[14] <= sizeof Nb.Bild && n >= 15u + p[14]) memcpy (Nb.Bild, p + 15, Nb.nBild = p[14]);
	if (!(p[5] & 1) || p[6] > 5) return;	// nur bekannte wohnen in der Welt
	const unsigned nUhr = plattform::uhrzeit ();
	if (!nUhr) return;
	const u32 nWer = Nb.nID;
	if (p[6] >= 4 && CEinzug::Get () && CEinzug::Get ()->GeradeEingezogen (nWer, nUhr)) return;	// die Brücke hört noch das Echo vom Gerät
	if (!m_bBuchGelesen) Buch ();
	const u32 nID = (u32) p[1] | (u32) p[2] << 8 | (u32) p[3] << 16 | (u32) p[4] << 24;
	unsigned i = 0;
	while (i < m_nBewohner && m_Bewohner[i].nID != nID) i++;
	if (i == sizeof m_Bewohner / sizeof m_Bewohner[0]) return;
	const boolean bNeu = i == m_nBewohner;
	if (bNeu) memset (&m_Bewohner[i], 0, sizeof m_Bewohner[i]), m_Bewohner[i].nID = nID, m_Bewohner[i].nSeit = nUhr, m_nBewohner++;
	TBewohner &B = m_Bewohner[i], Alt = B;
	if (m_Nachbar[p[0]].Name[0]) strcpy (B.Name, m_Nachbar[p[0]].Name);
	for (char *q = B.Name; *q; q++) if ((u8) *q < ' ') *q = ' ';
	B.nStufe = p[6], B.nForm = p[7];
	if (p[5] & 2 || !B.bAussehen) B.nTon = p[8], B.nSatt = p[9], B.nHell = p[10], B.nAnhang = p[11], B.nBeruf = p[12], B.nLehrling = p[13], B.bAussehen = p[5] >> 1 & 1;
	if (n > 15 && p[14] && p[14] <= sizeof B.Bild && n >= 15u + p[14]) memset (B.Bild, 0, sizeof B.Bild), memcpy (B.Bild, p + 15, B.nBild = p[14]);
	stammbaum::Gesehen (B.Name, B.nStufe, B.Bild, B.nBild);
	if (B.nStufe >= 4 && !B.nErwachsen) B.nErwachsen = nUhr;
	if (B.nStufe < 4) B.nErwachsen = 0;		// auf dem Gerät ist ein neues Leben
	B.nZuletzt = nUhr;
	Alt.bZieht = B.bZieht = p[5] >> 2 & 1, Alt.bGross = B.bGross = p[5] >> 3 & 1;
	// Sichern bei jeder Änderung, sonst einmal am Tag
	Alt.nZuletzt = B.nZuletzt;
	if (!bNeu && !memcmp (&Alt, &B, sizeof B) && nUhr - m_nBuchAlt < 86400) return;
	BuchSichern (nUhr);
}
void CBruecke::BuchSichern (unsigned nUhr)
{
	m_nBuchAlt = nUhr;
	CString T, Z;
	for (unsigned k = 0; k < m_nBewohner; k++)
	{
		const TBewohner &b = m_Bewohner[k];
		if (nUhr - b.nZuletzt > 400 * 86400u) continue;
		Z.Format ("%u %u %u %u %u %u %u %u %u %u %u %u %u ", b.nID, b.nSeit, b.nErwachsen, b.nZuletzt, b.nStufe, b.nForm, b.nTon, b.nSatt, b.nHell, b.nAnhang, b.nBeruf, b.nLehrling, b.bAussehen);
		T.Append (Z);
		BildText (&T, b.Bild, b.nBild);
		T.Append (" "), T.Append (b.Name[0] ? b.Name : "Tafflyn"), T.Append ("\n");
	}
	DateiSchreiben (BUCH, (const char *) T, T.GetLength ());
}
void CBruecke::Aussehen (u32 nTafflyn, EinzugEintrag *e) const
{
	for (unsigned i = 0; i < m_nBewohner; i++)
	{
		const TBewohner &b = m_Bewohner[i];
		if (b.nID != nTafflyn) continue;
		e->ton = b.nTon, e->satt = b.nSatt, e->hell = b.nHell, e->anhang = b.nAnhang, e->beruf = b.nBeruf, e->lehrling = b.nLehrling;
		memcpy (e->bild, b.Bild, e->bildLen = b.nBild);
	}
}
u32 CBruecke::Fassung (u32 nTafflyn) const
{
	for (unsigned i = 0; i < m_nGeraete && m_Sitzung.offen (); i++) if (m_Geraet[i].nID == nTafflyn) return m_Geraet[i].nVersion;
	return 0;
}
boolean CBruecke::Hoert (u32 nTafflyn) const
{
	const unsigned t = CTimer::Get ()->GetUptime ();
	for (unsigned i = 0; i < m_nNachbarn && m_Sitzung.offen (); i++) if (m_Nachbar[i].nID == nTafflyn && t - m_Nachbar[i].nGehoert <= 20) return TRUE;
	return FALSE;
}
u32 CBruecke::MoechteAusziehen (void) const
{
	for (unsigned i = 0; i < m_nBewohner && m_Sitzung.offen (); i++)
		for (unsigned k = 0; k < m_nNachbarn; k++) if (m_Bewohner[i].bZieht && m_Nachbar[k].nID == m_Bewohner[i].nID) return m_Bewohner[i].nID;
	return 0;
}
void CBruecke::Ausgezogen (u32 nTafflyn, u8 nAbStufe)
{
	if (!m_bBuchGelesen) Buch ();
	for (unsigned i = 0; i < m_nBewohner; i++)
	{
		if (m_Bewohner[i].nID != nTafflyn || m_Bewohner[i].nStufe < nAbStufe) continue;
		m_Bewohner[i] = m_Bewohner[--m_nBewohner];
		if (const unsigned nUhr = plattform::uhrzeit ()) BuchSichern (nUhr);	// ohne Uhr hielte das Buch alle für längst fort
		return;
	}
}
const char *CBruecke::NameVon (u32 nTafflyn) const
{
	for (unsigned i = 0; i < m_nNachbarn; i++) if (m_Nachbar[i].nID == nTafflyn && m_Nachbar[i].Name[0]) return m_Nachbar[i].Name;
	for (unsigned i = 0; i < m_nBewohner; i++) if (m_Bewohner[i].nID == nTafflyn && m_Bewohner[i].Name[0]) return m_Bewohner[i].Name;
	return "Ein Tafflyn";
}
unsigned CBruecke::Hier (unsigned i, u32 *pID, const char **ppName, boolean *pDa) const
{
	if (!pID || i >= m_nBewohner) return m_nBewohner;
	*pID = m_Bewohner[i].nID, *ppName = m_Bewohner[i].Name[0] ? m_Bewohner[i].Name : "Tafflyn", *pDa = FALSE;
	for (unsigned k = 0; k < m_nNachbarn; k++) if (m_Sitzung.offen () && m_Nachbar[k].nID == *pID) *pDa = TRUE;
	return m_nBewohner;
}
unsigned CBruecke::FuerUhr (TUhrWesen *pZiel, unsigned nMax) const
{
	unsigned n = 0;
	for (unsigned i = 0; i < m_nNachbarn; i++)
		for (unsigned k = 0; k < m_nBewohner && n < nMax; k++)
		{
			const TNachbar &N = m_Nachbar[i];
			const TBewohner &B = m_Bewohner[k];
			if (!N.nID || B.nID != N.nID) continue;
			TUhrWesen &w = pZiel[n++];
			memset (&w, 0, sizeof w);
			w.nID = B.nID, w.nStufe = B.nStufe, w.nForm = B.nForm, w.nArt = N.nArt, w.bSchlaeft = N.nMerkmal & 1, w.bDunkel = (N.nMerkmal & 4) != 0;
			strcpy (w.Name, N.Name[0] ? N.Name : B.Name);
			strcpy (w.Gedanke, N.Gedanke);
			memcpy (w.Bild, N.nBild ? N.Bild : B.Bild, w.nBild = N.nBild ? N.nBild : B.nBild);
			break;
		}
	return n;
}
unsigned CBruecke::Wer (ChronikWer *pZiel, unsigned nMax)
{
	if (!m_bBuchGelesen) Buch ();
	unsigned n = 0;
	for (; n < m_nBewohner && n < nMax; n++)
	{
		const TBewohner &b = m_Bewohner[n];
		ChronikWer &w = pZiel[n];
		w = ChronikWer ();
		w.id = b.nID, w.stufe = b.nStufe, w.beruf = b.nBeruf;
		if (strcmp (b.Name, "Tafflyn")) strcpy (w.name, b.Name);	// so steht im Buch, wer noch keinen Namen hat
	}
	return n;
}
void CBruecke::BewohnerJson (CString *pZiel)
{
	if (!m_bBuchGelesen) Buch ();
	const unsigned nUhr = plattform::uhrzeit ();
	pZiel->Append ("[");
	for (unsigned i = 0; i < m_nBewohner; i++)
	{
		const TBewohner &b = m_Bewohner[i];
		CString T;
		T.Format ("%s{\"id\":%u,\"seit\":%u,\"erwachsen\":%u,\"her\":%d,\"stufe\":%u,\"form\":%u,\"ton\":%u,\"satt\":%u,\"hell\":%u,\"anhang\":%u,\"beruf\":%u,\"lehrling\":%u,\"farbe\":%s,\"bild\":\"",
			  i ? "," : "", b.nID, b.nSeit, b.nErwachsen, nUhr >= b.nZuletzt ? (int) (nUhr - b.nZuletzt) : -1, b.nStufe, b.nForm, b.nTon, b.nSatt, b.nHell, b.nAnhang, b.nBeruf, b.nLehrling, b.bAussehen ? "true" : "false");
		pZiel->Append (T);
		if (b.nBild) BildText (pZiel, b.Bild, b.nBild);
		pZiel->Append ("\",\"name\":");
		JsonText (pZiel, b.Name[0] ? b.Name : "Tafflyn");
		int nN = -1;
		for (unsigned k = 0; k < m_nNachbarn && m_Sitzung.offen (); k++) if (m_Nachbar[k].nID == b.nID) nN = k;
		T.Format (",\"da\":%s,\"zieht\":%s,\"gross\":%s,\"schlaeft\":%s,\"tut\":", nN >= 0 ? "true" : "false", b.bZieht ? "true" : "false", b.bGross ? "true" : "false", nN >= 0 && m_Nachbar[nN].nMerkmal & 1 ? "true" : "false");
		pZiel->Append (T);
		JsonText (pZiel, nN >= 0 ? m_Nachbar[nN].Tut : "");
		pZiel->Append ("}");
	}
	unsigned nDa = m_nBewohner;
	if (CEinzug::Get ()) nDa += CEinzug::Get ()->BewohnerJson (pZiel, !nDa);
	if (CBesuch::Get ()) CBesuch::Get ()->BewohnerJson (pZiel, !nDa);
	pZiel->Append ("]");
}

boolean CBruecke::Koppeln (const char *pKennung)
{
	char h[13];
	for (unsigned i = 0; i < m_nFunde; i++)
	{
		Hex (h, m_Fund[i].ID, 6);
		if (strcmp (h, pKennung)) continue;
		if (m_Holen != HolenNicht) HolenEnde ("");	// der Mensch macht es selbst
		m_pHolenText = "";
		Verknuepfen (m_Fund[i]);
		return TRUE;
	}
	return FALSE;
}
void CBruecke::Verknuepfen (const TFund &F)
{
	memcpy (m_NeuID, F.ID, 6);
	m_NeuIP = F.IP;
	ZufallsBytes (m_Geheim, 32);
	x25519Basis (m_Pub, m_Geheim);
	m_Kopplung = WartetPubB;
	m_nKopplungSeit = CTimer::Get ()->GetUptime ();
	m_bMenschJa = m_bBrueckeJa = FALSE;
	m_pHinweis = "";
	u8 f[32], z[d::kPaketMax];
	d::festlegung (f, m_Pub);
	Senden (z, d::baue (z, d::Art::Fest, m_ID, f, 32), m_NeuIP);
}

// ---------------------------------------------------------------- Suchen und einrichten, alles nach einem Druck auf den Knopf
const char *CBruecke::Holen (const char *pName, const char *pPasswort)
{
	if (m_Sitzung.offen ()) return "Die Funkbrücke ist schon verbunden.";
	if (m_Holen != HolenNicht) return "";
	if (m_Kopplung != Ruhe) return "Gerade verbinde ich mich schon mit einer Funkbrücke.";
	strncpy (m_HolenName, pName, sizeof m_HolenName - 1), strncpy (m_HolenWort, pPasswort, sizeof m_HolenWort - 1);
	m_Holen = HolenHeim, m_bZiel = FALSE, m_pHolenText = m_pHinweis = "";
	m_nHolenSeit = CTimer::Get ()->GetUptime ();
	m_nLetzteSuche = 0;			// gleich rufen
	kabeldienst::Suchen ();
	return "";
}
void CBruecke::HolenEnde (const char *pText)
{
	m_Holen = HolenNicht, m_bZiel = FALSE, m_pHolenText = pText;
	memset (m_HolenWort, 0, sizeof m_HolenWort);
	if (*pText) CLogger::Get ()->Write (Von, LogNotice, "Keine Funkbruecke geholt");
}
// Die Brücke, mit der wir uns ohne Rückfrage verbinden: die eben geholte, sonst nur eine, die noch zu niemandem gehört
const CBruecke::TFund *CBruecke::Holbar (unsigned *pn) const
{
	const TFund *F = 0;
	*pn = 0;
	for (unsigned i = 0; i < m_nFunde; i++)
	{
		if (m_bZiel ? memcmp (m_Fund[i].ID, m_Ziel, 6) != 0 : m_Fund[i].Hier.gekoppelt || m_Fund[i].nGesehen < m_nHolenSeit) continue;
		if (!F || (m_bGekoppelt && !memcmp (m_Fund[i].ID, m_Partner, 6))) F = &m_Fund[i];
		++*pn;
	}
	return F;
}
void CBruecke::HolenTakt (unsigned t)
{
	const unsigned s = t - m_nHolenSeit;
	unsigned n;
	if (m_Sitzung.offen ()) return HolenEnde ("");
	const TFund *F = Holbar (&n);
	switch (m_Holen)
	{
	case HolenHeim:
		if (s < 3) return;
		if (n > 1 && !m_bGekoppelt) return HolenEnde ("");	// dann zeigt die Seite sie alle zur Auswahl
		if (F) { m_Holen = HolenVerbinden, m_nHolenSeit = t, m_nBestaetigt = 0, Verknuepfen (*F); return; }
		if (s < 9) return;
		if (!brueckensuche::Kann ()) return HolenEnde ("Ich habe im Heimnetz keine neue Funkbrücke gefunden.");
		if (const char *pFehler = brueckensuche::Beauftragen (m_HolenName, m_HolenWort); *pFehler) return HolenEnde (pFehler);
		memset (m_HolenWort, 0, sizeof m_HolenWort);
		m_Holen = HolenWeg, m_nHolenSeit = t;
		break;
	case HolenWeg:
		if (s >= 4) g_Zustand.bNeustart = TRUE;		// so lange kann die Seite noch sehen, wie es weitergeht
		break;
	case HolenVerbinden:
		if (m_Kopplung == Vergleich && !m_bMenschJa)
		{
			// Statt des Menschen vergleichen wir selbst: Die Brücke zeigt die Zahl auch auf ihrer Seite
			u8 IP[4];
			m_NeuIP.CopyTo (IP);
			if (brueckensuche::Bestaetigen (IP, d::zahl (m_Neu))) { m_bMenschJa = TRUE; PruefeFertig (); }
			else if (++m_nBestaetigt >= 4) HolenEnde ("");	// eine ältere Brücke: Jetzt fragt die Seite den Menschen
			return;
		}
		if (m_Kopplung != Ruhe) return;
		if (*m_pHinweis) return HolenEnde (m_pHinweis);
		if (m_bZiel && F && !(m_bGekoppelt && !memcmp (m_Ziel, m_Partner, 6))) { m_nBestaetigt = 0, Verknuepfen (*F), m_bZiel = FALSE; return; }
		if (s > 100) HolenEnde (brueckensuche::Text (brueckensuche::Uebergeben));
		break;
	default: break;
	}
}

boolean CBruecke::Bestaetigen (void)
{
	if (m_Kopplung != Vergleich) return FALSE;
	m_bMenschJa = TRUE;
	PruefeFertig ();
	return TRUE;
}

void CBruecke::PruefeFertig (void)
{
	if (!m_bMenschJa || !m_bBrueckeJa) return;
	TGemerkt g;
	memset (&g, 0, sizeof g);
	memcpy (g.Art, "TDB1", 4);
	memcpy (g.Partner, m_NeuID, 6);
	for (unsigned i = 0; i < m_nFunde; i++) if (!memcmp (m_Fund[i].ID, m_NeuID, 6)) strncpy (g.Name, m_Fund[i].Hier.name, sizeof g.Name - 1);
	memcpy (g.Schluessel, m_Neu.k, 32);
	const boolean bGut = DateiSchreiben (KOPPLUNG, &g, sizeof g);
	m_Kopplung = Ruhe;
	if (!bGut) { m_pHinweis = "Die SD-Karte nimmt nichts an."; return; }
	m_bGekoppelt = TRUE;
	memcpy (m_Partner, m_NeuID, 6);
	memcpy (m_PartnerName, g.Name, sizeof m_PartnerName);
	m_Schluessel = m_Neu;
	m_IP = m_NeuIP;
	m_Sitzung.setze (m_Schluessel, true);
	memset (m_Geheim, 0, sizeof m_Geheim);
}

void CBruecke::Trennen (void)
{
	if (m_Holen == HolenVerbinden) HolenEnde ("");
	if (m_Kopplung != Ruhe)
	{
		u8 z[d::kKopf];
		Senden (z, d::baue (z, d::Art::Nein, m_ID), m_NeuIP);
		m_Kopplung = Ruhe;
		return;
	}
	m_Sitzung.schliesse ();
	m_bGekoppelt = FALSE;
	m_nNachbarn = m_nGemeldet = 0;
	if (kabeldienst::Istes (m_IP)) kabeldienst::Merke (0, FALSE);	// sonst wäre sie gleich wieder da
	m_IP = m_WlanIP = CIPAddress ();
	DateiWeg (KOPPLUNG);
}

u32 CBruecke::Kennung (void) const	// wie esp_read_mac und fnv1a in der Firmware der Brücke
{
	u32 h = 2166136261u;
	for (u8 b : m_Partner) h = (h ^ b) * 16777619u;
	return m_bGekoppelt ? h : 0;
}

boolean CBruecke::Funk (const u8 *p, unsigned n)
{
	u8 z[d::kPaketMax];
	const unsigned l = m_Sitzung.sende (z, m_ID, d::Inhalt::FunkRaus, p, n);
	Senden (z, l, m_IP);
	return l > 0;
}

void CBruecke::Rueckweg (const d::Rueckweg *r)
{
	u8 a[d::kInhaltMax], z[d::kPaketMax];
	Senden (z, m_Sitzung.sende (z, m_ID, d::Inhalt::Rueckweg, a, r ? d::baueRueckweg (a, *r) : 0), m_IP);
}
void CBruecke::Koffer (u32 nKennung, u32 nStelle, u32 nFassung, const u8 *p, unsigned n)
{
	if (!m_Sitzung.offen () || n > d::kKofferStueck) return;
	static u8 a[d::kInhaltMax], z[d::kPaketMax];
	d::kofferKopf (a, nKennung, nStelle, nFassung);
	memcpy (a + d::Sitzung::kFernKopf, p, n);
	n += d::Sitzung::kFernKopf;
	m_Sitzung.schleier (a, n);
	Senden (z, m_Sitzung.sende (z, m_ID, d::Inhalt::Koffer, a, n), m_IP);
}

void CBruecke::Probe (u16 nNr, const u8 *pMAC, u8 nRunden)
{
	u8 z[d::kPaketMax], w[9] = {(u8) nNr, (u8) (nNr >> 8)};
	memcpy (w + 2, pMAC, 6), w[8] = nRunden;
	Senden (z, m_Sitzung.sende (z, m_ID, d::Inhalt::Probe, w, sizeof w), m_IP);
}

void CBruecke::SchluesselBitte (u32 nTafflyn)
{
	u8 z[d::kPaketMax];
	const u8 w[4] = {(u8) nTafflyn, (u8) (nTafflyn >> 8), (u8) (nTafflyn >> 16), (u8) (nTafflyn >> 24)};
	Senden (z, m_Sitzung.sende (z, m_ID, d::Inhalt::Sprache, w, 4), m_IP);
}

const char *CBruecke::Aufnehmen (u32 nID)
{
	for (TNeuling &x : m_Neuling)
	{
		if (!nID || x.nID != nID) continue;
		u8 z[d::kPaketMax];
		const u8 w[4] = {(u8) nID, (u8) (nID >> 8), (u8) (nID >> 16), (u8) (nID >> 24)};
		const unsigned n = m_Sitzung.sende (z, m_ID, d::Inhalt::Neuling, w, 4);
		if (!n) return "Die Funkbrücke ist gerade nicht verbunden.";
		Senden (z, n, m_IP);
		x.nAufnahme = CTimer::Get ()->GetUptime ();
		if (!strcmp (x.Art, "funkmodem"))	// das kann TafflynOS gleich selbst gebrauchen
		{
			if (!modul::Gewaehlt (modul::Mesh)) modul::Setzen ("mesh", TRUE);
			CMeshDienst::Nachstarten ();
			if (CMeshDienst::Get ()) CMeshDienst::Get ()->Erwarten ();
		}
		return "";
	}
	return "Dieses Gerät ruft nicht mehr.";
}

void CBruecke::Bekannt (u32 nTafflyn, unsigned nZahl, boolean bJa)
{
	u8 z[d::kPaketMax];
	const u8 w[7] = {(u8) nTafflyn, (u8) (nTafflyn >> 8), (u8) (nTafflyn >> 16), (u8) (nTafflyn >> 24), (u8) nZahl, (u8) (nZahl >> 8), (u8) (bJa ? 1 : 0)};
	Senden (z, m_Sitzung.sende (z, m_ID, d::Inhalt::Anfragen, w, sizeof w), m_IP);
	for (unsigned i = 0; i < m_nAnfragen;) if (m_Anfrage[i].nID == nTafflyn) m_Anfrage[i] = m_Anfrage[--m_nAnfragen]; else i++;
}

// ---------------------------------------------------------------- Fernwartung
unsigned CBruecke::Fern (u32 nTafflyn, u8 nWas, const void *pAngaben, unsigned l)
{
	const unsigned t = CTimer::Get ()->GetUptime ();
	if (!m_Sitzung.offen () || l > 600) return 0;
	TFern *F = &m_Fern[0];					// der älteste Platz, laufende nur, wenn sonst nichts geht
	for (TFern &f : m_Fern) if (!f.nNr || (f.nNr < F->nNr && F->nNr)) { F = &f; if (!f.nNr) break; }
	delete [] F->p;
	m_nFern = m_nFern % 60000 + 1;
	*F = {nTafflyn, m_nFern, t, 0, nWas, 0, FALSE, 0};
	u8 w[7 + 600], z[d::kPaketMax];
	w[0] = nTafflyn, w[1] = nTafflyn >> 8, w[2] = nTafflyn >> 16, w[3] = nTafflyn >> 24, w[4] = m_nFern, w[5] = m_nFern >> 8, w[6] = nWas;
	memcpy (w + 7, pAngaben, l);
	Senden (z, m_Sitzung.sende (z, m_ID, d::Inhalt::Fern, w, 7 + l), m_IP);
	return m_nFern;
}
void CBruecke::FernDaten (const u8 *p, unsigned n)
{
	const u32 nID = (u32) p[0] | (u32) p[1] << 8 | (u32) p[2] << 16 | (u32) p[3] << 24, nAb = (u32) p[7] | (u32) p[8] << 8 | (u32) p[9] << 16 | (u32) p[10] << 24;
	const unsigned nNr = p[4] | p[5] << 8;
	for (TFern &F : m_Fern)
	{
		if (F.nNr != nNr || F.nID != nID || F.bFertig) continue;
		F.nSeit = CTimer::Get ()->GetUptime ();
		if (p[6] == 0) return;
		if (p[6] > 2) { F.nLage = p[6], F.bFertig = TRUE; return; }
		const unsigned nMax = FernGrenze (F.nWas);
		p += 12, n -= 12;
		if (!F.p) F.p = new char[nMax + 1];
		if (!F.p || nAb != F.n || F.n + n > nMax) { F.nLage = 4, F.bFertig = TRUE; return; }	// ein Stück fehlt
		memcpy (F.p + F.n, p, n);
		F.p[F.n += n] = 0;
		if (p[-1]) F.nLage = p[-6], F.bFertig = TRUE;
		return;
	}
}
boolean CBruecke::FernFertig (unsigned nNr, u8 *pLage, const u8 **ppDaten, unsigned *pn)
{
	*pLage = 4, *ppDaten = 0, *pn = 0;
	for (TFern &F : m_Fern)
	{
		if (F.nNr != nNr) continue;
		if (!F.bFertig && CTimer::Get ()->GetUptime () - F.nSeit <= 200) return FALSE;
		if (!F.bFertig) F.nLage = 3, F.bFertig = TRUE;
		*pLage = F.nLage, *ppDaten = (const u8 *) F.p, *pn = F.p ? F.n : 0;
		return TRUE;
	}
	return TRUE;	// verdrängt: niemand weiß, was daraus wurde
}

// Messwerte der Tafflyns für die Update-Liste: nur, solange jemand sie ansieht, eins nach dem anderen, jedes alle zehn Minuten.
// Die Antwort sind einige Kilobyte über den Funk, darum nicht öfter
void CBruecke::WerteHolen (unsigned t)
{
	if (m_nWerteNr)
	{
		u8 nLage;
		const u8 *p;
		unsigned n;
		if (!FernFertig (m_nWerteNr, &nLage, &p, &n)) return;
		for (TFern &F : m_Fern)
		{
			if (F.nNr != m_nWerteNr) continue;
			for (TWerte &W : m_TWerte)
			{
				if (W.nID != F.nID || nLage != 1 || !p) continue;
				const ::Json J ((const char *) p);
				const auto Wert = [&J] (const char *k, int nMal) { const char a = J[k]["jetzt"].art (); return a == '-' || (a >= '0' && a <= '9') ? J[k]["jetzt"].zahl () * nMal : (int) updateliste::Ohne; };
				W.nLast = Wert ("last", 10), W.nGrad = Wert ("grad", 10), W.nFrei = Wert ("frei", 1), W.nRSSI = Wert ("empfang", 1), W.nSeit = J["laufzeit"].zahl (updateliste::Ohne);
				W.nUm = t ? t : 1, W.nWieder = t + 600;
			}
			delete [] F.p;
			F = {};
		}
		m_nWerteNr = 0;
		return;
	}
	if (!updateliste::Offen () || !FunkFrei () || m_nSicherNr || m_nAhnenNr) return;
	for (unsigned i = 0; i < m_nGeraete; i++)
	{
		const u32 nID = m_Geraet[i].nID;
		if (!Hoert (nID)) continue;
		TWerte *W = &m_TWerte[0];
		for (TWerte &w : m_TWerte) { if (w.nID == nID) { W = &w; break; } if (w.nWieder < W->nWieder) W = &w; }
		if (W->nID == nID && W->nWieder > t) continue;
		if (W->nID != nID) *W = {}, W->nID = nID;
		W->nWieder = t + 120;		// klappt es nicht, dann wieder
		m_nWerteNr = Fern (nID, 8 /* NestFern::Hardware in nest.hpp */, "", 0);
		return;
	}
}
unsigned CBruecke::Weg (void) const { return m_bGekoppelt && !m_Sitzung.offen () ? CTimer::Get ()->GetUptime () - m_nGehoert : 0; }
void CBruecke::Hinweise (void) const
{
	const unsigned t = CTimer::Get ()->GetUptime ();
	if (!m_Sitzung.offen ()) return;
	for (unsigned i = 0; i < m_nNachbarn; i++)
	{
		const TNachbar &N = m_Nachbar[i];
		if (Zeigbar (N, t) && *N.Name && N.nAkku <= 5 && !(N.nMerkmal & 2) && t - N.nGehoert <= 900) hinweise::AkkuLeer (N.Name, N.nAkku);
		if (Zeigbar (N, t) && *N.Name && N.nMerkmal & 24 && t - N.nGehoert <= 900) hinweise::Beduerfnis (N.Name, (N.nMerkmal & 16) != 0);
	}
	for (unsigned i = 0; i < m_nAnfragen; i++) hinweise::Anfrage (m_Anfrage[i].Name, "%s möchte dich kennenlernen", "Vergleiche die Zahl auf der Startseite");
	for (const TNeuling &x : m_Neuling)
		if (x.nID && !x.nAufnahme && t - x.nGesehen <= 45) hinweise::Anfrage (*x.Name ? x.Name : "Ein Gerät", "%s bittet um Aufnahme", "Vergleiche die Zahl auf der Startseite");
}
void CBruecke::UpdateJson (CString *pZiel)
{
	using namespace updateliste;
	const unsigned t = CTimer::Get ()->GetUptime ();
	const boolean bDa = m_Sitzung.offen ();
	if (m_bGekoppelt)
	{
		TEintrag E ("bruecke", kabeldienst::Istes (m_IP) ? "kabel" : "internet");
		E.ID = "1", E.Name = m_PartnerName, E.Fassung = m_Version, E.bDa = bDa;
		E.Geraet = "Funkbrücke";
		if (!bDa && m_nGehoert) E.nVor = t - m_nGehoert;
		u32 nNeu = Zahl (m_Version) && Zahl (m_Version) < Zahl (TAFFLYN_VERSION) ? Zahl (TAFFLYN_VERSION) : 0;	// Brücken vor 0.5.65 sagen es nicht selbst
		if (const d::HardwareWerte *w = Werte ())
		{
			if (!strncmp (w->chip, "ESP", 3)) E.Geraet.Append (", "), E.Geraet.Append (w->chip);
			if (w->neu) nNeu = w->neu;
			if (w->laedt >= 0) E.Lage = w->laedt >= 100 ? StartetNeu : Laedt, E.nProzent = w->laedt;
			E.nLast = w->last;
			if (w->grad != d::HardwareWerte::kOhneGrad) E.nGrad = w->grad;
			if (w->rssi) E.nRSSI = w->rssi;
		}
		if (bDa) E.nFrei = m_nFrei / 1024, E.nSeit = m_nLaufzeit;
		updateliste::Fassung (&E.Neu, nNeu);
		if (nNeu && E.Lage == Aktuell) E.Lage = Bereit, E.bKnopf = bDa;
		Dazu (pZiel, E);
	}
	boolean bLaeuft = FALSE;
	for (unsigned i = 0; i < m_nGeraete; i++) bLaeuft |= m_Geraet[i].nLage == 2;
	for (unsigned i = 0; i < m_nGeraete; i++)
	{
		const TGeraet &G = m_Geraet[i];
		TEintrag E ("tafflyn", "funk");
		E.ID.Format ("%u", (unsigned) G.nID), E.Name = NameVon (G.nID), E.Geraet = G.Board;
		updateliste::Fassung (&E.Fassung, G.nVersion), updateliste::Fassung (&E.Neu, G.nNeu);
		E.bDa = FALSE;
		for (unsigned k = 0; k < m_nNachbarn; k++)
		{
			const TNachbar &N = m_Nachbar[k];
			if (N.nID != G.nID) continue;
			E.nVor = t - N.nGehoert, E.bDa = bDa && E.nVor <= 120;
			if (N.nAkku <= 100) E.nAkku = N.nAkku, E.bLaedtAkku = (N.nMerkmal & 2) != 0;
			if (N.rssi) E.nRSSI = N.rssi;
		}
		for (const TWerte &W : m_TWerte)
			if (W.nID == G.nID && W.nUm && t - W.nUm < 3600)
			{
				E.nLast = W.nLast, E.nGrad = W.nGrad, E.nFrei = W.nFrei;
				if (W.nSeit != Ohne) E.nSeit = W.nSeit + (int) (t - W.nUm);
				if (E.nRSSI == Ohne) E.nRSSI = W.nRSSI;
			}
		if (bDa && G.nLage == 2) E.Lage = Laedt, E.nProzent = G.nProzent, E.bDa = TRUE;
		else if (G.nLage == 3) E.Lage = bLaeuft ? Wartet : Bereit;
		else if (G.nLage) E.Lage = Bereit;
		E.bKnopf = E.Lage == Bereit && E.bDa && Hoert (G.nID);
		Dazu (pZiel, E);
	}
}

// Fragt die Tafflyns der Reihe nach ihrer Familie, jedes alle sechs Stunden. Ältere Firmware kennt die Frage nicht und sagt nur Nein
boolean CBruecke::FunkFrei (void) const
{
	const unsigned t = CTimer::Get ()->GetUptime ();
	for (const TFern &F : m_Fern) if (F.nNr && !F.bFertig && t - F.nSeit <= 200) return FALSE;	// der Mensch und ein Umzug gehen vor
	for (const TGeraet &G : m_Geraet) if (G.nID && G.nLage == 2) return FALSE;			// ein Update braucht den Funk für sich
	return m_Sitzung.offen ();
}
unsigned CBruecke::FuersLernen (Lernwesen *pZiel, unsigned nMax) const
{
	unsigned n = 0;
	for (unsigned i = 0; i < m_nNachbarn && n < nMax && m_Sitzung.offen (); i++)
		for (unsigned k = 0; k < m_nBewohner; k++)
			if (m_Nachbar[i].nID && m_Bewohner[k].nID == m_Nachbar[i].nID) { pZiel[n++] = {m_Nachbar[i].nID, m_Nachbar[i].Name[0] ? m_Nachbar[i].Name : "Tafflyn", (m_Nachbar[i].nMerkmal & 1) != 0}; break; }
	return n;
}
void CBruecke::Ahnen (unsigned t)
{
	if (m_nAhnenNr)
	{
		for (TFern &F : m_Fern)
		{
			if (F.nNr != m_nAhnenNr) continue;
			if (!F.bFertig && t - F.nSeit <= 200) return;
			if (F.bFertig && F.nLage == 1 && F.p) stammbaum::Merken (F.p, F.n);
			else if (!F.bFertig || F.nLage != 2) for (TAhnen &a : m_Ahnen) if (a.nID == F.nID) a.nWieder = t + 600;	// nicht erreicht, bald noch einmal
			delete [] F.p;
			F = {};
		}
		m_nAhnenNr = 0;
	}
	for (const TFern &F : m_Fern) if (F.nNr && !F.bFertig && t - F.nSeit <= 200) return;	// der Mensch geht vor
	for (unsigned i = 0; i < m_nNachbarn; i++)
	{
		const u32 nID = m_Nachbar[i].nID;
		unsigned k = 0;
		while (k < m_nBewohner && m_Bewohner[k].nID != nID) k++;
		if (!nID || k == m_nBewohner) continue;
		TAhnen *A = m_Ahnen;
		for (TAhnen &a : m_Ahnen) { if (a.nID == nID) { A = &a; break; } if (a.nWieder < A->nWieder) A = &a; }
		if (A->nID == nID && A->nWieder > t) continue;
		*A = {nID, t + 6 * 3600};
		m_nAhnenNr = Fern (nID, 18 /* NestFern::Ahnen in nest.hpp */, "", 0);
		return;
	}
}
// Holt von jedem bekannten Tafflyn in Reichweite seinen neuesten Stand, eins nach dem anderen, alle sechs Stunden und am Ladekabel jede Stunde
void CBruecke::Sichern (unsigned t)
{
	if (m_nSicherNr)
	{
		u8 nLage;
		const u8 *p;
		unsigned n;
		if (!FernFertig (m_nSicherNr, &nLage, &p, &n)) return;
		for (TFern &F : m_Fern)
		{
			if (F.nNr != m_nSicherNr) continue;
			const boolean bGut = nLage == 1 && !*lager::Nimm (p, n, F.nID, FALSE);
			for (TPause &a : m_SicherPause) if (a.nID == F.nID) a.nWieder = bGut ? 0 : t + (nLage == 2 ? 3600 : 600);	// 2: Dort wartet noch ein Ei, oder ihm fehlt gerade Speicher
			delete [] F.p;
			F = {};
		}
		m_nSicherNr = 0;
		return;
	}
	if (!FunkFrei ()) return;
	for (unsigned i = 0; i < m_nNachbarn; i++)
	{
		const TNachbar &N = m_Nachbar[i];
		unsigned k = 0;
		while (k < m_nBewohner && m_Bewohner[k].nID != N.nID) k++;
		if (!N.nID || k == m_nBewohner || !lager::Faellig (N.nID, N.nMerkmal & 2)) continue;
		TPause *A = m_SicherPause;
		for (TPause &a : m_SicherPause) { if (a.nID == N.nID) { A = &a; break; } if (a.nWieder < A->nWieder) A = &a; }
		if (A->nID == N.nID && A->nWieder > t) continue;
		*A = {N.nID, t + 600};
		m_nSicherNr = Fern (N.nID, 7 /* NestFern::Vollsicherung in nest.hpp */, "", 0);
		return;
	}
}
void CBruecke::FernJson (unsigned nNr, CString *pZiel)
{
	for (TFern &F : m_Fern)
	{
		if (!nNr || F.nNr != nNr) continue;
		const unsigned nHer = CTimer::Get ()->GetUptime () - F.nSeit;
		if (!F.bFertig && nHer > 200) F.nLage = 3, F.bFertig = TRUE;	// die Brücke gibt vorher auf, hier ist sie wohl weg
		CString T;
		T.Format ("{\"lage\":%u,\"fertig\":%s,\"da\":%u,\"antwort\":", F.nLage, F.bFertig ? "true" : "false", F.n);
		pZiel->Append (T);
		if (F.nWas == 7) { pZiel->Append ("\"\"}"); return; }	// das Gedächtnis eines Tafflyns geht niemanden im Browser etwas an
		if (F.bFertig && F.nLage == 1 && F.nWas != 2 && F.nWas != 6 && F.n && *F.p == '{') pZiel->Append (F.p);	// schon JSON
		else JsonText (pZiel, F.bFertig && F.p ? F.p : "");
		pZiel->Append ("}");
		return;
	}
	pZiel->Append ("{\"lage\":6,\"fertig\":true,\"da\":0,\"antwort\":\"\"}");
}

void CBruecke::Nachsehen (void)
{
	u8 z[d::kPaketMax];
	Senden (z, m_Sitzung.sende (z, m_ID, d::Inhalt::Nachsehen, "", 0), m_IP);
}

boolean CBruecke::Licht (const u8 Wahl[3], u8 nProbe)
{
	if (!m_Sitzung.offen ()) return FALSE;
	const u8 Was[4] = {Wahl[0], Wahl[1], Wahl[2], nProbe};
	u8 z[d::kPaketMax];
	for (unsigned i = 0; i < 2; i++)	// die Leitung quittiert nicht, ein Paket darf verlorengehen
	{
		const unsigned n = m_Sitzung.sende (z, m_ID, d::Inhalt::Licht, Was, sizeof Was);
		if (!n) return FALSE;
		Senden (z, n, m_IP);
	}
	return TRUE;
}

boolean CBruecke::Neustart (boolean bWerk)
{
	if (!m_Sitzung.offen ()) return FALSE;
	const u8 Was[4] = {(u8) (bWerk ? 2 : 1), 0xA5, 0xA5, 0xA5};
	u8 z[d::kPaketMax];
	for (unsigned i = 0; i < 3; i++)	// die Leitung quittiert nicht, ein Paket darf verlorengehen
	{
		const unsigned n = m_Sitzung.sende (z, m_ID, d::Inhalt::Neustart, Was, sizeof Was);
		if (!n) return FALSE;
		Senden (z, n, m_IP);
	}
	CLogger::Get ()->Write (Von, LogNotice, bWerk ? "Bruecke wird zurueckgesetzt" : "Bruecke startet neu");
	if (bWerk) Trennen ();	// sie kennt uns danach nicht mehr
	return TRUE;
}

boolean CBruecke::Meldung (const char *pText)
{
	u8 z[d::kPaketMax];
	const unsigned n = m_Sitzung.sende (z, m_ID, d::Inhalt::Meldung, pText, strlen (pText));
	Senden (z, n, m_IP);
	return n > 0;
}

void CBruecke::WerteJson (CString *pZiel)
{
	const boolean bDa = m_Sitzung.offen ();
	CString T, IP;
	const boolean bKabel = kabeldienst::Istes (m_IP);
	const CIPAddress &Wo = bKabel ? m_WlanIP : m_IP;	// am Kabel ihre Adresse im WLAN, dort steht ihre Seite
	if (Wo.IsSet ()) Wo.Format (&IP);
	T.Format ("\"gekoppelt\":%s,\"da\":%s,\"ohnedisplay\":%s,\"verbunden\":%u,\"kleinster\":%u,\"kanal\":%u,\"seit\":%u,\"ip\":\"%s\",\"amkabel\":%s,\"name\":", m_bGekoppelt ? "true" : "false", bDa ? "true" : "false", m_bOhneDisplay ? "true" : "false",
		  bDa ? CTimer::Get ()->GetUptime () - m_nVerbunden : 0, bDa ? (unsigned) m_nKleinster : 0, bDa ? m_nKanal : 0, (unsigned) m_nLaufzeit, bDa ? (const char *) IP : "", bDa && bKabel ? "true" : "false");
	pZiel->Append (T);
	JsonText (pZiel, m_PartnerName);
	pZiel->Append (",\"version\":");
	JsonText (pZiel, bDa ? m_Version : "");
	if (const d::HardwareWerte *w = Werte ())
	{
		T.Format (",\"hart\":{\"chip\":\"%s\",\"kerne\":%u,\"mhz\":%u,\"flash\":%u,\"programm\":%u,\"platz\":%u,\"psram\":%u,\"psramfrei\":%u,\"block\":%u,\"mac\":\"%02x:%02x:%02x:%02x:%02x:%02x\",\"start\":%u,\"gedrosselt\":%u,\"misstgrad\":%s,\"sende\":%d,\"fehler\":%u}",
			  !strncmp (w->chip, "ESP", 3) && !strchr (w->chip, '"') && !strchr (w->chip, '\\') ? w->chip : "ESP", w->kerne, w->mhz, w->flash, w->programm, w->platz, (unsigned) w->psram, (unsigned) w->psramFrei, (unsigned) w->block,
			  w->mac[0], w->mac[1], w->mac[2], w->mac[3], w->mac[4], w->mac[5], w->start, w->gedrosselt, w->grad != d::HardwareWerte::kOhneGrad ? "true" : "false", w->sende, (unsigned) w->fehler);
		pZiel->Append (T);
		if (w->leds)
		{
			T.Format (",\"leds\":%u,\"led\":[%u,%u,%u]", w->leds, w->led[0], w->led[1], w->led[2]);
			pZiel->Append (T);
		}
	}
	pZiel->Append (",\"hoert\":[");
	const unsigned nUhr = CTimer::Get ()->GetUptime ();
	const char *pVor = "[";
	for (unsigned i = 0; bDa && i < m_nNachbarn; i++)
	{
		if (!Zeigbar (m_Nachbar[i], nUhr)) continue;
		pZiel->Append (pVor);
		pVor = ",[";
		JsonText (pZiel, m_Nachbar[i].Name);
		T.Format (",%d,%u]", m_Nachbar[i].rssi, nUhr - m_Nachbar[i].nGehoert);
		pZiel->Append (T);
	}
	pZiel->Append ("]");
}

void CBruecke::Json (CString *pZiel)
{
	CString T;
	pZiel->Append ("\"funde\":[");
	for (unsigned i = 0; i < m_nFunde; i++)
	{
		char h[13];
		CString IP;
		Hex (h, m_Fund[i].ID, 6);
		if (kabeldienst::Istes (m_Fund[i].IP)) IP = "am Kabel"; else m_Fund[i].IP.Format (&IP);
		T.Format ("%s{\"id\":\"%s\",\"ip\":\"%s\",\"frei\":%s,\"name\":", i ? "," : "", h, (const char *) IP, m_Fund[i].Hier.gekoppelt ? "false" : "true");
		pZiel->Append (T);
		JsonText (pZiel, m_Fund[i].Hier.name);
		pZiel->Append (",\"board\":");
		JsonText (pZiel, m_Fund[i].Hier.board);
		pZiel->Append (",\"version\":");
		JsonText (pZiel, m_Fund[i].Hier.version);
		pZiel->Append ("}");
	}
	boolean bOhne = m_bOhneDisplay;
	if (m_Kopplung != Ruhe)
		for (unsigned i = 0; i < m_nFunde; i++) if (!memcmp (m_Fund[i].ID, m_NeuID, 6)) bOhne = !strncmp (m_Fund[i].Hier.board, "bruecke-esp32", 13);
	pZiel->Append (bOhne ? "],\"ohnedisplay\":true" : "],\"ohnedisplay\":false");
	CString Wo;
	if (m_Kopplung != Ruhe) m_NeuIP.Format (&Wo);
	T.Format (",\"brueckenip\":\"%s\",\"anfragen\":[", (const char *) Wo);
	pZiel->Append (T);
	for (unsigned i = 0; m_Sitzung.offen () && i < m_nAnfragen; i++)
	{
		T.Format ("%s{\"id\":%u,\"zahl\":\"%04u\",\"name\":", i ? "," : "", (unsigned) m_Anfrage[i].nID, m_Anfrage[i].nZahl);
		pZiel->Append (T);
		JsonText (pZiel, m_Anfrage[i].Name);
		pZiel->Append ("}");
	}
	pZiel->Append ("]");
	T.Format (",\"koppelt\":%u,\"zahl\":\"%06u\",\"ich\":%s,\"hinweis\":", (unsigned) m_Kopplung, m_Kopplung == Vergleich ? (unsigned) d::zahl (m_Neu) : 0u, m_bMenschJa ? "true" : "false");
	pZiel->Append (T);
	JsonText (pZiel, m_pHinweis);
	char WLAN[33] = "";
	if (!m_Sitzung.offen ()) brueckensuche::WlanName (WLAN);
	T.Format (",\"einrichtung\":{\"lage\":%u,\"kann\":%s,\"wlan\":", (unsigned) m_Holen, brueckensuche::Kann () ? "true" : "false");
	pZiel->Append (T);
	JsonText (pZiel, WLAN);
	pZiel->Append (",\"text\":");
	JsonText (pZiel, m_pHolenText);
	pZiel->Append ("}");
	kabeldienst::Json (pZiel);
	T.Format (",\"gekoppelt\":%s,\"verbunden\":%s,\"partner\":", m_bGekoppelt ? "true" : "false", m_Sitzung.offen () ? "true" : "false");
	pZiel->Append (T);
	JsonText (pZiel, m_PartnerName);
	pZiel->Append (",\"brueckenversion\":");
	JsonText (pZiel, m_Sitzung.offen () ? m_Version : "");
	T.Format (",\"frei\":%u,\"kleinster\":%u,\"laufzeit\":%u,\"kanal\":%u,\"pakete\":%u,\"nachbarn\":[", (unsigned) m_nFrei, (unsigned) m_nKleinster, (unsigned) m_nLaufzeit, (unsigned) m_nKanal, (unsigned) m_nPakete);
	pZiel->Append (T);
	const unsigned nUhr = CTimer::Get ()->GetUptime ();
	boolean bErster = TRUE;
	for (unsigned i = 0; i < m_nNachbarn; i++)
	{
		if (!Zeigbar (m_Nachbar[i], nUhr)) continue;
		T.Format ("%s{\"rssi\":%d,\"her\":%u,\"name\":", bErster ? "" : ",", (int) m_Nachbar[i].rssi, nUhr - m_Nachbar[i].nGehoert);
		bErster = FALSE;
		pZiel->Append (T);
		JsonText (pZiel, m_Nachbar[i].Name);
		T.Format (",\"akku\":%d,\"dunkel\":%s,\"schlaeft\":%s,\"laedt\":%s,\"art\":%u,\"tut\":", m_Nachbar[i].nAkku > 100 ? -1 : (int) m_Nachbar[i].nAkku, m_Nachbar[i].nMerkmal & 4 ? "true" : "false", m_Nachbar[i].nMerkmal & 1 ? "true" : "false", m_Nachbar[i].nMerkmal & 2 ? "true" : "false", (unsigned) m_Nachbar[i].nArt);
		pZiel->Append (T);
		JsonText (pZiel, m_Nachbar[i].Tut);
		pZiel->Append (",\"gedanke\":");
		JsonText (pZiel, m_Nachbar[i].Gedanke);
		T.Format (",\"id\":%u,\"bild\":\"", m_Nachbar[i].nID);
		pZiel->Append (T);
		if (m_Nachbar[i].nBild) BildText (pZiel, m_Nachbar[i].Bild, m_Nachbar[i].nBild);
		else for (unsigned k = 0; k < m_nBewohner; k++)	// die Brücke kennt sein Aussehen noch nicht, das Buch schon
			if (m_Bewohner[k].nID == m_Nachbar[i].nID && m_Bewohner[k].nBild) { BildText (pZiel, m_Bewohner[k].Bild, m_Bewohner[k].nBild); break; }
		pZiel->Append ("\"");
		for (unsigned k = 0; k < m_nBewohner; k++) if (m_Bewohner[k].nID == m_Nachbar[i].nID && m_Bewohner[k].bGross) pZiel->Append (",\"gross\":true");
		for (const TRegung &r : m_Regung)
		{
			if (!r.nID || r.nID != m_Nachbar[i].nID) continue;
			const u64 t = CTimer::GetClockTicks64 ();
			T.Format (",\"tutms\":%u", (unsigned) ((t - r.nTutAb) / 1000));
			pZiel->Append (T);
			if (!r.nNr || t - r.nAb > 30000000) continue;
			T.Format (",\"regungnr\":%u,\"regungms\":%u,\"regung\":", (unsigned) r.nNr, (unsigned) ((t - r.nAb) / 1000));
			pZiel->Append (T);
			JsonText (pZiel, r.Was);
		}
		pZiel->Append ("}");
	}
	if (CBesuch::Get ()) CBesuch::Get ()->NachbarnJson (pZiel, bErster);
	badgedienst::NachbarnJson (pZiel);
	pZiel->Append ("],\"neulinge\":[");
	const char *pTrenner = "";
	const unsigned nJetzt = CTimer::Get ()->GetUptime ();
	for (const TNeuling &x : m_Neuling)	// auch noch zwei Minuten nach der Aufnahme, dann ist es still, weil es im WLAN ist
	{
		if (!x.nID || !m_Sitzung.offen () || nJetzt - x.nGesehen > (x.nAufnahme ? 120u : 45u)) continue;
		T.Format ("%s{\"id\":%u,\"rssi\":%d,\"zahl\":\"%04u\",\"her\":%u,\"aufnahme\":%d,\"art\":", pTrenner, x.nID, (int) x.nRSSI, (unsigned) x.nZahl, nJetzt - x.nGesehen, x.nAufnahme ? (int) (nJetzt - x.nAufnahme) : -1);
		pZiel->Append (T);
		JsonText (pZiel, x.Art);
		pZiel->Append (",\"name\":");
		JsonText (pZiel, x.Name);
		pZiel->Append ("}");
		pTrenner = ",";
	}
	T.Format ("],\"tafflynneu\":%u,\"tafflyngeprueft\":%d,\"geraete\":[", (unsigned) m_nNeueste, m_nGeprueftVor == 0xFFFFFFFF ? -1 : (int) m_nGeprueftVor);
	pZiel->Append (T);
	for (unsigned i = 0; m_Sitzung.offen () && i < m_nGeraete; i++)
	{
		const TGeraet &G = m_Geraet[i];
		T.Format ("%s{\"id\":%u,\"version\":%u,\"neu\":%u,\"lage\":%u,\"prozent\":%u,\"name\":", i ? "," : "", G.nID, G.nVersion, G.nNeu, (unsigned) G.nLage, (unsigned) G.nProzent);
		pZiel->Append (T);
		JsonText (pZiel, NameVon (G.nID));
		pZiel->Append (",\"board\":");
		JsonText (pZiel, G.Board);
		pZiel->Append ("}");
	}
	pZiel->Append ("]");
}
