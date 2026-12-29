// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
#include "kinodienst.h"
#include "datenbank.h"
#include "zustand.h"
#include <circle/logger.h>
#include <circle/net/in.h>
#include <circle/net/socket.h>
#include <circle/sched/scheduler.h>
#include <circle/timer.h>
#include <circle/util.h>
#include <fatfs/ff.h>

#define DATEI "SD:/filme.db"
#define GEMERKT "SD:/module/kino.txt"
#define GEMERKT_YT "SD:/module/kino-yt.txt"
#define MUSIK_NAS "SD:/module/nas.txt"
#define PORT_KINO 8092
static const char Von[] = "kino", Voll[] = "Die SD-Karte nimmt nichts an.", Nicht[] = "Das geht gerade nicht.";
CNetSubSystem *CKinoDienst::s_pNetz = 0;
CKinoDienst *CKinoDienst::s_pIch = 0;

static unsigned Uptime (void) { return CTimer::Get ()->GetUptime (); }
static boolean Hex (const char *&p, u32 *pWert)	// acht Stellen, danach nichts, was noch dazugehört
{
	u32 m = 0;
	for (unsigned i = 0; i < 8; i++, p++)
	{
		const int z = *p >= '0' && *p <= '9' ? *p - '0' : *p >= 'a' && *p <= 'f' ? *p - 'a' + 10 : -1;
		if (z < 0) return FALSE;
		m = m << 4 | z;
	}
	*pWert = m;
	return TRUE;
}
// Pfad, Benutzer, Passwort, „1“ für die alte CIFS-Anmeldung, je eine Zeile
static boolean Zugang (const char *pDatei, char *pPfad, unsigned nPfad, SmbZiel *pZiel)
{
	char t[600], *f[4] = {t, 0, 0, 0}, *p = t;
	t[DateiLesen (pDatei, t, sizeof t - 1)] = 0;
	for (int k = 1; *p; p++) if (*p == '\n') { *p = 0; if (k < 4) f[k++] = p + 1; }
	if (!f[2] || !pZiel->lies (f[0])) return FALSE;
	kopiere (pPfad, nPfad, f[0]), kopiere (pZiel->nutzer, sizeof pZiel->nutzer, f[1]), kopiere (pZiel->passwort, sizeof pZiel->passwort, f[2]), pZiel->cifs = f[3] && *f[3] == '1';
	return TRUE;
}

// ---------------------------------------------------------------- YouTube: Alle sechs Stunden neue Listen
class CKinoNetz : public CTask
{
public:
	CKinoNetz (CKinoDienst *p, CNetSubSystem *pNetz) : CTask (0x10000), m_p (p), m_Leitung (pNetz), m_Http (m_Leitung), m_bBelegt (FALSE) { SetName ("kinonetz"); s_pIch = this; }
	static CKinoNetz *Get (void) { return s_pIch; }
	void Run (void) override
	{
		unsigned nDran = 0, nPause = 40;
		while (1)
		{
			CScheduler::Get ()->MsSleep (1000);
			Highlights &H = m_p->m_Highlights;
			if (nPause) { nPause--; continue; }
			if (!H.n || !modul::An (modul::Kino) || m_bBelegt || plattform::uhrzeit () < 1780000000) continue;
			if (nDran >= H.n) nDran = 0;
			Highlights::Kanal *K = &H.k[nDran++];
			if (K->id[0] == 'v' || plattform::uhrzeit () - K->geholt < 6 * 3600) { nPause = 5; continue; }
			m_bBelegt = TRUE;
			static Highlights::Kanal Neu;
			Neu = *K;
			char *p = new char[Highlights::kPuffer / 8];
			const boolean bGut = p && H.erneuere (m_Http, p, Highlights::kPuffer / 8, &Neu);
			delete [] p;
			boolean bDa = FALSE;		// inzwischen kann der Eintrag weg oder verrutscht sein
			if (bGut) for (int i = 0; i < H.n; i++) if (!strcmp (H.k[i].id, Neu.id)) H.k[i] = Neu, bDa = TRUE;
			if (bDa) Merken ();
			m_bBelegt = FALSE;
			nPause = bGut ? 5 : 900;	// YouTube antwortet zeitweise nicht
		}
	}
	const char *Neu (const char *pLink, const char *pName)	// aus der Aufgabe eines Besuchers
	{
		for (unsigned i = 0; m_bBelegt; i++) { if (i > 100) return "Einen Moment, ich frage noch nach."; CScheduler::Get ()->MsSleep (200); }
		m_bBelegt = TRUE;
		char *p = new char[Highlights::kPuffer];
		const char *f = p ? m_p->m_Highlights.neu (m_Http, p, Highlights::kPuffer, pLink, pName) : "Dafür ist gerade zu wenig Speicher frei.";
		delete [] p;
		if (!*f && !Merken ()) f = Voll;
		m_bBelegt = FALSE;
		return f;
	}
	boolean Weg (int n) { return !m_bBelegt && m_p->m_Highlights.weg (n) && Merken (); }
private:
	boolean Merken (void)
	{
		const unsigned MAX = 40000;
		char *p = new char[MAX];
		Schreiber s{p, MAX};
		const boolean b = m_p->m_Highlights.merke (s) && (s.n ? DateiSchreiben (GEMERKT_YT, p, s.n) : (DateiWeg (GEMERKT_YT), TRUE));
		delete [] p;
		return b;
	}
	CKinoDienst *m_p;
	CModemLeitung m_Leitung;
	Http m_Http;
	volatile boolean m_bBelegt;
	static CKinoNetz *s_pIch;
};
CKinoNetz *CKinoNetz::s_pIch = 0;

// ---------------------------------------------------------------- Gibt Filme und Plakate ins Heimnetz, sonst nichts: /v/<Nummer> der Film, /p/<Nummer> das Plakat.
// Die Nummern sind gewürfelt und stehen nur auf Seiten hinter der Anmeldung. Jeder Film bekommt eine eigene Verbindung zur NAS
class CKinoServer : public CTask
{
public:
	CKinoServer (CKinoDienst *p, CSocket *pSocket = 0) : CTask (0x10000), m_p (p), m_pSocket (pSocket) { SetName ("kinoserver"); if (pSocket) s_nOffen++; }
	~CKinoServer (void) { delete m_pSocket; }
	void Run (void) override
	{
		if (m_pSocket) { Bedienen (); s_nOffen--; return; }
		m_pSocket = new CSocket (m_p->s_pNetz, IPPROTO_TCP);
		if (m_pSocket->Bind (PORT_KINO) < 0 || m_pSocket->Listen (8) < 0) return;
		while (1)
		{
			CIPAddress IP;
			u16 nPort;
			CSocket *p = m_pSocket->Accept (&IP, &nPort);
			if (p && s_nOffen < 14) new CKinoServer (m_p, p);
			else { delete p; CScheduler::Get ()->MsSleep (50); }
		}
	}
private:
	struct CImSpeicher : public Filmrolle	// gehört ihr danach
	{
		u8 *p;
		CImSpeicher (u8 *q, unsigned n) : p (q) { groesse = n; }
		~CImSpeicher (void) override { delete [] p; }
		size_t lies (uint64_t ab, void *z, size_t n) override { if (ab >= groesse) return 0; if (n > groesse - ab) n = groesse - ab; memcpy (z, p + ab, n); return n; }
	};
	boolean Sende (const void *p, unsigned n) { return m_pSocket->Send (p, n, 0) == (int) n; }
	void Kurz (const char *pStatus, const char *pZeile = "")
	{
		char K[300];
		Schreiber s{K, sizeof K};
		s.f ("HTTP/1.1 %s\r\n%sAccess-Control-Allow-Origin: *\r\nContent-Length: 0\r\nConnection: close\r\n\r\n", pStatus, pZeile);
		Sende (K, s.n);
	}
	static boolean Zahl (const char *&p, u64 *pWert)	// zu Großes bleibt am Anschlag
	{
		if (*p < '0' || *p > '9') return FALSE;
		u64 v = 0;
		for (; *p >= '0' && *p <= '9'; p++) v = v > ~0ull / 10 - 1 ? ~0ull : v * 10 + *p - '0';
		*pWert = v;
		return TRUE;
	}
	static const char *Bereich (const char *p)	// hinter „\r\nRange: bytes=“
	{
		while ((p = strchr (p, '\n')))
		{
			const char *q = "range:";
			for (p++; *q && (*p | 32) == (*q | 32); p++) q++;
			if (*q) continue;
			while (*p == ' ') p++;
			return strncmp (p, "bytes=", 6) ? 0 : p + 6;
		}
		return 0;
	}
	void Bedienen (void)
	{
		static const unsigned KOPF = 4000;
		char *b = new char[KOPF + FRAME_BUFFER_SIZE + 1];
		unsigned n = 0;
		m_pSocket->SetOptionReceiveTimeout (5000000);
		b[0] = 0;
		while (n < KOPF && !strstr (b, "\r\n\r\n"))
		{
			const int k = m_pSocket->Receive (b + n, FRAME_BUFFER_SIZE, 0);
			if (k <= 0) { delete [] b; return; }
			b[n += k] = 0;
		}
		Antworten (b);
		delete [] b;
	}
	void Antworten (const char *b)
	{
		const boolean bKopf = !strncmp (b, "HEAD ", 5);
		if (!bKopf && strncmp (b, "GET ", 4)) return Kurz ("405 Method Not Allowed");
		const char *p = b + (bKopf ? 5 : 4);
		const char c = p[0] == '/' ? p[1] : 0;
		u32 nId;
		if ((c != 'v' && c != 'p') || p[2] != '/' || !Hex (p += 3, &nId) || (*p != ' ' && *p != '?' && *p != '.') || !modul::An (modul::Kino)) return Kurz ("404 Not Found");
		Filmrolle *Q = 0;
		char Art[8];
		const char *pMime = 0;
		if (c == 'v') { if ((Q = m_p->Oeffne (nId, Art))) pMime = filmmime (Art); }
		else
		{
			unsigned n;
			boolean bPng;
			u8 *q = m_p->Plakat (nId, &n, &bPng);
			if (q) Q = new CImSpeicher (q, n), pMime = bPng ? "image/png" : "image/jpeg";
		}
		if (!Q) return Kurz ("404 Not Found");
		Schicken (Bereich (b), bKopf, *Q, pMime, c == 'p');
		delete Q;
	}
	void Schicken (const char *r, boolean bKopf, Filmrolle &Q, const char *pMime, boolean bBild)
	{
		const u64 nAlle = Q.groesse;
		u64 nAb = 0, nBis = nAlle - 1, w;
		const boolean bTeil = r != 0;
		boolean bGut = nAlle != 0;
		if (r)
		{
			if (*r == '-') { r++; if (Zahl (r, &w) && w) nAb = w < nAlle ? nAlle - w : 0; else bGut = FALSE; }
			else if (!Zahl (r, &nAb)) bGut = FALSE;
			else if (*r == '-') { r++; if (Zahl (r, &w) && w < nBis) nBis = w; }
			bGut = bGut && nAb <= nBis && nAb < nAlle;
		}
		char K[500], Z[90] = "";
		Schreiber z{Z, sizeof Z}, s{K, sizeof K};
		if (!bGut) { z.f ("Content-Range: bytes */%llu\r\n", nAlle); return Kurz ("416 Range Not Satisfiable", Z); }
		if (bTeil) z.f ("Content-Range: bytes %llu-%llu/%llu\r\n", nAb, nBis, nAlle);
		s.f ("HTTP/1.1 %s\r\nContent-Type: %s\r\nContent-Length: %llu\r\nAccept-Ranges: bytes\r\nAccess-Control-Allow-Origin: *\r\n%s%sConnection: close\r\n\r\n", bTeil ? "206 Partial Content" : "200 OK", pMime, nBis - nAb + 1, Z,
			 bBild ? "Cache-Control: max-age=86400\r\n" : "");
		if (!Sende (K, s.n) || bKopf) return;
		const unsigned STUECK = 32768;
		u8 *q = new u8[STUECK];
		for (u64 n = nAb; n <= nBis;)
		{
			const unsigned k = Q.lies (n, q, nBis - n + 1 < STUECK ? (unsigned) (nBis - n + 1) : STUECK);
			if (!k || !Sende (q, k)) break;		// Sende wartet, bis Platz ist
			n += k;
		}
		delete [] q;
	}
	CKinoDienst *m_p;
	CSocket *m_pSocket;
	static unsigned s_nOffen;
};
unsigned CKinoServer::s_nOffen = 0;

// Ein Film auf der NAS mit eigener Verbindung. Wer pausiert, lässt sie stehen, und die NAS legt irgendwann auf: dann einmal neu verbinden und dort weiterlesen
class CNasFilm : public Filmrolle
{
public:
	CNasFilm (CNetSubSystem *pNetz, const SmbZiel &rZiel) : m_Leitung (pNetz), m_Smb (m_Leitung), m_Rolle (m_Smb), m_Ziel (rZiel) {}
	boolean Auf (const char *pPfad)
	{
		Schreiber s{m_Pfad, sizeof m_Pfad};
		s.f ("%s%s%s", m_Ziel.ordner, m_Ziel.ordner[0] ? "/" : "", pPfad);
		if (!s.passt () || !m_Smb.verbinde (m_Ziel) || !m_Rolle.auf (m_Pfad)) return FALSE;
		groesse = m_Rolle.groesse;
		return TRUE;
	}
	size_t lies (uint64_t ab, void *z, size_t n) override
	{
		const size_t k = m_Rolle.lies (ab, z, n);
		if (!m_Rolle.abgerissen ()) return k;
		CScheduler::Get ()->MsSleep (500);
		if (!m_Smb.verbinde (m_Ziel) || !m_Rolle.auf (m_Pfad) || m_Rolle.groesse != groesse) return k;
		return k + m_Rolle.lies (ab + k, (u8 *) z + k, n - k);
	}
private:
	CModemLeitung m_Leitung;
	Smb m_Smb;
	SmbRolle m_Rolle;
	SmbZiel m_Ziel;
	char m_Pfad[820];
};

// ---------------------------------------------------------------- Der Dienst
void CKinoDienst::Nachstarten (void) { if (!s_pIch && s_pNetz && modul::An (modul::Kino)) s_pIch = new CKinoDienst; }
CKinoDienst::CKinoDienst (void)
:	CTask (0x10000), m_Leitung (s_pNetz), m_Smb (m_Leitung), m_Leser (m_Smb, m_Liste, datenbank::Auf), m_Pfad (), m_bAn (FALSE), m_bLiest (FALSE), m_bJetzt (FALSE), m_nFassung (1), m_nFilme (0), m_nWeg (0), m_nNaechste (0), m_Fehler (),
	m_Plakate ("[]"), m_Laeuft ()
{
	SetName (Von);
}
void CKinoDienst::Oeffnen (void)
{
	datenbank::Rufe ([&] {
		if (m_Liste.oeffne (DATEI)) return;
		f_unlink (DATEI), f_unlink (DATEI "-journal");		// Das Programm lässt sich jederzeit neu einlesen
		if (!m_Liste.oeffne (DATEI)) CLogger::Get ()->Write (Von, LogWarning, "Programm laesst sich nicht anlegen");
	});
	Zaehlen ();
}
void CKinoDienst::Leeren (void)
{
	datenbank::Rufe ([&] { m_Liste.schliesse (); });
	f_unlink (DATEI), f_unlink (DATEI "-journal");
	Oeffnen ();
}
void CKinoDienst::Zaehlen (void)
{
	Schreiber s{m_Plakate, sizeof m_Plakate};
	datenbank::Rufe ([&] { m_nFilme = m_Liste.filme (); m_nWeg = m_Liste.verborgen (); m_Liste.plakateJson (s); });
	m_nFassung++;
}
boolean CKinoDienst::Merken (void)
{
	char T[600];
	Schreiber s{T, sizeof T};
	s.f ("%s\n%s\n%s\n%s\n", m_Pfad, m_Ziel.nutzer, m_Ziel.passwort, m_Ziel.cifs ? "1" : "");
	return s.passt () && DateiSchreiben (GEMERKT, T, s.n);
}
void CKinoDienst::Anhalten (void)
{
	m_bJetzt = FALSE;
	while (m_bLiest) m_Leser.halt = true, CScheduler::Get ()->MsSleep (50);
}
void CKinoDienst::Stelle (boolean bSofort)
{
	if (!m_Laeuft.bOffen || (!bSofort && Uptime () < m_Laeuft.nGeschrieben + 120)) return;	// Jede Viertelminute kommt eine Meldung, das muss nicht jedes Mal auf die Karte
	datenbank::Rufe ([&] { m_Liste.merke (m_Laeuft.nId, m_Laeuft.nStelle); });
	m_Laeuft.bOffen = FALSE, m_Laeuft.nGeschrieben = Uptime ();
}
void CKinoDienst::Run (void)
{
	{
		char *t = new char[40000];
		t[DateiLesen (GEMERKT_YT, t, 39999)] = 0;
		m_Highlights.lade (t);
		delete [] t;
	}
	m_bAn = Zugang (GEMERKT, m_Pfad, sizeof m_Pfad, &m_Ziel);
	Oeffnen ();
	new CKinoServer (this);
	new CKinoNetz (this, s_pNetz);
	m_nNaechste = Uptime () + 240;		// nach dem Start einmal nachsehen, dann jede Nacht
	unsigned nFassung = 0;
	while (1)
	{
		CScheduler::Get ()->MsSleep (500);
		if (m_Laeuft.bOffen && Uptime () > m_Laeuft.nSeit + 40) Stelle (TRUE);	// Fenster geschlossen
		if (!m_bAn || !modul::An (modul::Kino)) continue;
		if (!m_bJetzt && Uptime () < m_nNaechste) continue;
		m_bLiest = TRUE, m_bJetzt = FALSE;
		static SmbZiel z;
		z = m_Ziel;
		const boolean bGut = m_Leser.laufe (z);
		if (!m_Leser.halt) kopiere (m_Fehler, sizeof m_Fehler, bGut ? "" : m_Leser.fehler ());
		if (bGut) CLogger::Get ()->Write (Von, LogNotice, "%u Filme, %u davon neu gelesen", m_Leser.gelesen, m_Leser.neu);
		if (m_Leser.neu || bGut || nFassung != m_Leser.fassung) nFassung = m_Leser.fassung, Zaehlen ();
		m_bLiest = FALSE;
		// Um fünf vor fünf nachts, nach der Musik. Ging es schief, in einer Stunde noch einmal
		const u32 nUhr = CTimer::Get ()->GetUniversalTime (), o = nUhr > 1780000000 ? Wetter::ortszeit (nUhr) % 86400 : 0;
		const unsigned nBis = (17700 + 86400 - o) % 86400;
		m_nNaechste = Uptime () + (!bGut ? 3600 : nBis < 3600 ? nBis + 86400 : nBis);
	}
}

const char *CKinoDienst::Verbinden (const char *pForm, TFeld *pFeld)
{
	static boolean s_bPrueft;
	static char Pfad[sizeof m_Pfad], Wort[64], Fehler[200];
	static SmbZiel Z;
	if (s_bPrueft) return "Einen Moment, ich prüfe schon einen Zugang.";
	Z = SmbZiel ();
	if (!pFeld (pForm, "pfad", Pfad, sizeof Pfad) || !Z.lies (Pfad)) return "So sieht der Ordner aus: //192.168.178.20/filme";
	if (!pFeld (pForm, "nutzer", Z.nutzer, sizeof Z.nutzer) || !pFeld (pForm, "passwort", Wort, sizeof Wort)) return "Benutzer und Passwort haben höchstens 63 Zeichen.";
	char Alt[4];
	Z.cifs = pFeld (pForm, "cifs", Alt, sizeof Alt) && Alt[0] == '1';
	const char *const A[] = {Pfad, Z.nutzer, Wort};
	for (const char *q : A) for (; *q; q++) if ((u8) *q < 32) return "In den Angaben steht ein Zeichen, das nicht geht.";
	strcpy (Z.passwort, Wort);
	if (!Wort[0] && Z.nutzer[0])
	{
		// Ein altes Passwort, hier oder bei der Musik, gilt nur für denselben Benutzer auf demselben Gerät: Sonst käme man mit einer anderen Adresse daran
		SmbZiel M;
		char x[sizeof m_Pfad];
		if (!strcmp (Z.nutzer, m_Ziel.nutzer) && !strcasecmp (Z.host, m_Ziel.host)) strcpy (Z.passwort, m_Ziel.passwort);
		else if (Zugang (MUSIK_NAS, x, sizeof x, &M) && !strcmp (Z.nutzer, M.nutzer) && !strcasecmp (Z.host, M.host)) strcpy (Z.passwort, M.passwort), Z.cifs |= M.cifs;
	}
	s_bPrueft = TRUE;
	Fehler[0] = 0;
	{
		CModemLeitung *pL = new CModemLeitung (s_pNetz);
		Smb *pS = new Smb (*pL);
		Smb::Datei D;
		if (!pS->verbinde (Z) || !pS->oeffne (Z.ordner, &D, true)) pS->meldung (Fehler, sizeof Fehler);
		else pS->schliesse (D);
		delete pS;
		delete pL;
	}
	if (!Fehler[0])
	{
		const boolean bNeu = strcasecmp (Z.host, m_Ziel.host) || strcmp (Z.freigabe, m_Ziel.freigabe) || strcmp (Z.ordner, m_Ziel.ordner);
		m_bAn = FALSE;
		Anhalten ();
		m_Ziel = Z;
		strcpy (m_Pfad, Pfad);
		m_Fehler[0] = 0;
		if (bNeu) m_Laeuft.nId = 0, m_Laeuft.bOffen = FALSE, Leeren ();
		m_bAn = m_bJetzt = TRUE;
		if (!Merken ()) strcpy (Fehler, Voll);
	}
	s_bPrueft = FALSE;
	return Fehler;
}
const char *CKinoDienst::Befehl (const char *pWas, const char *pForm, TFeld *pFeld)
{
	const auto ist = [&] (const char *p) { return !strcmp (pWas, p); };
	if (!modul::An (modul::Kino)) return "Schalte das Modul zuerst ein.";
	if (ist ("nas")) return Verbinden (pForm, pFeld);
	if (ist ("nas-lesen")) { if (!m_bAn) return Nicht; if (!m_bLiest) m_bJetzt = TRUE; return ""; }
	if (ist ("alle-zeigen"))
	{
		boolean b = FALSE;
		if (!m_bAn) return Nicht;
		Anhalten ();		// Was schon durch ist, käme sonst erst in der Nacht wieder
		datenbank::Rufe ([&] { b = m_Liste.zeigeAlle (); });
		m_nFassung++, m_bJetzt = TRUE;
		return b ? "" : Voll;
	}
	if (ist ("weg"))	// nur aus dem Programm, auf der NAS bleibt alles
	{
		static const unsigned MAX = 64;
		char T[MAX * 9 + 1];
		uint32_t M[MAX];
		boolean b = FALSE;
		const int n = m_bAn && pFeld (pForm, "ids", T, sizeof T) ? kennungen (T, M, MAX) : 0;
		if (!n) return Nicht;
		for (int i = 0; i < n; i++) if (M[i] == m_Laeuft.nId) m_Laeuft.nId = 0, m_Laeuft.bOffen = FALSE;
		datenbank::Rufe ([&] { b = m_Liste.verbirg ((uint32_t *) M, n); });
		Zaehlen ();
		return b ? "" : Voll;
	}
	if (ist ("nas-weg"))
	{
		m_bAn = FALSE;
		Anhalten ();
		m_Ziel = SmbZiel (), m_Pfad[0] = m_Fehler[0] = 0, m_Laeuft.nId = 0, m_Laeuft.bOffen = FALSE;
		DateiWeg (GEMERKT);
		Leeren ();
		return "";
	}
	if (ist ("merk"))
	{
		char i[12], st[12], an[4];
		const char *p = i;
		u32 nId;
		if (!pFeld (pForm, "id", i, sizeof i) || !Hex (p, &nId) || *p || !pFeld (pForm, "stelle", st, sizeof st) || !pFeld (pForm, "an", an, sizeof an) || strlen (st) > 6) return Nicht;
		if (nId != m_Laeuft.nId)
		{
			static Filmliste::Film F;
			boolean bDa = FALSE;
			Stelle (TRUE);
			datenbank::Rufe ([&] { bDa = m_Liste.film (nId, &F); });
			if (!bDa) return "Diesen Film gibt es nicht mehr.";
			m_Laeuft.nId = nId, strcpy (m_Laeuft.Titel, F.titel), m_Laeuft.nGeschrieben = 0;
		}
		m_Laeuft.nStelle = atoi (st), m_Laeuft.bAn = *an == '1', m_Laeuft.nSeit = Uptime (), m_Laeuft.bOffen = TRUE;
		Stelle (!m_Laeuft.bAn);
		if (!m_Laeuft.nStelle && !m_Laeuft.bAn) m_Laeuft.nId = 0;	// zu Ende
		return "";
	}
	if (ist ("yt-neu"))
	{
		char Link[300], Name[64];
		if (!pFeld (pForm, "link", Link, sizeof Link) || !pFeld (pForm, "name", Name, sizeof Name)) return "Diese Angabe fehlt oder ist zu lang.";
		return CKinoNetz::Get () ? CKinoNetz::Get ()->Neu (Link, Name) : Nicht;
	}
	if (ist ("yt-weg"))
	{
		char b[4];
		return pFeld (pForm, "nr", b, sizeof b) && *b >= '0' && *b <= '9' && CKinoNetz::Get () && CKinoNetz::Get ()->Weg (atoi (b)) ? "" : Nicht;
	}
	return Nicht;
}

void CKinoDienst::Stand (Schreiber &s)
{
	const char *pName = m_Ziel.freigabe;
	for (const char *q = m_Ziel.ordner; *q; q++) if (q == m_Ziel.ordner) pName = q; else if (*q == '/' && q[1]) pName = q + 1;
	const boolean bLiest = m_bAn && (m_bLiest || m_bJetzt);
	s.f ("{\"an\":true,\"port\":%u,\"nas\":{\"lage\":\"%s\",\"name\":", PORT_KINO, !m_bAn ? "aus" : bLiest ? "liest" : m_Fehler[0] ? "fehler" : "da"), s.text (pName);
	s.f (",\"pfad\":"), s.text (m_Pfad), s.f (",\"nutzer\":"), s.text (m_Ziel.nutzer), s.f (",\"text\":"), s.text (m_Fehler);
	s.f (",\"filme\":%u,\"weg\":%u,\"gelesen\":%u,\"fassung\":%u,\"smb1\":%u,\"cifs\":%u", m_nFilme, m_nWeg, m_bLiest ? (unsigned) m_Leser.gelesen : m_nFilme, m_nFassung + m_Leser.fassung, m_bAn && m_Smb.alt () ? 1 : 0, m_Ziel.cifs ? 1 : 0);
	if (!m_bAn)	// Wer schon Musik von der NAS hört, tippt nur noch den Ordner
	{
		SmbZiel M;
		char x[sizeof m_Pfad];
		if (Zugang (MUSIK_NAS, x, sizeof x, &M)) { char p[80]; Schreiber q{p, sizeof p}; q.f ("//%s/", M.host); s.f (",\"vorschlag\":{\"pfad\":"), s.text (p), s.f (",\"nutzer\":"), s.text (M.nutzer), s.f ("}"); }
	}
	s.f ("},\"yt\":"), m_Highlights.json (s, plattform::uhrzeit ());
	// Was gerade läuft, für das Kino in Tafflyns Welt. Meldet sich der Spieler nicht mehr, ist das Fenster zu
	const unsigned n = Uptime () - m_Laeuft.nSeit;
	if (m_Laeuft.nId && n < (m_Laeuft.bAn ? 40u : 900u))
		s.f (",\"laeuft\":{\"id\":\"%08x\",\"titel\":", m_Laeuft.nId), s.text (m_Laeuft.Titel), s.f (",\"stelle\":%u,\"an\":%u}", m_Laeuft.nStelle + (m_Laeuft.bAn ? n : 0), m_Laeuft.bAn ? 1 : 0);
	else s.f (",\"laeuft\":null");
	s.f (",\"plakate\":%s}", m_Plakate);
}
unsigned CKinoDienst::Auskunft (const char *pWas, const char *pParams, TFeld *pFeld, char *pZiel, unsigned nMax)
{
	Schreiber s{pZiel, nMax};
	char w[16] = "";
	if (!strcmp (pWas, "stand")) Stand (s);
	else if (!strcmp (pWas, "filme"))
	{
		u32 nAb = 0;
		pFeld (pParams, "ab", w, sizeof w);
		for (const char *p = w; *p >= '0' && *p <= '9'; p++) nAb = nAb * 10 + *p - '0';
		Stelle (TRUE);
		s.f ("{\"fassung\":%u,", m_nFassung + m_Leser.fassung);
		datenbank::Rufe ([&] { m_Liste.filmeJson (s, nAb); });
		s.f ("}");
	}
	else if (!strcmp (pWas, "film"))
	{
		const char *p = w;
		u32 nId;
		boolean bDa = FALSE;
		if (pFeld (pParams, "id", w, sizeof w) && Hex (p, &nId)) datenbank::Rufe ([&] { bDa = m_Liste.filmJson (s, nId); });
		if (!bDa) return 0;
	}
	else return 0;
	return s.passt () ? s.n : 0;
}
Filmrolle *CKinoDienst::Oeffne (u32 nId, char *pArt)
{
	if (!m_bAn) return 0;
	Filmliste::Film *F = new Filmliste::Film;
	boolean bDa = FALSE;
	datenbank::Rufe ([&] { bDa = m_Liste.film (nId, F); });
	CNasFilm *p = bDa ? new CNasFilm (s_pNetz, m_Ziel) : 0;
	if (p && !p->Auf (F->pfad)) delete p, p = 0;
	strcpy (pArt, F->art);
	delete F;
	return p;
}
u8 *CKinoDienst::Plakat (u32 nId, unsigned *pLaenge, boolean *pPng)
{
	u8 *p = 0;
	datenbank::Rufe ([&] {
		bool bPng = false;
		const uint32_t n = m_Liste.plakat (nId, 0, 0, &bPng);
		if (!n || !(p = new u8[n])) return;
		if (m_Liste.plakat (nId, p, n, &bPng) != n) delete [] p, p = 0;
		*pLaenge = n, *pPng = bPng;
	});
	return p;
}
