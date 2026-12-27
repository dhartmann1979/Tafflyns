// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
#include "musikdienst.h"
#include "kernel.h"
#include "datenbank.h"
#include "module/etikett.h"
#include "sprachdienst.h"
#include "zustand.h"
#include <circle/logger.h>
#include <circle/net/in.h>
#include <circle/sched/scheduler.h>
#include <circle/timer.h>
#include <circle/util.h>

#define MUSIK SD "/musik"
#define GEMERKT SD "/module/musik.txt"
#define PORT_MUSIK 8091
#define PUFFER 0x20000
static const char Von[] = "musik";
CMusikDienst *CMusikDienst::s_pIch = 0;
CNetSubSystem *CMusikDienst::s_pNetz = 0;

void CMusikDienst::Nachstarten (void) { if (!s_pIch && s_pNetz && modul::An (modul::Musik)) s_pIch = new CMusikDienst (s_pNetz); }

static const struct { const char *pEndung, *pArt; } Arten[] = {{"mp3", "audio/mpeg"}, {"m4a", "audio/mp4"}, {"flac", "audio/flac"}, {"aac", "audio/aac"}, {"wav", "audio/wav"}, {"ogg", "application/ogg"}};
static const char *Letztes (const char *p, char c) { const char *l = 0; for (; *p; p++) if (*p == c) l = p; return l; }
static int Art (const char *pPfad)
{
	const char *e = Letztes (pPfad, '.');
	for (unsigned i = 0; e && i < sizeof Arten / sizeof Arten[0]; i++) if (!strcasecmp (e + 1, Arten[i].pEndung)) return i;
	return -1;
}
static u32 Marke (const char *p) { u32 h = 2166136261u; for (; *p; p++) h = (h ^ (u8) *p) * 16777619u; return h ? h : 1; }

// Dateinamen kommen von der SD-Karte in der alten Zeichentabelle 850
static void Lesbar (const char *p, char *pZiel, unsigned nMax)
{
	static const char *const Z[128] = {"Ç","ü","é","â","ä","à","å","ç","ê","ë","è","ï","î","ì","Ä","Å","É","æ","Æ","ô","ö","ò","û","ù","ÿ","Ö","Ü","ø","£","Ø","×","ƒ","á","í","ó","ú","ñ","Ñ","ª","º","¿","®","¬","½","¼","¡","«","»","░","▒","▓","│","┤","Á","Â","À","©","╣","║","╗","╝","¢","¥","┐","└","┴","┬","├","─","┼","ã","Ã","╚","╔","╩","╦","╠","═","╬","¤","ð","Ð","Ê","Ë","È","ı","Í","Î","Ï","┘","┌","█","▄","¦","Ì","▀","Ó","ß","Ô","Ò","õ","Õ","µ","þ","Þ","Ú","Û","Ù","ý","Ý","¯","´","­","±","‗","¾","¶","§","÷","¸","°","¨","·","¹","³","²","■"," "};
	unsigned n = 0;
	for (; *p; p++)
	{
		const char Eins[2] = {*p, 0}, *q = (u8) *p < 128 ? Eins : Z[(u8) *p - 128];
		const unsigned l = strlen (q);
		if (n + l >= nMax) break;
		memcpy (pZiel + n, q, l);
		n += l;
	}
	pZiel[n] = 0;
}

static const char *Kopfzeile (const char *p, const char *pName)	// Wert hinter „\r\nname:“, Groß und Klein egal
{
	for (; (p = strchr (p, '\n')); )
	{
		const char *q = pName;
		for (p++; *q && (*p | 32) == (*q | 32); p++) q++;
		if (*q) continue;
		while (*p == ' ') p++;
		return p;
	}
	return 0;
}

struct CDatei : public Quelle
{
	FIL F;
	size_t lies (uint32_t ab, void *z, size_t n) override
	{
		UINT k = 0;
		return f_lseek (&F, ab) == FR_OK && f_read (&F, z, n, &k) == FR_OK ? k : 0;
	}
};

// ---------------------------------------------------------------- Gibt Lieder und Titelbilder ins Heimnetz: /m/<Marke>.mp3 und /b/<Marke>, sonst nichts
class CMusikServer : public CTask
{
public:
	CMusikServer (CMusikDienst *p, CSocket *pSocket = 0) : CTask (0x8000), m_p (p), m_pSocket (pSocket) { SetName ("musikserver"); if (pSocket) s_nOffen++; }
	~CMusikServer (void) { delete m_pSocket; }
	void Run (void) override
	{
		if (m_pSocket) { Bedienen (); s_nOffen--; return; }
		m_pSocket = new CSocket (m_p->m_pNetz, IPPROTO_TCP);
		if (m_pSocket->Bind (PORT_MUSIK) < 0 || m_pSocket->Listen (8) < 0) return;
		while (1)
		{
			CIPAddress IP;
			u16 nPort;
			CSocket *p = m_pSocket->Accept (&IP, &nPort);
			if (p && s_nOffen < 14) new CMusikServer (m_p, p);
			else { delete p; CScheduler::Get ()->MsSleep (50); }
		}
	}
private:
	boolean Sende (const void *p, unsigned n) { return m_pSocket->Send (p, n, 0) == (int) n; }
	void Kurz (const char *pStatus)
	{
		CString K;
		K.Format ("HTTP/1.1 %s\r\nContent-Length: 0\r\nConnection: close\r\n\r\n", pStatus);
		Sende ((const char *) K, K.GetLength ());
	}
	static u32 Zahl (const char *&p) { u32 v = 0; while (*p >= '0' && *p <= '9') { if (v > 429496728) { v = 0xFFFFFFFF; while (*p >= '0' && *p <= '9') p++; return v; } v = v * 10 + *p++ - '0'; } return v; }
	void Bedienen (void)
	{
		static const unsigned KOPF = 2400;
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
		if (*p != '/' || (p[1] != 'm' && p[1] != 'b') || p[2] != '/') return Kurz ("404 Not Found");
		const boolean bBild = p[1] == 'b';
		u32 m = 0;
		unsigned i = 0;
		for (p += 3; i < 8; i++, p++)
		{
			const int z = *p >= '0' && *p <= '9' ? *p - '0' : *p >= 'a' && *p <= 'f' ? *p - 'a' + 10 : -1;
			if (z < 0) break;
			m = m << 4 | z;
		}
		const int nT = i == 8 && modul::An (modul::Musik) ? m_p->Finde (m) : -1;
		if (nT < 0 || (bBild && !m_p->m_pTitel[nT].nBildLen)) return Kurz ("404 Not Found");
		const CMusikDienst::TTitel &T = m_p->m_pTitel[nT];
		const u32 nVersatz = bBild ? T.nBildAb : 0;
		const char *pArt = bBild ? T.bPng ? "image/png" : "image/jpeg" : Arten[Art (T.Pfad)].pArt;
		CString Pfad (MUSIK "/");
		Pfad.Append (T.Pfad);
		u32 nAlle = bBild ? T.nBildLen : T.nGroesse;
		CDatei *D = new CDatei;
		if (f_open (&D->F, Pfad, FA_READ) != FR_OK) { delete D; return Kurz ("404 Not Found"); }
		if (!bBild) nAlle = f_size (&D->F);
		u32 nAb = 0, nBis = nAlle - 1;
		boolean bTeil = FALSE, bGut = nAlle != 0;
		const char *r = Kopfzeile (b, "range:");
		if (r && !strncmp (r, "bytes=", 6))
		{
			r += 6;
			bTeil = TRUE;
			if (*r == '-') { const u32 k = Zahl (++r); nAb = k < nAlle ? nAlle - k : 0; bGut = bGut && k; }
			else
			{
				nAb = Zahl (r);
				if (*r == '-' && r[1] >= '0' && r[1] <= '9') { const u32 e = Zahl (++r); if (e < nBis) nBis = e; }
			}
			bGut = bGut && nAb <= nBis && nAb < nAlle;
		}
		CString K;
		if (!bGut)
		{
			K.Format ("HTTP/1.1 416 Range Not Satisfiable\r\nContent-Range: bytes */%u\r\nContent-Length: 0\r\nConnection: close\r\n\r\n", nAlle);
			Sende ((const char *) K, K.GetLength ());
		}
		else
		{
			CString R;
			if (bTeil) R.Format ("Content-Range: bytes %u-%u/%u\r\n", nAb, nBis, nAlle);
			K.Format ("HTTP/1.1 %s\r\nContent-Type: %s\r\nContent-Length: %u\r\nAccept-Ranges: bytes\r\n%s%sConnection: close\r\n\r\n", bTeil ? "206 Partial Content" : "200 OK", pArt, nBis - nAb + 1,
				  bTeil ? (const char *) R : "", bBild ? "Cache-Control: max-age=86400\r\n" : "");
			if (Sende ((const char *) K, K.GetLength ()) && !bKopf && f_lseek (&D->F, nVersatz + nAb) == FR_OK)
			{
				const unsigned STUECK = 16384;
				u8 *q = new u8[STUECK];
				for (u32 nRest = nBis - nAb + 1; nRest;)
				{
					UINT k = 0;
					if (f_read (&D->F, q, nRest < STUECK ? nRest : STUECK, &k) != FR_OK || !k || !Sende (q, k)) break;	// Sende wartet, bis Platz ist
					nRest -= k;
				}
				delete [] q;
			}
		}
		f_close (&D->F);
		delete D;
	}
	CMusikDienst *m_p;
	CSocket *m_pSocket;
	static unsigned s_nOffen;
};
unsigned CMusikServer::s_nOffen = 0;

// ---------------------------------------------------------------- Sammlung
CMusikDienst::CMusikDienst (CNetSubSystem *pNetz)
:	CTask (0x20000), m_pNetz (pNetz), m_Leitung (pNetz), m_Http (m_Leitung), m_pPuffer (new char[PUFFER]), m_Boxen (m_Http, m_pPuffer, PUFFER), m_Radio (m_Http, m_pPuffer, PUFFER),
	m_pTitel (new TTitel[Hoechstens]), m_nTitel (0), m_bLiest (TRUE), m_bSucht (FALSE), m_bGesucht (FALSE), m_bNeuLesen (TRUE), m_bNeuSuchen (FALSE), m_nFassung (1), m_nEin (0), m_nAus (0),
	m_nGesehen (0), m_IP (), m_Fehler ()
{
	SetName (Von);
}
int CMusikDienst::Finde (u32 nMarke) const { for (unsigned i = 0; i < m_nTitel; i++) if (m_pTitel[i].nMarke == nMarke) return i; return -1; }

boolean CMusikDienst::Vor (const TTitel &a, const TTitel &b) const
{
	int v = strcasecmp (a.Album, b.Album);
	if (!v && a.nOrdner != b.nOrdner) v = a.nOrdner < b.nOrdner ? -1 : 1;
	if (!v) v = (int) a.nNr - (int) b.nNr;
	return (v ? v : strcasecmp (a.Pfad, b.Pfad)) < 0;
}
void CMusikDienst::Ordnen (void)	// ohne Pause: Niemand sieht die Liste halb sortiert
{
	static TTitel t;
	for (unsigned d = m_nTitel / 2; d; d = d == 2 ? 1 : d * 5 / 11)
		for (unsigned i = d; i < m_nTitel; i++)
		{
			unsigned j = i;
			t = m_pTitel[i];
			for (; j >= d && Vor (t, m_pTitel[j - d]); j -= d) m_pTitel[j] = m_pTitel[j - d];
			m_pTitel[j] = t;
		}
	m_nFassung++;
}
boolean CMusikDienst::Aufnehmen (const char *pPfad, u32 nGroesse)
{
	const u32 m = Marke (pPfad);
	int i = Finde (m);
	if (i < 0) { if (m_nTitel == Hoechstens) return FALSE; i = m_nTitel; }
	static TTitel t;
	memset (&t, 0, sizeof t);
	strcpy (t.Pfad, pPfad);
	t.nMarke = m;
	t.nGroesse = nGroesse;
	if (datenbank::LiedLesen (pPfad, nGroesse, &t, sizeof t) == sizeof t && t.nMarke == m && !strcmp (t.Pfad, pPfad))	// schon einmal gelesen
	{
		m_pTitel[i] = t;
		if (i == (int) m_nTitel) m_nTitel++;
		return TRUE;
	}
	memset (&t, 0, sizeof t), strcpy (t.Pfad, pPfad), t.nMarke = m, t.nGroesse = nGroesse;
	char Ordner[140];
	strcpy (Ordner, pPfad);
	char *pName = (char *) Letztes (Ordner, '/');
	if (pName) *pName++ = 0; else pName = Ordner;
	t.nOrdner = Marke (pName == Ordner ? "" : Ordner);
	CDatei *D = new CDatei;
	CString Pfad (MUSIK "/");
	Pfad.Append (pPfad);
	Etikett e;
	if (f_open (&D->F, Pfad, FA_READ) == FR_OK) D->groesse = nGroesse, etikett (*D, &e), f_close (&D->F);
	delete D;
	if (e.titel[0]) strcpy (t.Titel, e.titel);
	else
	{
		if (char *q = (char *) Letztes (pName, '.')) *q = 0;
		Lesbar (pName, t.Titel, sizeof t.Titel);
	}
	strcpy (t.Kuenstler, e.kuenstler);
	if (e.album[0]) strcpy (t.Album, e.album);
	else if (pName != Ordner) { const char *q = Letztes (Ordner, '/'); Lesbar (q ? q + 1 : Ordner, t.Album, sizeof t.Album); }
	t.nNr = e.nr, t.nDauer = e.dauer > 65535 ? 0 : e.dauer, t.nBildAb = e.bildAb, t.nBildLen = e.bildLen, t.bPng = e.png;
	datenbank::LiedSchreiben (pPfad, nGroesse, &t, sizeof t);
	m_pTitel[i] = t;
	if (i == (int) m_nTitel) m_nTitel++;
	return TRUE;
}
void CMusikDienst::Lesen (const char *pOrdner, unsigned nTiefe)	// pOrdner: ab musik, leer oder mit / am Ende
{
	CString W (MUSIK);
	if (*pOrdner) W.Append ("/"), W.Append (pOrdner);
	char Pfad[160];
	strcpy (Pfad, W);
	unsigned l = strlen (Pfad);
	if (l && Pfad[l - 1] == '/') Pfad[--l] = 0;
	DIR *pD = new DIR;
	FILINFO *pI = new FILINFO;
	if (f_opendir (pD, Pfad) == FR_OK)
	{
		while (m_nTitel < Hoechstens && f_readdir (pD, pI) == FR_OK && pI->fname[0])
		{
			char Voll[140];
			if (pI->fname[0] == '.' || pI->fattrib & (AM_HID | AM_SYS) || strlen (pOrdner) + strlen (pI->fname) + 2 > sizeof Voll) continue;
			strcpy (Voll, pOrdner);
			strcat (Voll, pI->fname);
			if (pI->fattrib & AM_DIR) { if (nTiefe < 3) strcat (Voll, "/"), Lesen (Voll, nTiefe + 1); }
			else if (Art (Voll) >= 0 && pI->fsize && pI->fsize < 0xFFFFFFFF) Aufnehmen (Voll, (u32) pI->fsize);
			CScheduler::Get ()->MsSleep (1);
		}
		f_closedir (pD);
	}
	delete pI;
	delete pD;
}

// Nur einfache Namen, höchstens ein Ordner. Die Seite schreibt Umlaute vorher aus
static boolean NameGut (const char *p)
{
	unsigned nStrich = 0, n = strlen (p);
	if (n < 5 || n > 120 || Art (p) < 0) return FALSE;
	for (const char *q = p; *q; q++)
	{
		if ((q == p || q[-1] == '/') && (*q == '.' || *q == ' ' || *q == '/')) return FALSE;
		if (*q == '/') { if (nStrich++ || q[-1] == '.' || q[-1] == ' ') return FALSE; }
		else if (!((*q >= '0' && *q <= '9') || (*q >= 'a' && *q <= 'z') || (*q >= 'A' && *q <= 'Z') || strchr (" ._()-&'+,!", *q))) return FALSE;
	}
	return TRUE;
}
const char *CMusikDienst::Teil (const char *pName, unsigned nAb, boolean bLetztes, const u8 *p, unsigned n)
{
	if (!NameGut (pName)) return "Dieser Dateiname geht nicht.";
	if (m_nTitel >= Hoechstens) return "Es passen höchstens 2000 Lieder in die Sammlung.";
	DWORD nFrei;
	FATFS *pF;
	if (!nAb && (f_getfree (SD, &nFrei, &pF) != FR_OK || (u64) nFrei * pF->csize * 512 < 200u << 20)) return "Auf der SD-Karte ist kein Platz mehr. Erweitere sie unter „System“ oder lösche etwas.";
	CString Ziel (MUSIK "/"), Neu;
	Ziel.Append (pName);
	Neu = Ziel;
	Neu.Append (".teil");
	f_mkdir (MUSIK);
	if (const char *s = strchr (pName, '/'))
	{
		char o[160];
		strcpy (o, MUSIK "/");
		strncat (o, pName, s - pName);
		f_mkdir (o);
	}
	FIL D;
	if (f_open (&D, Neu, FA_WRITE | (nAb ? FA_OPEN_EXISTING : FA_CREATE_ALWAYS)) != FR_OK) return "Die SD-Karte nimmt nichts an.";
	UINT k = 0;
	boolean bGut = f_size (&D) == nAb && f_lseek (&D, nAb) == FR_OK && f_write (&D, p, n, &k) == FR_OK && k == n;
	const u32 nAlle = nAb + n;
	bGut = f_close (&D) == FR_OK && bGut;
	if (!bGut) return f_unlink (Neu), "Die Übertragung ist abgerissen. Versuch es noch einmal.";
	if (!bLetztes) return "";
	f_unlink (Ziel);
	if (f_rename (Neu, Ziel) != FR_OK) return "Die SD-Karte nimmt nichts an.";
	if (Aufnehmen (pName, nAlle)) Ordnen ();
	return "";
}

// ---------------------------------------------------------------- Lautsprecher
void CMusikDienst::Merken (void)
{
	CString T (m_IP);
	T.Append ("\n");
	DateiSchreiben (GEMERKT, (const char *) T, T.GetLength ());
}
void CMusikDienst::Suchen (void)
{
	m_bSucht = TRUE;
	CSprachDienst *pS = CSprachDienst::Get ();
	if (m_IP[0] && m_Boxen.lies (m_IP)) { m_bSucht = FALSE; m_bGesucht = TRUE; return; }
	if (pS && pS->Sonos ()[0] && m_Boxen.lies (pS->Sonos ())) { strcpy (m_IP, pS->Sonos ()), Merken (); m_bSucht = FALSE; m_bGesucht = TRUE; return; }
	CSocket S (m_pNetz, IPPROTO_UDP);
	if (S.Bind (1902) >= 0 && S.SetOptionBroadcast (TRUE) >= 0)
	{
		static const char Ruf[] = "M-SEARCH * HTTP/1.1\r\nHOST: 239.255.255.250:1900\r\nMAN: \"ssdp:discover\"\r\nMX: 1\r\nST: urn:schemas-upnp-org:device:ZonePlayer:1\r\n\r\n";
		CIPAddress Alle;
		Alle.SetBroadcast ();
		static const u8 Gruppe[] = {239, 255, 255, 250};
		static char b[FRAME_BUFFER_SIZE + 1];
		boolean bDa = FALSE;
		for (unsigned i = 0; i < 80 && !bDa; i++)
		{
			if (i % 20 == 0) S.SendTo (Ruf, sizeof Ruf - 1, MSG_DONTWAIT, Alle, 1900), S.SendTo (Ruf, sizeof Ruf - 1, MSG_DONTWAIT, CIPAddress (Gruppe), 1900);
			CScheduler::Get ()->MsSleep (50);
			CIPAddress Von2;
			u16 nPort;
			const int k = S.ReceiveFrom (b, FRAME_BUFFER_SIZE, MSG_DONTWAIT, &Von2, &nPort);
			if (k <= 0) continue;
			b[k] = 0;
			if (!strstr (b, "ZonePlayer")) continue;
			CString T;
			Von2.Format (&T);
			T.Append (":1400");
			if (m_Boxen.lies (T)) strncpy (m_IP, T, sizeof m_IP - 1), Merken (), bDa = TRUE;	// einer genügt, er kennt die anderen
		}
		if (!bDa) m_Boxen.vergissFehler ();
	}
	m_bSucht = FALSE;
	m_bGesucht = TRUE;
}

void CMusikDienst::Spielen (int nChef, const TAuftrag &a)
{
	const boolean bAlles = !strcmp (a.Text, "alles"), bDazu = !strcmp (a.Was, "dahinter");
	const int nStart = bAlles ? 0 : Finde ((u32) a.nWert);
	if (nStart < 0 || !m_nTitel) return;
	// Marken vorher sammeln: Die Liste kann sich ändern, während die Lautsprecher antworten
	enum { Viel = 500 };
	static u32 M[Viel];
	unsigned n = 0, nErster = 0;
	if (!strcmp (a.Text, "titel")) M[n++] = m_pTitel[nStart].nMarke;
	else for (unsigned i = 0; i < m_nTitel && n < Viel; i++)
		if (bAlles || (m_pTitel[i].nOrdner == m_pTitel[nStart].nOrdner && !strcmp (m_pTitel[i].Album, m_pTitel[nStart].Album)))
		{
			if ((int) i == nStart) nErster = n;
			M[n++] = m_pTitel[i].nMarke;
		}
	if (bAlles) for (unsigned i = n; i > 1; i--) { u32 z; ZufallsBytes ((u8 *) &z, 4); z %= i; const u32 t = M[i - 1]; M[i - 1] = M[z], M[z] = t; }
	char Chef[sizeof Box::id];
	strcpy (Chef, m_Boxen.b[nChef].id);
	if (!bDazu && !m_Boxen.leeren (nChef)) return;
	const unsigned nEin = m_nEin;
	for (unsigned i = 0; i < n; i++)
	{
		if (m_nEin != nEin && i > nErster) for (unsigned k = m_nAus; k != m_nEin; k++) if (!strcmp (m_Auftrag[k % Schlange].Was, "spiele")) return;	// etwas Neues ist gewünscht
		const int t = Finde (M[i]);
		nChef = m_Boxen.finde (Chef);
		if (t < 0 || nChef < 0) continue;
		const TTitel &T = m_pTitel[t];
		static BoxTitel B;
		B = BoxTitel ();
		CString U;
		U.Format ("http://%s:%u/m/%08x.%s", g_Zustand.IP, PORT_MUSIK, T.nMarke, Arten[Art (T.Pfad)].pEndung);
		strcpy (B.url, U);
		if (T.nBildLen) U.Format ("http://%s:%u/b/%08x", g_Zustand.IP, PORT_MUSIK, T.nMarke), strcpy (B.bild, U);
		strcpy (B.titel, T.Titel), strcpy (B.kuenstler, T.Kuenstler), strcpy (B.album, T.Album);
		B.art = Arten[Art (T.Pfad)].pArt;
		if (!m_Boxen.anhaengen (nChef, B)) return;
		if (!bDazu && i == nErster && !m_Boxen.abspielen (nChef, i + 1)) return;
	}
}
void CMusikDienst::Ausfuehren (const TAuftrag &a)
{
	const auto ist = [&] (const char *p) { return !strcmp (a.Was, p); };
	m_Boxen.vergissFehler ();
	m_Fehler[0] = 0;
	const int i = m_Boxen.finde (a.Box);
	if (i < 0) return;
	const int c = m_Boxen.chefVon (i);
	if (ist ("laut")) { m_Boxen.laut (i, a.nWert); if (m_Boxen.b[i].stumm && a.nWert) m_Boxen.stumm (i, false); }
	else if (ist ("stumm")) m_Boxen.stumm (i, a.nWert);
	else if (ist ("dazu")) { const int z = m_Boxen.finde (a.Ziel); if (z >= 0) m_Boxen.dazu (i, m_Boxen.chefVon (z)); }
	else if (ist ("allein")) m_Boxen.allein (i);
	else if (ist ("pause")) m_Boxen.pause (c);
	else if (ist ("weiter")) m_Boxen.weiter (c, a.nWert);
	else if (ist ("stelle")) m_Boxen.springe (c, a.nWert);
	else if (ist ("modus")) m_Boxen.modus (c, a.nWert & 1, a.nWert & 2);
	else if (ist ("spiele") || ist ("dahinter")) Spielen (c, a);
	else if (ist ("sender") && CModulDienst::Get ())
	{
		const Radio &r = CModulDienst::Get ()->DasRadio ();
		m_Radio.n = r.n;
		for (int k = 0; k < r.n; k++) m_Radio.sender[k] = r.sender[k];
		strcpy (m_Radio.sonos, m_Boxen.b[c].ip);
		if (!m_Radio.spiele (a.nWert)) kopiere (m_Fehler, sizeof m_Fehler, m_Radio.fehler ());
	}
	if (m_Boxen.fehler ()[0]) kopiere (m_Fehler, sizeof m_Fehler, m_Boxen.fehler ());
}

void CMusikDienst::Run (void)
{
	f_mkdir (MUSIK);
	m_IP[DateiLesen (GEMERKT, m_IP, sizeof m_IP - 1)] = 0;
	if (char *e = strchr (m_IP, '\n')) *e = 0;
	new CMusikServer (this);
	unsigned nRaum = 0, nSchau = 0, nWieder = 0, nDran = 0;
	while (1)
	{
		CScheduler::Get ()->MsSleep (40);
		if (!modul::An (modul::Musik)) { m_nAus = m_nEin; CScheduler::Get ()->MsSleep (500); continue; }
		const unsigned t = CTimer::Get ()->GetUptime ();
		if (m_bNeuLesen)
		{
			m_bNeuLesen = FALSE;
			m_bLiest = TRUE;
			m_nTitel = 0;
			Lesen ("", 0);
			Ordnen ();
			m_bLiest = FALSE;
			CLogger::Get ()->Write (Von, LogNotice, "%u Lieder", m_nTitel);
			continue;
		}
		CSprachDienst *pS = CSprachDienst::Get ();
		if (pS && !pS->Frei ()) continue;	// Erst zu Ende sprechen
		if (m_bNeuSuchen || (!m_Boxen.n && t >= nWieder)) { m_bNeuSuchen = FALSE; nWieder = t + 60; Suchen (); nRaum = t + 20; nSchau = 0; continue; }
		if (m_nAus != m_nEin)
		{
			const TAuftrag a = m_Auftrag[m_nAus % Schlange];
			m_nAus++;
			Ausfuehren (a);
			nSchau = t;
			continue;
		}
		if (!m_Boxen.n || t > m_nGesehen + 12) continue;
		if (t >= nRaum) { nRaum = t + 20; if (!m_Boxen.lies (m_IP) && t >= nWieder) nWieder = t + 60, Suchen (); continue; }
		if (t < nSchau) continue;
		// Jede Runde ein Raum: So bleibt die Bedienung flink
		if (nDran >= (unsigned) m_Boxen.n) { nDran = 0; nSchau = t + 2; continue; }
		const int i = nDran++;
		m_Boxen.lautLesen (i);
		if (m_Boxen.chefVon (i) == i) m_Boxen.schaue (i);
	}
}

// ---------------------------------------------------------------- von der Seite
static int Wert (const char *p, int nMax) { int v = 0; if (!*p) return -1; for (; *p; p++) if (*p < '0' || *p > '9' || (v = v * 10 + *p - '0') > nMax) return -1; return v; }
static boolean Hex (const char *p, u32 *pZiel)
{
	u32 v = 0;
	unsigned i = 0;
	for (; i < 8; i++) { const char c = p[i]; const int z = c >= '0' && c <= '9' ? c - '0' : c >= 'a' && c <= 'f' ? c - 'a' + 10 : -1; if (z < 0) return FALSE; v = v << 4 | z; }
	return *pZiel = v, !p[8];
}
const char *CMusikDienst::Befehl (const char *pWas, const char *pForm, TFeld *pFeld)
{
	static const char Nicht[] = "Das geht gerade nicht.";
	char w[40] = "";
	if (!modul::An (modul::Musik)) return "Schalte das Modul zuerst ein.";
	if (!strcmp (pWas, "suchen")) return m_bNeuSuchen = TRUE, m_bGesucht = FALSE, "";
	if (!strcmp (pWas, "lesen")) return m_bNeuLesen = TRUE, m_bLiest = TRUE, "";
	if (!strcmp (pWas, "adresse"))		// wenn die Suche nichts findet
	{
		u8 IP[4];
		if (!pFeld (pForm, "ip", w, sizeof w)) return Nicht;
		char *d = strchr (w, ':');
		if (d) *d = 0;
		if (!IPLesen (w, IP) || (d && (Wert (d + 1, 65535) < 1 || strlen (d + 1) > 5))) return "Das ist keine Adresse, zum Beispiel 192.168.178.40.";
		strcpy (m_IP, w), strcat (m_IP, ":"), strcat (m_IP, d ? d + 1 : "1400");
		Merken ();
		return m_bNeuSuchen = TRUE, m_bGesucht = FALSE, "";
	}
	if (!strcmp (pWas, "weg"))		// ein Lied löschen
	{
		u32 m;
		int i;
		if (!pFeld (pForm, "id", w, sizeof w) || !Hex (w, &m) || (i = Finde (m)) < 0) return Nicht;
		CString P (MUSIK "/");
		P.Append (m_pTitel[i].Pfad);
		if (f_unlink (P) != FR_OK) return "Die SD-Karte lässt das nicht zu.";
		for (m_nTitel--; i < (int) m_nTitel; i++) m_pTitel[i] = m_pTitel[i + 1];
		m_nFassung++;
		return "";
	}
	TAuftrag a = {};
	if (strlen (pWas) >= sizeof a.Was || !pFeld (pForm, "box", a.Box, sizeof a.Box) || m_Boxen.finde (a.Box) < 0) return Nicht;
	strcpy (a.Was, pWas);
	const boolean bWert = pFeld (pForm, "wert", w, sizeof w);
	const auto ist = [&] (const char *p) { return !strcmp (pWas, p); };
	if (ist ("laut")) { if (!bWert || (a.nWert = Wert (w, 100)) < 0) return Nicht; }
	else if (ist ("stumm")) { if (!bWert || (a.nWert = Wert (w, 1)) < 0) return Nicht; }
	else if (ist ("modus")) { if (!bWert || (a.nWert = Wert (w, 3)) < 0) return Nicht; }
	else if (ist ("stelle")) { if (!bWert || (a.nWert = Wert (w, 86400)) < 0) return Nicht; }
	else if (ist ("weiter")) a.nWert = bWert && w[0] == '-' ? -1 : 1;
	else if (ist ("sender")) { if (!bWert || !CModulDienst::Get () || (a.nWert = Wert (w, CModulDienst::Get ()->DasRadio ().n - 1)) < 0) return Nicht; }
	else if (ist ("dazu")) { if (!pFeld (pForm, "ziel", a.Ziel, sizeof a.Ziel) || m_Boxen.finde (a.Ziel) < 0) return Nicht; }
	else if (ist ("spiele") || ist ("dahinter"))
	{
		if (!pFeld (pForm, "art", a.Text, sizeof a.Text) || (strcmp (a.Text, "titel") && strcmp (a.Text, "album") && strcmp (a.Text, "alles"))) return Nicht;
		u32 m = 0;
		if (strcmp (a.Text, "alles") && (!pFeld (pForm, "id", w, sizeof w) || !Hex (w, &m) || Finde (m) < 0)) return "Dieses Lied ist nicht mehr da.";
		a.nWert = (int) m;
	}
	else if (!ist ("allein") && !ist ("pause")) return Nicht;
	// Beim Schieben zählt nur der letzte Wert
	if (m_nEin != m_nAus) { TAuftrag &l = m_Auftrag[(m_nEin - 1) % Schlange]; if (m_nEin - 1 != m_nAus && ist ("laut") && !strcmp (l.Was, "laut") && !strcmp (l.Box, a.Box)) return l = a, ""; }
	if (m_nEin - m_nAus >= Schlange) return "Einen Moment, die Lautsprecher sind noch beschäftigt.";
	m_Auftrag[m_nEin % Schlange] = a;
	m_nEin++;
	return "";
}
unsigned CMusikDienst::Stand (char *pZiel, unsigned nMax)
{
	static const char *const L[] = {"unbekannt", "aus", "pause", "laedt", "spielt"};
	m_nGesehen = CTimer::Get ()->GetUptime ();
	Schreiber s{pZiel, nMax};
	s.f ("{\"an\":%s,\"sucht\":%s,\"gesucht\":%s,\"liest\":%s,\"lieder\":%u,\"fassung\":%u,\"port\":%u,\"fehler\":", modul::An (modul::Musik) ? "true" : "false", m_bSucht || m_bNeuSuchen ? "true" : "false", m_bGesucht ? "true" : "false",
	     m_bLiest ? "true" : "false", m_nTitel, m_nFassung, PORT_MUSIK), s.text (m_Fehler);
	s.f (",\"boxen\":[");
	for (int i = 0; i < m_Boxen.n; i++)
	{
		const Box &b = m_Boxen.b[i];
		s.f ("%s{\"id\":", i ? "," : ""), s.text (b.id), s.f (",\"name\":"), s.text (b.name), s.f (",\"chef\":"), s.text (m_Boxen.b[m_Boxen.chefVon (i)].id), s.f (",\"laut\":%d,\"stumm\":%s", b.laut, b.stumm ? "true" : "false");
		if (m_Boxen.chefVon (i) == i)
		{
			const BoxStand &t = m_Boxen.st[i];
			s.f (",\"stand\":{\"lage\":\"%s\",\"titel\":", L[(int) t.lage]), s.text (t.titel), s.f (",\"kuenstler\":"), s.text (t.kuenstler), s.f (",\"album\":"), s.text (t.album), s.f (",\"bild\":"), s.text (t.bild), s.f (",\"quelle\":"), s.text (t.quelle);
			s.f (",\"stelle\":%d,\"dauer\":%d,\"nr\":%d,\"von\":%d,\"schlange\":%s,\"zufall\":%s,\"wieder\":%s}", t.stelle, t.dauer, t.nr, t.von, t.schlange ? "true" : "false", t.zufall ? "true" : "false", t.wieder ? "true" : "false");
		}
		s.f ("}");
	}
	s.f ("],\"sender\":[");
	if (CModulDienst::Get ()) { const Radio &r = CModulDienst::Get ()->DasRadio (); for (int i = 0; i < r.n; i++) s.f ("%s{\"name\":", i ? "," : ""), s.text (r.sender[i].name), s.f (","), r.bild (s, i), s.f ("}"); }
	s.f ("]}");
	return s.passt () ? s.n : 0;
}
unsigned CMusikDienst::Liste (unsigned nAb, char *pZiel, unsigned nMax)
{
	Schreiber s{pZiel, nMax};
	unsigned i = nAb;
	s.f ("{\"fassung\":%u,\"lieder\":[", m_nFassung);
	for (; i < m_nTitel && s.n + 1500 < nMax; i++)
	{
		const TTitel &t = m_pTitel[i];
		s.f ("%s[\"%08x\",", i == nAb ? "" : ",", t.nMarke), s.text (t.Titel), s.f (","), s.text (t.Kuenstler), s.f (","), s.text (t.Album), s.f (",\"%08x\",%u,%u,%u]", t.nOrdner, t.nNr, t.nDauer, t.nBildLen ? 1 : 0);
	}
	s.f ("],\"weiter\":%d}", i < m_nTitel ? (int) i : -1);
	return s.passt () ? s.n : 0;
}
