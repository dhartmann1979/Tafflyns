// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
#include "funkradio.h"
#include "bruecke.h"
#include "kernel.h"
#include "moduldienst.h"
#include "modulschalter.h"
#include "zustand.h"
#include <circle/logger.h>
#include <circle/net/netsubsystem.h>
#include <circle/sched/scheduler.h>
#include <circle/timer.h>
#include <circle/util.h>

#define DATEI SD "/module/funkradio.txt"
static const char Von[] = "funkradio";
CFunkRadio *CFunkRadio::s_pIch = 0;
static u32 Ms (void) { return CTimer::GetClockTicks64 () / 1000; }
static void Schlaf (unsigned n) { CScheduler::Get ()->MsSleep (n); }

class CFunkTakt : public CTask
{
public:
	CFunkTakt (CFunkRadio *p) : CTask (0x10000), m_p (p) { SetName ("funktakt"); }
	void Run (void) override { m_p->Takt (); }
private:
	CFunkRadio *m_p;
};

static u32 Kennung (CNetSubSystem *pNetz)	// eine eigene, wie sie auch Tafflyns haben
{
	u8 m[6];
	u32 h = 2166136261u;
	pNetz->GetNetDeviceLayer ()->GetMACAddress ()->CopyTo (m);
	for (u8 b : m) h = (h ^ b) * 16777619u;
	return h ? h : 1;
}

void CFunkRadio::Starten (CNetSubSystem *pNetz) { if (!s_pIch) s_pIch = new CFunkRadio (pNetz), new CFunkTakt (s_pIch); }
CFunkRadio::CFunkRadio (CNetSubSystem *pNetz)
:	CTask (0x10000), m_Netz (pNetz), m_Tls (m_Netz), m_Sender (Kennung (pNetz), [] (void *, const uint8_t *p, size_t n) { return (bool) (CBruecke::Get () && CBruecke::Get ()->Funk (p, n)); }, 0),
	m_pVorrat (0), m_nEin (0), m_nAus (0), m_nAuftrag (0), m_nStrom (0), m_bAn (TRUE), m_bSpielt (FALSE), m_Url (), m_nKbit (0), m_pFehler (""), m_Titel ()
{
	SetName (Von);
	Laden ();
}
void CFunkRadio::Laden (void)			// an oder aus, dann die Adresse
{
	char t[260];
	t[DateiLesen (DATEI, t, sizeof t - 1)] = 0;
	if (t[0] != '0' && t[0] != '1') return;
	m_bAn = t[0] == '1';
	if (char *e = strchr (t, '\n')) *e = 0;
	if (t[1] == ' ') kopiere (m_Url, sizeof m_Url, t + 2);
}
boolean CFunkRadio::Sichern (void)
{
	CString T;
	T.Format ("%u %s\n", m_bAn ? 1 : 0, m_Url);
	return DateiSchreiben (DATEI, (const char *) T, T.GetLength ());
}
boolean CFunkRadio::Bietet (void) const { return m_bAn && modul::An (modul::Radio) && CModulDienst::Get () && CModulDienst::Get ()->DasRadio ().n; }
boolean CFunkRadio::Hoert (void) const { return Bietet () && CBruecke::Get () && CBruecke::Get ()->Offen () && m_Sender.Zuhoerer (Ms ()); }
boolean CFunkRadio::Funk (const u8 *p, unsigned n)
{
	if (!m_Sender.Empfang (p, n, Ms ())) return FALSE;
	if (m_Sender.Weiter ())
	{
		const Radio &r = CModulDienst::Get ()->DasRadio ();
		int i = 0;
		while (i < r.n && strcmp (r.sender[i].url, m_Url)) i++;
		if (r.n) Setzen (m_bAn, i >= r.n ? (r.n > 1 ? 1 : 0) : (i + 1) % r.n);
	}
	return TRUE;
}
const char *CFunkRadio::Setzen (boolean bAn, int nSender)
{
	const Radio &r = CModulDienst::Get ()->DasRadio ();
	if (nSender >= r.n) return "Diesen Sender gibt es nicht mehr.";
	m_bAn = bAn;
	if (nSender >= 0 && strcmp (m_Url, r.sender[nSender].url)) strcpy (m_Url, r.sender[nSender].url), m_nAuftrag++;
	return Sichern () ? "" : "Die SD-Karte nimmt nichts an.";
}

// ---------------------------------------------------------------- Takt: alle 25 ms ein Paket
void CFunkRadio::Takt (void)
{
	static s16 Ton[funkton::Werte + 2 * funkton::Wandler::Max];
	unsigned nTon = 0, nStrom = 0;
	u64 nDran = 0;
	char Gruppe[65] = "";
	while (1)
	{
		Schlaf (m_bSpielt ? 4 : 20);
		CBruecke *pB = CBruecke::Get ();
		if (!pB || !pB->Offen ()) { m_bSpielt = FALSE; continue; }
		if (strcmp (Gruppe, pB->Gruppe ())) strcpy (Gruppe, pB->Gruppe ()), m_Sender.Gruppe (Gruppe);
		m_Sender.Takt (Ms ());
		if (nStrom != m_nStrom) nStrom = m_nStrom, m_bSpielt = FALSE, nTon = 0, m_Wandler.Leeren ();
		const unsigned nDa = m_nEin - m_nAus;
		if (!m_bSpielt)
		{
			if (!Hoert () || nDa < (m_nKbit ? m_nKbit : 128) * Vorlauf / 8) continue;
			m_bSpielt = TRUE;
			m_Sender.NeuerStrom ();
			nDran = CTimer::GetClockTicks64 ();
		}
		if (!Hoert ()) { m_bSpielt = FALSE; continue; }
		for (unsigned k = 0; k < 4 && CTimer::GetClockTicks64 () >= nDran; k++)
		{
			while (nTon < funkton::Werte)
			{
				const int n = m_Wandler.Rechne (Ton + nTon);
				if (n >= 0) { nTon += n; continue; }
				const unsigned nAb = m_nAus % Vorrat;
				unsigned l = m_nEin - m_nAus;
				if (l > 2048) l = 2048;
				if (l > Vorrat - nAb) l = Vorrat - nAb;
				if (l > m_Wandler.Platz ()) l = m_Wandler.Platz ();
				if (!l) break;
				m_Wandler.Nimm (m_pVorrat + nAb, l);
				m_nAus += l;
			}
			if (nTon < funkton::Werte) { m_bSpielt = FALSE; break; }	// Vorrat leer, neu sammeln
			m_Sender.Ton (Ton, Ms ());
			nTon -= funkton::Werte;
			memmove (Ton, Ton + funkton::Werte, nTon * sizeof (s16));
			nDran += 25000;
		}
		if (CTimer::GetClockTicks64 () > nDran + 500000) nDran = CTimer::GetClockTicks64 ();	// lange aufgehalten: nicht alles auf einmal nachholen
	}
}

// ---------------------------------------------------------------- Netz
void CFunkRadio::Run (void)
{
	unsigned nPause = 0, nZuletzt = m_nAuftrag;
	while (1)
	{
		Schlaf (100);
		// Wer schnell durch die Sender blättert, meint den letzten: erst verbinden, wenn 0,3 s Ruhe ist
		for (unsigned t = 0; nZuletzt != m_nAuftrag && t < 3; t++)
		{
			const unsigned n = m_nAuftrag;
			Schlaf (100);
			if (n != m_nAuftrag) t = 0; else if (t == 2) nZuletzt = n;
		}
		if (!Hoert ()) { m_pFehler = "", nPause = 0; if (m_Titel[0]) m_Titel[0] = 0; m_nEin = m_nAus = 0, delete [] m_pVorrat, m_pVorrat = 0; continue; }
		const Radio &r = CModulDienst::Get ()->DasRadio ();
		int i = 0;
		while (i < r.n && strcmp (r.sender[i].url, m_Url)) i++;
		if (i >= r.n) i = 0, strcpy (m_Url, r.sender[0].url);	// der gewählte wurde entfernt
		static char Url[256], Name[64];
		strcpy (Url, m_Url), strcpy (Name, r.sender[i].name);
		const unsigned nAuftrag = m_nAuftrag;
		m_nEin = m_nAus = 0, m_nStrom++, m_nKbit = 0, m_Titel[0] = 0, m_pFehler = "";
		m_Sender.Info (funkton::Lage::Verbindet, Name, "");
		CLogger::Get ()->Write (Von, LogNotice, "Spielt %s", Name);
		if (!m_pVorrat) m_pVorrat = new u8[Vorrat];
		const boolean bGut = m_pVorrat ? Spielen (Url) : (m_pFehler = "Der Speicher reicht nicht.", FALSE);
		m_Netz.trenne ();
		if (nAuftrag != m_nAuftrag || !Hoert ()) { nPause = 0; continue; }
		if (bGut) { nPause = 0; Schlaf (1000); continue; }	// lief und ist abgerissen
		m_Sender.Info (funkton::Lage::KeinSender, Name, m_pFehler);
		CLogger::Get ()->Write (Von, LogWarning, "%s: %s", Name, m_pFehler);
		nPause = nPause ? (nPause < 60 ? nPause * 2 : 60) : 5;
		for (unsigned t = 0; t < nPause * 10 && nAuftrag == m_nAuftrag && Hoert (); t++) Schlaf (100);
	}
}

static boolean Utf8 (const char *p, unsigned l)
{
	for (unsigned i = 0; i < l; i++)
	{
		const u8 c = p[i];
		if (c < 0x80) continue;
		unsigned k = c >= 0xC2 && c < 0xE0 ? 1 : c >= 0xE0 && c < 0xF0 ? 2 : c >= 0xF0 && c < 0xF5 ? 3 : 0;
		if (!k || i + k >= l) return FALSE;
		for (; k; k--) if (((u8) p[++i] & 0xC0) != 0x80) return FALSE;
	}
	return TRUE;
}
void CFunkRadio::Titel (const char *p)		// StreamTitle='…'; in UTF-8 oder Latin-1
{
	p = strstr (p, "StreamTitle='");
	if (!p) return;
	p += 13;
	const char *e = strstr (p, "';");
	const unsigned l = e ? e - p : strlen (p);
	const boolean bUtf = Utf8 (p, l);
	char t[600];
	unsigned n = 0;
	for (unsigned i = 0; i < l && n < sizeof t - 2; i++)
	{
		const u8 c = p[i];
		if (c < ' ') continue;
		if (c < 0x80 || bUtf) t[n++] = c;
		else t[n++] = (char) (0xC0 | c >> 6), t[n++] = (char) (0x80 | (c & 63));
	}
	t[n] = 0;
	kopiere (m_Titel, sizeof m_Titel, t);
}

static boolean Feld (const char *pZeile, const char *pName, const char **ppWert)	// „name: wert“, Groß und klein egal
{
	for (; *pName; pName++, pZeile++) if ((*pZeile | 32) != (*pName | 32)) return FALSE;
	if (*pZeile++ != ':') return FALSE;
	while (*pZeile == ' ') pZeile++;
	*ppWert = pZeile;
	return TRUE;
}

boolean CFunkRadio::Spielen (const char *pUrl)
{
	static char Url[512], Neu[512], Zeile[1024], Kopf[900];
	static u8 b[4096];
	const unsigned nAuftrag = m_nAuftrag;
	const auto weg = [&] { return nAuftrag != m_nAuftrag || !Hoert (); };
	strncpy (Url, pUrl, sizeof Url - 1);
	for (unsigned nSprung = 0; nSprung < 6; nSprung++)
	{
		const boolean bTls = !strncmp (Url, "https://", 8);
		m_Netz.trenne ();
		m_pFehler = "Der Sender ist nicht erreichbar.";
		if (!bTls && strncmp (Url, "http://", 7)) return FALSE;
		const char *h = Url + (bTls ? 8 : 7), *pPfad = h;
		while (*pPfad && *pPfad != '/' && *pPfad != '?') pPfad++;
		char Host[128];
		const unsigned hl = pPfad - h;
		if (!hl || hl >= sizeof Host) return FALSE;
		memcpy (Host, h, hl), Host[hl] = 0;
		u16 nPort = bTls ? 443 : 80;
		if (char *d = strchr (Host, ':')) nPort = atoi (d + 1), *d = 0;
		if (!m_Netz.verbinde (Host, nPort)) return FALSE;
		Leitung &l = bTls ? static_cast<Leitung &> (m_Tls) : m_Netz;
		if (bTls)
		{
			if (!m_Tls.beginne (Host, plattform::uhrzeit ())) return FALSE;
			for (const u32 t = Ms (); !m_Tls.bereit (); Schlaf (5)) if (!m_Tls.verbunden () || Ms () - t > 15000 || weg ()) return FALSE;
		}
		CString K;
		K.Format ("GET %s%s HTTP/1.1\r\nHost: ", *pPfad == '/' ? "" : "/", pPfad);
		K.Append (Host);
		if (nPort != (bTls ? 443 : 80)) { CString P; P.Format (":%u", nPort); K.Append (P); }
		K.Append ("\r\nUser-Agent: TafflynOS/" TAFFLYN_VERSION "\r\nIcy-MetaData: 1\r\nAccept: audio/mpeg, */*\r\nConnection: close\r\n\r\n");
		if (!l.schreibe (reinterpret_cast<const uint8_t *> ((const char *) K), K.GetLength ())) return FALSE;

		unsigned nZeile = 0, nStatus = 0, nIcy = 0, nBisIcy = 0, nMeta = 0, nMetaDa = 0, nStueck = 0, nListe = 0;
		enum { Kopfteil, Ton, Liste } Wo = Kopfteil;
		enum { StLaenge, StDaten, StEnde } St = StLaenge;
		boolean bStuecke = FALSE, bMp3 = TRUE, bListe = strstr (Url, ".m3u") || strstr (Url, ".pls"), bSchon = FALSE, bWeiter = FALSE;
		Neu[0] = 0;
		u32 nZuletzt = Ms ();
		while (!bWeiter)
		{
			if (weg ()) return TRUE;
			const int m = l.lies (b, sizeof b);
			if (m <= 0)
			{
				if (!l.verbunden ()) { if (Wo == Liste) break; return bSchon; }
				if (Ms () - nZuletzt > (bSchon ? 10000 : 20000)) return bSchon;
				Schlaf (5);
				continue;
			}
			nZuletzt = Ms ();
			for (int i = 0; i < m && !bWeiter; i++)
			{
				const char c = b[i];
				if (Wo == Kopfteil)
				{
					if (c != '\n') { if (c != '\r' && nZeile < sizeof Zeile - 1) Zeile[nZeile++] = c; continue; }
					Zeile[nZeile] = 0;
					const unsigned zl = nZeile;
					nZeile = 0;
					const char *w;
					if (!nStatus) { const char *p = strchr (Zeile, ' '); nStatus = p ? atoi (p + 1) : 0; if (!nStatus) return FALSE; }	// „HTTP/1.1 200“ oder „ICY 200 OK“
					else if (Feld (Zeile, "location", &w)) strncpy (Neu, w, sizeof Neu - 1);
					else if (Feld (Zeile, "icy-metaint", &w)) nIcy = nBisIcy = atoi (w);
					else if (Feld (Zeile, "icy-br", &w)) m_nKbit = atoi (w) > 15 && atoi (w) <= 320 ? atoi (w) : 0;
					else if (Feld (Zeile, "transfer-encoding", &w)) bStuecke = strstr (w, "chunked") != 0;
					else if (Feld (Zeile, "content-type", &w))
					{
						if (strstr (w, "mpegurl") || strstr (w, "scpls")) bListe = TRUE;
						else if (strstr (w, "aac") || strstr (w, "ogg") || strstr (w, "mp4") || strstr (w, "opus")) bMp3 = FALSE;
						else if (strstr (w, "audio/mpeg")) bListe = FALSE;
					}
					if (zl) continue;
					if (nStatus >= 300 && nStatus < 400 && Neu[0]) { bWeiter = TRUE; break; }
					if (nStatus != 200) return FALSE;
					if (!bMp3) { m_pFehler = "Dieser Sender sendet kein MP3. Nimm einen anderen."; return FALSE; }
					Wo = bListe ? Liste : Ton;
					continue;
				}
				if (bStuecke && St != StDaten)
				{
					if (c != '\n') { if (nZeile < 15) Zeile[nZeile++] = c; continue; }
					Zeile[nZeile] = 0, nZeile = 0;
					if (St == StEnde) { St = StLaenge; continue; }
					nStueck = strtoul (Zeile, 0, 16);
					if (!nStueck) { if (Wo == Liste) { bWeiter = TRUE; break; } return bSchon; }
					St = StDaten;
					continue;
				}
				if (bStuecke && !--nStueck) St = StEnde;
				if (Wo == Liste) { if (nListe < sizeof Kopf - 1) Kopf[nListe++] = c; continue; }
				if (nIcy)
				{
					if (nMeta) { if (nMetaDa < sizeof Zeile - 1) Zeile[nMetaDa++] = c; if (!--nMeta) Zeile[nMetaDa] = 0, Titel (Zeile), nBisIcy = nIcy; continue; }
					if (!nBisIcy) { nMeta = (u8) c * 16, nMetaDa = 0; if (!nMeta) nBisIcy = nIcy; continue; }
					nBisIcy--;
				}
				for (; m_nEin - m_nAus >= Vorrat - 8; Schlaf (20)) if (weg ()) return TRUE;	// voll: Der Sender wartet
				m_pVorrat[m_nEin % Vorrat] = c;
				m_nEin++;
				bSchon = TRUE;
			}
			if (Wo == Ton)
			{
				const Radio &r = CModulDienst::Get ()->DasRadio ();
				for (int i = 0; i < r.n; i++) if (!strcmp (r.sender[i].url, m_Url)) m_Sender.Info (funkton::Lage::Laeuft, r.sender[i].name, m_Titel);
				m_pFehler = "";
				Schlaf (1);
			}
		}
		if (Wo == Liste)			// die erste Adresse darin
		{
			Kopf[nListe] = 0;
			const char *p = strstr (Kopf, "http");
			unsigned n = 0;
			if (p) for (; (u8) *p > ' ' && n < sizeof Neu - 1; p++) Neu[n++] = *p;
			Neu[n] = 0;
			if (strstr (Neu, ".m3u8") || strstr (Kopf, "#EXT-X")) { m_pFehler = "Dieser Sender sendet kein MP3. Nimm einen anderen."; return FALSE; }
		}
		if (!Neu[0]) return FALSE;
		if (Neu[0] == '/')			// gleicher Server
		{
			const unsigned n = pPfad - Url;
			if (n + strlen (Neu) >= sizeof Url) return FALSE;
			memmove (Neu + n, Neu, strlen (Neu) + 1), memcpy (Neu, Url, n);
		}
		strcpy (Url, Neu);
	}
	return FALSE;
}

void CFunkRadio::Json (Schreiber &s)
{
	static const char *const L[] = {"aus", "verbindet", "laeuft", "pause", "kein_sender", "fehler"};
	const Radio &r = CModulDienst::Get ()->DasRadio ();
	uint32_t ID[funkton::Hoerer];
	const boolean bOffen = CBruecke::Get () && CBruecke::Get ()->Offen ();
	const unsigned n = bOffen ? m_Sender.Zuhoerer (Ms (), ID) : 0;
	int nNr = 0;
	for (int i = 0; i < r.n; i++) if (!strcmp (r.sender[i].url, m_Url)) nNr = i;
	s.f ("{\"an\":%s,\"bruecke\":%s,\"nr\":%d,\"lage\":\"%s\",\"spielt\":%s,\"vorrat\":%u,\"gesendet\":%u,\"nochmal\":%u,\"titel\":", m_bAn ? "true" : "false", bOffen ? "true" : "false", nNr,
	     n ? L[(unsigned) m_Sender.GetLage ()] : "aus", n && m_bSpielt ? "true" : "false", m_nEin - m_nAus, m_Sender.nGesendet, m_Sender.nNochmal);
	s.text (n ? m_Titel : "");
	s.f (",\"fehler\":");
	s.text (n ? m_pFehler : "");
	s.f (",\"hoerer\":[");
	for (unsigned i = 0; i < n; i++) { if (i) s.f (","); s.text (CBruecke::Get ()->NameVon (ID[i])); }
	s.f ("]}");
}
