// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
#include "bruecke.h"
#include "tafflynruf.h"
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
:	m_pNetz (pNetz), m_pSocket (0), m_nFunde (0), m_bGekoppelt (FALSE), m_PartnerName (), m_Schluessel (), m_Kopplung (Ruhe), m_nKopplungSeit (0),
	m_pHinweis (""), m_bMenschJa (FALSE), m_bBrueckeJa (FALSE), m_nGehoert (0), m_nLetzteSuche (0), m_nLetzterGruss (0), m_nLetzterTakt (0),
	m_nFrei (0), m_nKleinster (0), m_nLaufzeit (0), m_nPakete (0), m_nKanal (0), m_nNachbarn (0)
{
	SetName ("bruecke");
	pNetz->GetNetDeviceLayer ()->GetMACAddress ()->CopyTo (m_ID);
	FIL f;
	UINT n = 0;
	TGemerkt g;
	if (f_open (&f, KOPPLUNG, FA_READ) != FR_OK) return;
	if (f_read (&f, &g, sizeof g, &n) == FR_OK && n == sizeof g && !memcmp (g.Art, "TDB1", 4))
	{
		m_bGekoppelt = TRUE;
		memcpy (m_Partner, g.Partner, 6);
		memcpy (m_PartnerName, g.Name, sizeof m_PartnerName - 1);
		memcpy (m_Schluessel.k, g.Schluessel, 32);
		m_Sitzung.setze (m_Schluessel, true);
	}
	f_close (&f);
}

void CBruecke::Senden (const u8 *p, unsigned n, const CIPAddress &rAn) { if (n) m_pSocket->SendTo (p, n, MSG_DONTWAIT, rAn, d::kPort); }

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
		if (n > 0) Empfangen (p, n, IP);
		Takt (CTimer::Get ()->GetUptime ());
	}
}

void CBruecke::Takt (unsigned t)
{
	if (t == m_nLetzterTakt) return;
	m_nLetzterTakt = t;
	u8 z[d::kPaketMax];
	if (m_Sitzung.offen () && t - m_nGehoert > 20) { m_Sitzung.schliesse (); m_nNachbarn = 0; CLogger::Get ()->Write (Von, LogNotice, "Bruecke antwortet nicht mehr"); }
	// Lebenszeichen: Daran merkt die Brücke, dass wir noch da sind
	if (m_Sitzung.offen () && t % 5 == 0) { u8 r[d::kPaketMax]; Senden (r, m_Sitzung.sende (r, m_ID, d::Inhalt::Stand, "", 0), m_IP); }
	if (m_Sitzung.offen () && t % 5 == 1 && CSprachDienst::Get ()) { const u8 a = CSprachDienst::Get ()->NimmtBefehle (); Senden (z, m_Sitzung.sende (z, m_ID, d::Inhalt::Sprache, &a, 1), m_IP); }
	// Solange etwas fehlt, alle 5 s rufen, sonst jede Minute, damit die Liste stimmt
	if (!m_nLetzteSuche || t - m_nLetzteSuche >= (m_Sitzung.offen () ? 60u : 5u))
	{
		m_nLetzteSuche = t;
		CIPAddress Alle;
		Alle.SetBroadcast ();
		Senden (z, d::baue (z, d::Art::Suche, m_ID), Alle);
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

void CBruecke::Empfangen (const u8 *p, unsigned n, const CIPAddress &rVon)
{
	d::Paket P;
	if (!d::lies (p, n, P) || !memcmp (P.von, m_ID, 6)) return;
	const unsigned t = CTimer::Get ()->GetUptime ();
	const boolean bPartner = m_bGekoppelt && !memcmp (P.von, m_Partner, 6);
	const boolean bNeu = m_Kopplung != Ruhe && !memcmp (P.von, m_NeuID, 6);
	u8 z[d::kPaketMax];
	switch (P.art)
	{
	case d::Art::Hier: {
		d::Hier H;
		if (!d::liesHier (P, H)) return;
		unsigned i = 0;
		while (i < m_nFunde && memcmp (m_Fund[i].ID, P.von, 6)) i++;
		if (i == sizeof m_Fund / sizeof m_Fund[0]) return;
		if (i == m_nFunde) { m_nFunde++; memcpy (m_Fund[i].ID, P.von, 6); }
		m_Fund[i].IP = rVon; m_Fund[i].nGesehen = t; m_Fund[i].Hier = H;
		if (bPartner && !m_Sitzung.offen ()) m_IP = rVon;
		break; }
	case d::Art::PubB:
		if (!bNeu || m_Kopplung != WartetPubB || P.n != 32) return;
		if (!d::vereinbare (m_Neu, m_Geheim, P.daten, m_ID, m_NeuID, m_Pub, P.daten)) return;
		m_Kopplung = Vergleich;
		Senden (z, d::baue (z, d::Art::PubP, m_ID, m_Pub, 32), rVon);
		break;
	case d::Art::Ja:
		if (!bNeu || m_Kopplung != Vergleich || !d::jaGilt (P, m_Neu)) return;
		m_bBrueckeJa = TRUE;
		PruefeFertig ();
		break;
	case d::Art::Nein:
		if (bNeu) { m_Kopplung = Ruhe; m_pHinweis = "An der Brücke abgelehnt."; }
		break;
	case d::Art::Willkommen:
		if (bPartner && m_Sitzung.nimmWillkommen (P)) { m_IP = rVon; m_nGehoert = t; CLogger::Get ()->Write (Von, LogNotice, "Verbunden mit %s", m_PartnerName); }
		break;
	case d::Art::Daten: {
		d::Inhalt i;
		const u8 *pInhalt;
		size_t nInhalt;
		if (!bPartner || !m_Sitzung.empfange (p, n, P, i, pInhalt, nInhalt)) return;
		m_nGehoert = t;
		m_IP = rVon;
		Daten (i, pInhalt, nInhalt);
		break; }
	default: break;
	}
}

void CBruecke::Daten (d::Inhalt i, const u8 *p, unsigned n)
{
	auto zahl = [] (const u8 *q) { return (u32) q[0] | (u32) q[1] << 8 | (u32) q[2] << 16 | (u32) q[3] << 24; };
	if (i == d::Inhalt::Stand && n >= 13) m_nFrei = zahl (p), m_nKleinster = zahl (p + 4), m_nLaufzeit = zahl (p + 8), m_nKanal = p[12], m_bOhneDisplay = n >= 15 && p[14] & 1;
	if (i == d::Inhalt::Stand && n >= 15 && n - 15 < sizeof m_Version) memcpy (m_Version, p + 15, n - 15), m_Version[n - 15] = 0;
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
	if (i == d::Inhalt::Leben && n >= 6 && p[0] < m_nNachbarn)
	{
		TNachbar &N = m_Nachbar[p[0]];
		const unsigned a = p[4], b = 5 + a < n ? p[5 + a] : 255;
		if (a < sizeof N.Tut && b < sizeof N.Gedanke && 6 + a + b == n)
		{
			N.nAkku = p[1], N.nMerkmal = p[2], N.nArt = p[3];
			memcpy (N.Tut, p + 5, a), N.Tut[a] = 0;
			memcpy (N.Gedanke, p + 6 + a, b), N.Gedanke[b] = 0;
		}
	}
	else if (i == d::Inhalt::FunkRein)
	{
		m_nPakete++;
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
	else if (i == d::Inhalt::Nachbarn)
	{
		m_nNachbarn = 0;
		for (unsigned k = 0; k + 3 <= n && m_nNachbarn < sizeof m_Nachbar / sizeof m_Nachbar[0];)
		{
			const unsigned l = p[k+2];
			if (l > 24 || k + 3 + l > n) break;
			TNachbar &N = m_Nachbar[m_nNachbarn++];
			N.rssi = (s8) p[k]; N.nHer = p[k+1];
			memcpy (N.Name, p + k + 3, l);
			N.Name[l] = 0;
			N.nAkku = 255, N.nMerkmal = N.nArt = 0, N.Tut[0] = N.Gedanke[0] = 0;
			k += 3 + l;
		}
	}
}

boolean CBruecke::Koppeln (const char *pKennung)
{
	char h[13];
	for (unsigned i = 0; i < m_nFunde; i++)
	{
		Hex (h, m_Fund[i].ID, 6);
		if (strcmp (h, pKennung)) continue;
		memcpy (m_NeuID, m_Fund[i].ID, 6);
		m_NeuIP = m_Fund[i].IP;
		ZufallsBytes (m_Geheim, 32);
		x25519Basis (m_Pub, m_Geheim);
		m_Kopplung = WartetPubB;
		m_nKopplungSeit = CTimer::Get ()->GetUptime ();
		m_bMenschJa = m_bBrueckeJa = FALSE;
		m_pHinweis = "";
		u8 f[32], z[d::kPaketMax];
		d::festlegung (f, m_Pub);
		Senden (z, d::baue (z, d::Art::Fest, m_ID, f, 32), m_NeuIP);
		return TRUE;
	}
	return FALSE;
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
	FIL f;
	UINT n = 0;
	boolean bGut = f_open (&f, KOPPLUNG, FA_WRITE | FA_CREATE_ALWAYS) == FR_OK;
	if (bGut) { bGut = f_write (&f, &g, sizeof g, &n) == FR_OK && n == sizeof g; bGut = f_close (&f) == FR_OK && bGut; }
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
	if (m_Kopplung != Ruhe)
	{
		u8 z[d::kKopf];
		Senden (z, d::baue (z, d::Art::Nein, m_ID), m_NeuIP);
		m_Kopplung = Ruhe;
		return;
	}
	m_Sitzung.schliesse ();
	m_bGekoppelt = FALSE;
	m_nNachbarn = 0;
	m_IP = CIPAddress ();
	f_unlink (KOPPLUNG);
}

boolean CBruecke::Funk (const u8 *p, unsigned n)
{
	u8 z[d::kPaketMax];
	const unsigned l = m_Sitzung.sende (z, m_ID, d::Inhalt::FunkRaus, p, n);
	Senden (z, l, m_IP);
	return l > 0;
}

void CBruecke::SchluesselBitte (u32 nTafflyn)
{
	u8 z[d::kPaketMax];
	const u8 w[4] = {(u8) nTafflyn, (u8) (nTafflyn >> 8), (u8) (nTafflyn >> 16), (u8) (nTafflyn >> 24)};
	Senden (z, m_Sitzung.sende (z, m_ID, d::Inhalt::Sprache, w, 4), m_IP);
}

void CBruecke::Bekannt (u32 nTafflyn, unsigned nZahl, boolean bJa)
{
	u8 z[d::kPaketMax];
	const u8 w[7] = {(u8) nTafflyn, (u8) (nTafflyn >> 8), (u8) (nTafflyn >> 16), (u8) (nTafflyn >> 24), (u8) nZahl, (u8) (nZahl >> 8), (u8) (bJa ? 1 : 0)};
	Senden (z, m_Sitzung.sende (z, m_ID, d::Inhalt::Anfragen, w, sizeof w), m_IP);
	for (unsigned i = 0; i < m_nAnfragen;) if (m_Anfrage[i].nID == nTafflyn) m_Anfrage[i] = m_Anfrage[--m_nAnfragen]; else i++;
}

void CBruecke::Nachsehen (void)
{
	u8 z[d::kPaketMax];
	Senden (z, m_Sitzung.sende (z, m_ID, d::Inhalt::Nachsehen, "", 0), m_IP);
}

boolean CBruecke::Meldung (const char *pText)
{
	u8 z[d::kPaketMax];
	const unsigned n = m_Sitzung.sende (z, m_ID, d::Inhalt::Meldung, pText, strlen (pText));
	Senden (z, n, m_IP);
	return n > 0;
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
		m_Fund[i].IP.Format (&IP);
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
	T.Format (",\"gekoppelt\":%s,\"verbunden\":%s,\"partner\":", m_bGekoppelt ? "true" : "false", m_Sitzung.offen () ? "true" : "false");
	pZiel->Append (T);
	JsonText (pZiel, m_PartnerName);
	pZiel->Append (",\"brueckenversion\":");
	JsonText (pZiel, m_Sitzung.offen () ? m_Version : "");
	T.Format (",\"frei\":%u,\"kleinster\":%u,\"laufzeit\":%u,\"kanal\":%u,\"pakete\":%u,\"nachbarn\":[", (unsigned) m_nFrei, (unsigned) m_nKleinster, (unsigned) m_nLaufzeit, (unsigned) m_nKanal, (unsigned) m_nPakete);
	pZiel->Append (T);
	for (unsigned i = 0; i < m_nNachbarn; i++)
	{
		T.Format ("%s{\"rssi\":%d,\"her\":%u,\"name\":", i ? "," : "", (int) m_Nachbar[i].rssi, (unsigned) m_Nachbar[i].nHer);
		pZiel->Append (T);
		JsonText (pZiel, m_Nachbar[i].Name);
		T.Format (",\"akku\":%d,\"schlaeft\":%s,\"laedt\":%s,\"art\":%u,\"tut\":", m_Nachbar[i].nAkku > 100 ? -1 : (int) m_Nachbar[i].nAkku, m_Nachbar[i].nMerkmal & 1 ? "true" : "false", m_Nachbar[i].nMerkmal & 2 ? "true" : "false", (unsigned) m_Nachbar[i].nArt);
		pZiel->Append (T);
		JsonText (pZiel, m_Nachbar[i].Tut);
		pZiel->Append (",\"gedanke\":");
		JsonText (pZiel, m_Nachbar[i].Gedanke);
		pZiel->Append ("}");
	}
	pZiel->Append ("]");
}
