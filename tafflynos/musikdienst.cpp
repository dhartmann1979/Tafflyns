// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
#include "musikdienst.h"
#include "bruecke.h"
#include "kernel.h"
#include "datenbank.h"
#include "nasdienst.h"
#include "stromdienst.h"
#include "sprachdienst.h"
#include "zustand.h"
#include <circle/logger.h>
#include <circle/net/in.h>
#include <circle/sched/scheduler.h>
#include <circle/timer.h>
#include <circle/util.h>

#define MUSIK SD "/musik"
#define GEMERKT SD "/module/musik.txt"
#define GEMERKT_GOOGLE SD "/module/cast.txt"
#define GEMERKT_DLNA SD "/module/dlna.txt"
#define GEMERKT_KLANG SD "/module/klang.txt"
#define GEMERKT_BAND SD "/module/kassetten.txt"
#define PORT_MUSIK 8091
#define PUFFER 0x20000
static const char Von[] = "musik";
CMusikDienst *CMusikDienst::s_pIch = 0;
CNetSubSystem *CMusikDienst::s_pNetz = 0;

void CMusikDienst::Nachstarten (void) { if (!s_pIch && s_pNetz && (modul::An (modul::Musik) || modul::An (modul::Radio) || modul::An (modul::Ansage))) s_pIch = new CMusikDienst (s_pNetz); }

static const struct { const char *pEndung, *pArt; } Arten[] = {{"mp3", "audio/mpeg"}, {"m4a", "audio/mp4"}, {"flac", "audio/flac"}, {"aac", "audio/aac"}, {"wav", "audio/wav"}, {"ogg", "application/ogg"}};
static const char *Letztes (const char *p, char c) { const char *l = 0; for (; *p; p++) if (*p == c) l = p; return l; }
static int Art (const char *pPfad)
{
	const char *e = Letztes (pPfad, '.');
	for (unsigned i = 0; e && i < sizeof Arten / sizeof Arten[0]; i++) if (!strcasecmp (e + 1, Arten[i].pEndung)) return i;
	return -1;
}
static u32 Marke (const char *p) { u32 h = 2166136261u; for (; *p; p++) h = (h ^ (u8) *p) * 16777619u; return h ? h : 1; }

static int Wert (const char *p, int nMax) { int v = 0; if (!*p) return -1; for (; *p; p++) if (*p < '0' || *p > '9' || (v = v * 10 + *p - '0') > nMax) return -1; return v; }
static boolean Hex (const char *p, u32 *pZiel)
{
	u32 v = 0;
	unsigned i = 0;
	for (; i < 8; i++) { const char c = p[i]; const int z = c >= '0' && c <= '9' ? c - '0' : c >= 'a' && c <= 'f' ? c - 'a' + 10 : -1; if (z < 0) return FALSE; v = v << 4 | z; }
	return *pZiel = v, !p[8];
}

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
	boolean bAuf = FALSE;
	u32 nVersatz = 0;
	~CDatei (void) override { if (bAuf) f_close (&F); }
	boolean Auf (const char *pPfad) { CString P (MUSIK "/"); P.Append (pPfad); bAuf = f_open (&F, P, FA_READ) == FR_OK; if (bAuf) groesse = f_size (&F); return bAuf; }
	size_t lies (uint32_t ab, void *z, size_t n) override
	{
		UINT k = 0;
		return f_lseek (&F, (FSIZE_t) nVersatz + ab) == FR_OK && f_read (&F, z, n, &k) == FR_OK ? k : 0;
	}
};
struct CImSpeicher : public Quelle	// gehört ihr danach
{
	u8 *p;
	CImSpeicher (u8 *q, unsigned n) : p (q) { groesse = n; }
	~CImSpeicher (void) override { delete [] p; }
	size_t lies (uint32_t ab, void *z, size_t n) override { if (ab >= groesse) return 0; if (n > groesse - ab) n = groesse - ab; memcpy (z, p + ab, n); return n; }
};
struct CKlang : public Quelle		// eine MP3 durch den Equalizer. Wer an den Reglern schiebt, hört es, sobald der Lautsprecher seinen Vorrat gespielt hat
{
	Quelle *pInnen;
	Klangwerk W;
	const s8 *pRegler;
	const unsigned *pFassung;
	unsigned nFassung;
	CKlang (Quelle *q, const s8 *r, const unsigned *f) : pInnen (q), W (*q), pRegler (r), pFassung (f), nFassung (0) {}
	~CKlang (void) override { delete pInnen; }
	boolean Auf (void) { if (!W.oeffne ()) return FALSE; groesse = W.groesse; return TRUE; }
	size_t lies (uint32_t ab, void *z, size_t n) override { if (nFassung != *pFassung) nFassung = *pFassung, W.stelle ((const int8_t *) pRegler); return W.lies (ab, z, n); }
};

// ---------------------------------------------------------------- Gibt Lieder und Bilder ins Heimnetz, sonst nichts:
// /m/<Marke>.mp3 von der SD-Karte, /n/<Marke>.mp3 von der NAS, /e/m/<Marke>.wav und /e/n/<Marke>.wav durch den Equalizer, /b/<Marke> Bild zum Lied, /c/<Album> Cover aus dem Verzeichnis der NAS
class CMusikServer : public CTask
{
public:
	CMusikServer (CMusikDienst *p, CSocket *pSocket = 0) : CTask (0x10000), m_p (p), m_pSocket (pSocket) { SetName ("musikserver"); if (pSocket) s_nOffen++; }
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
		const char *p = b + (bKopf ? 5 : 4), *pArt;
		Quelle *Q = modul::An (modul::Musik) ? Oeffne (p, &pArt) : 0;
		if (!Q) return Kurz ("404 Not Found");
		Schicken (b, bKopf, *Q, pArt, p[1] == 'b' || p[1] == 'c');
		delete Q;
	}
	Quelle *Oeffne (const char *p, const char **ppArt)
	{
		const boolean bKlang = !strncmp (p, "/e/", 3);
		if (bKlang) p += 2;
		if (*p != '/' || !p[1] || !strchr (bKlang ? "mn" : "mnbc", p[1]) || p[2] != '/') return 0;
		const char c = p[1];
		u32 m = 0;
		unsigned i = 0;
		for (p += 3; i < 8; i++, p++)
		{
			const int z = *p >= '0' && *p <= '9' ? *p - '0' : *p >= 'a' && *p <= 'f' ? *p - 'a' + 10 : -1;
			if (z < 0) return 0;
			m = m << 4 | z;
		}
		Quelle *Q = 0;
		CNasDienst *pN = CNasDienst::Get ();
		if (c == 'c')
		{
			unsigned n;
			boolean bPng;
			u8 *q = pN ? pN->Cover (m, &n, &bPng) : 0;
			if (!q) return 0;
			*ppArt = bPng ? "image/png" : "image/jpeg";
			return new CImSpeicher (q, n);
		}
		if (c == 'n')
		{
			Sammlung::Lied *L = new Sammlung::Lied;
			int a = -1;
			if (pN && pN->Lied (m, L) && (a = Art (L->pfad)) >= 0) Q = pN->Oeffne (*L);
			delete L;
			if (!Q) return 0;
			*ppArt = Arten[a].pArt;
		}
		else
		{
			const int nT = m_p->Finde (m);
			if (nT < 0 || (c == 'b' && !m_p->m_pTitel[nT].nBildLen)) return 0;
			const CMusikDienst::TTitel &T = m_p->m_pTitel[nT];
			CDatei *D = new CDatei;
			*ppArt = c == 'b' ? T.bPng ? "image/png" : "image/jpeg" : Arten[Art (T.Pfad)].pArt;
			const u32 nAb = T.nBildAb, nLang = T.nBildLen;
			if (!D->Auf (T.Pfad)) { delete D; return 0; }
			if (c == 'b') { if (nAb > D->groesse || nLang > D->groesse - nAb) { delete D; return 0; } D->nVersatz = nAb, D->groesse = nLang; }
			Q = D;
		}
		if (!bKlang) return Q;
		CKlang *K = new CKlang (Q, m_p->m_Klang, &m_p->m_nKlang);
		if (!K->Auf ()) { delete K; return 0; }
		*ppArt = "audio/wav";
		return K;
	}
	void Schicken (const char *b, boolean bKopf, Quelle &Q, const char *pArt, boolean bBild)
	{
		const u32 nAlle = Q.groesse;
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
			K.Format ("HTTP/1.1 %s\r\nContent-Type: %s\r\nContent-Length: %u\r\nAccept-Ranges: bytes\r\n%s%s%sConnection: close\r\n\r\n", bTeil ? "206 Partial Content" : "200 OK", pArt, nBis - nAb + 1,
				  bTeil ? (const char *) R : "", bBild ? "Cache-Control: max-age=86400\r\n" : "",
				  !bBild && Kopfzeile (b, "getcontentfeatures.dlna.org:") ? "transferMode.dlna.org: Streaming\r\ncontentFeatures.dlna.org: DLNA.ORG_OP=01;DLNA.ORG_CI=0;DLNA.ORG_FLAGS=01700000000000000000000000000000\r\n" : "");
			if (!Sende ((const char *) K, K.GetLength ()) || bKopf) return;
			const unsigned STUECK = 16384;
			u8 *q = new u8[STUECK];
			for (u32 n = nAb, k; n <= nBis; n += k)
			{
				k = Q.lies (n, q, nBis - n + 1 < STUECK ? nBis - n + 1 : STUECK);
				if (!k || !Sende (q, k)) break;		// Sende wartet, bis Platz ist
			}
			delete [] q;
		}
	}
	CMusikDienst *m_p;
	CSocket *m_pSocket;
	static unsigned s_nOffen;
};
unsigned CMusikServer::s_nOffen = 0;

// ---------------------------------------------------------------- Sammlung
CMusikDienst::CMusikDienst (CNetSubSystem *pNetz)
:	CTask (0x20000), m_pNetz (pNetz), m_Leitung (pNetz), m_Http (m_Leitung), m_pPuffer (new char[PUFFER]), m_Boxen (m_Http, m_pPuffer, PUFFER), m_Radio (m_Http, m_pPuffer, PUFFER), m_GussLeitung (pNetz), m_Guss (m_GussLeitung), m_Echo (m_Http, m_pPuffer, PUFFER), m_Dlna (m_Http, m_pPuffer, PUFFER), m_nOrt (0), m_pReihe (new TReihe[Reihen]), m_Ansage (), m_nFremd (0),
	m_nLieder (0), m_Klang (), m_nKlang (1), m_nBaender (0), m_nLaeuft (-1), m_LaeuftBox (), m_nFav (0), m_nFavAb (0), m_bFavHolen (FALSE),
	m_pTitel (new TTitel[Hoechstens]), m_nTitel (0), m_bLiest (TRUE), m_bSucht (FALSE), m_bGesucht (FALSE), m_bNeuLesen (TRUE), m_bNeuSuchen (FALSE), m_nFassung (1), m_nEin (0), m_nAus (0),
	m_nGesehen (0), m_IP (), m_Hand (), m_Fehler ()
{
	memset (m_pReihe, 0, Reihen * sizeof *m_pReihe);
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
	if (datenbank::LiedLesen (pPfad, nGroesse, &t, sizeof t) == sizeof t && t.nMarke == m && t.nStand == 2 && !strcmp (t.Pfad, pPfad))	// schon einmal gelesen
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
	Etikett e;
	if (D->Auf (pPfad)) etikett (*D, &e);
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
	t.nNr = e.nr, t.nDauer = e.dauer > 65535 ? 0 : e.dauer, t.nBildAb = e.bildAb, t.nBildLen = e.bildLen, t.bPng = e.png, t.nStand = 2;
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
boolean CMusikDienst::SuchenSonos (const char *pHand)
{
	CSprachDienst *pS = CSprachDienst::Get ();
	if (pHand[0] && m_Boxen.lies (pHand)) return strcpy (m_IP, pHand), Merken (), TRUE;
	if (m_IP[0] && m_Boxen.lies (m_IP)) return FALSE;
	if (pS && pS->Sonos ()[0] && !IstFremd (pS->Sonos ()))
	{
		CString T (pS->Sonos ());
		T.Append (":1400");
		if (m_Boxen.lies (T)) { strcpy (m_IP, T), Merken (); return FALSE; }
	}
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
	return FALSE;
}
void CMusikDienst::Suchen (void)
{
	m_bSucht = TRUE;
	char Hand[sizeof m_Hand];
	strcpy (Hand, m_Hand), m_Hand[0] = 0;	// Während der Suche kann schon die nächste kommen
	const boolean bHand = Hand[0];
	if (SuchenSonos (Hand)) Hand[0] = 0;
	if (SuchenGoogle (Hand)) Hand[0] = 0;
	if (SuchenDlna (Hand)) Hand[0] = 0;
	if (bHand && Hand[0]) kopiere (m_Fehler, sizeof m_Fehler, "Unter dieser Adresse antwortet kein Lautsprecher, den ich kenne.");
	Echos ();
	m_bSucht = FALSE;
	m_bGesucht = TRUE;
}
int CMusikDienst::Welcher (const char *pId) const
{
	const int i = m_Boxen.finde (pId);
	if (i >= 0) return i;
	for (int k = 0; k < m_nFremd; k++) if (!strcmp (m_Fremd[k].id, pId)) return AbFremd + k;
	return -1;
}
void CMusikDienst::Eintragen (const Box *p, int n, char nTyp)
{
	static Box B[Fremde];
	static BoxStand S[Fremde];
	int k = 0;
	for (int i = 0; i < m_nFremd; i++) if (m_Fremd[i].typ != nTyp) B[k] = m_Fremd[i], S[k++] = m_FremdStand[i];
	for (int i = 0; i < n && k < Fremde; i++)
	{
		int j = k++;		// nach Art und Namen, damit die Liste ruhig bleibt
		for (; j > 0 && (B[j - 1].typ > nTyp || (B[j - 1].typ == nTyp && strcmp (B[j - 1].name, p[i].name) > 0)); j--) B[j] = B[j - 1], S[j] = S[j - 1];
		const int v = Welcher (p[i].id) - AbFremd;
		B[j] = p[i], S[j] = v >= 0 ? m_FremdStand[v] : BoxStand ();
		if (v >= 0) strcpy (B[j].sender, m_Fremd[v].sender), B[j].senderAb = m_Fremd[v].senderAb;
		if (v >= 0 && nTyp == Box::kGoogle) B[j].laut = m_Fremd[v].laut, B[j].stumm = m_Fremd[v].stumm;
	}
	for (int i = 0; i < k; i++) m_Fremd[i] = B[i], m_FremdStand[i] = S[i];
	m_nFremd = k;
}
boolean CMusikDienst::SuchenGoogle (const char *pHand)
{
	boolean bHand = FALSE;
	static Box B[12];
	int n = 0;
	if (pHand[0])		// von Hand eingetragen und kein Sonos: Der Lautsprecher nennt seinen Namen selbst
	{
		char IP[sizeof m_Hand];
		strcpy (IP, pHand);
		if (char *d = strchr (IP, ':')) *d = 0;
		CString U;
		U.Format ("http://%s:8008/setup/eureka_info?params=name,device_info", IP);
		size_t m;
		char Kennung[60] = "";
		const boolean bDa = m_Http.hole (U, "", m_pPuffer, PUFFER, &m, 5000) == 200 && Json (m_pPuffer)["name"].text (B[0].name, sizeof B[0].name);
		if (bDa && !Json (m_pPuffer)["device_info"]["ssdp_udn"].text (Kennung, sizeof Kennung)) Json (m_pPuffer)["ssdp_udn"].text (Kennung, sizeof Kennung);
		if (Kennung[0])
		{
			char *z = B[0].id;
			*z++ = 'g', *z++ = '-';
			for (const char *q = Kennung; *q; q++) if ((*q >= '0' && *q <= '9') || (*q >= 'a' && *q <= 'z')) *z++ = *q;
			*z = 0;
			strcpy (B[0].ip, IP), strcat (B[0].ip, ":8009"), strcpy (B[0].chef, B[0].id), B[0].typ = Box::kGoogle, n = 1, bHand = TRUE;
		}
	}
	CSocket S (m_pNetz, IPPROTO_UDP);
	if (S.Bind (1904) < 0) return bHand;
	static const u8 Gruppe[] = {224, 0, 0, 251};
	static u8 b[FRAME_BUFFER_SIZE];
	for (unsigned i = 0; i < 60; i++)
	{
		if (i % 20 == 0) S.SendTo (Guss::kFrage, sizeof Guss::kFrage, MSG_DONTWAIT, CIPAddress (Gruppe), 5353);
		CScheduler::Get ()->MsSleep (50);
		CIPAddress Von2;
		u16 nPort;
		for (int k; (k = S.ReceiveFrom (b, sizeof b, MSG_DONTWAIT, &Von2, &nPort)) > 0;)
		{
			static Box F[8];
			CString T;
			Von2.Format (&T);
			for (int f = Guss::finde (b, k, T, F, 8); f-- > 0;)
			{
				int j = 0;
				while (j < n && strcmp (B[j].id, F[f].id)) j++;
				if (j < 12) B[j] = F[f], n += j == n;
			}
		}
	}
	// Wer gerade nicht antwortet, bleibt: Manche Router lassen solche Anfragen nur ab und zu durch
	for (int i = 0; i < m_nFremd && n < 12; i++)
	{
		int j = 0;
		if (m_Fremd[i].typ != Box::kGoogle) continue;
		while (j < n && strcmp (B[j].id, m_Fremd[i].id) && strcmp (B[j].ip, m_Fremd[i].ip)) j++;
		if (j == n) B[n++] = m_Fremd[i];
	}
	Eintragen (B, n, Box::kGoogle);
	CString Z, L;
	for (int i = 0; i < n; i++) L.Format ("%s\t%s\t%s\n", B[i].ip, B[i].id, B[i].name), Z.Append (L);
	DateiSchreiben (GEMERKT_GOOGLE, (const char *) Z, Z.GetLength ());
	return bHand;
}
static boolean GleicherWirt (const char *a, const char *b) 	// zwei Adressen, mit oder ohne Port und Pfad
{
	const auto Ende = [] (char c) { return !c || c == ':' || c == '/'; };
	unsigned i = 0;
	while (!Ende (a[i]) && a[i] == b[i]) i++;
	return i && Ende (a[i]) && Ende (b[i]);
}
boolean CMusikDienst::SuchenDlna (const char *pHand)
{
	enum { Max = 24 };
	static char O[Max][sizeof m_Ort[0]];
	unsigned n = 0;
	boolean bHand = FALSE;
	if (!m_bGesucht) for (; n < m_nOrt; n++) strcpy (O[n], m_Ort[n]);	// die vom letzten Mal, falls das WLAN Rufe an alle verschluckt
	CSocket S (m_pNetz, IPPROTO_UDP);
	if (S.Bind (1905) >= 0 && S.SetOptionBroadcast (TRUE) >= 0)
	{
		static const u8 Gruppe[] = {239, 255, 255, 250};
		static char b[FRAME_BUFFER_SIZE + 1];
		const char *pRuf = Dlna::ruf ();
		u8 IP[4];
		char Hand[sizeof m_Hand];
		strcpy (Hand, pHand);
		if (char *d = strchr (Hand, ':')) *d = 0;
		const boolean bGilt = Hand[0] && IPLesen (Hand, IP);
		CIPAddress Alle;
		Alle.SetBroadcast ();
		for (unsigned i = 0; i < 70; i++)
		{
			if (i % 20 == 0 && i < 60)
			{
				S.SendTo (pRuf, strlen (pRuf), MSG_DONTWAIT, CIPAddress (Gruppe), 1900), S.SendTo (pRuf, strlen (pRuf), MSG_DONTWAIT, Alle, 1900);
				if (bGilt) S.SendTo (pRuf, strlen (pRuf), MSG_DONTWAIT, CIPAddress (IP), 1900);
			}
			CScheduler::Get ()->MsSleep (50);
			CIPAddress Von2;
			u16 nPort;
			for (int k; (k = S.ReceiveFrom (b, FRAME_BUFFER_SIZE, MSG_DONTWAIT, &Von2, &nPort)) > 0;)
			{
				static char Ort[sizeof O[0]];
				b[k] = 0;
				unsigned j = 0;
				if (!Dlna::antwort (b, Ort, sizeof Ort)) continue;
				if (bGilt && GleicherWirt (Ort + 7, Hand)) bHand = TRUE;
				while (j < n && strcmp (O[j], Ort)) j++;
				if (j == n && n < Max) strcpy (O[n++], Ort);
			}
		}
	}
	for (unsigned i = 0; i < n; i++)
	{
		boolean bGoogle = FALSE;	// Viele können beides. Über Google Cast führt der Lautsprecher die Reihenfolge selbst, das ist besser
		for (int k = 0; k < m_nFremd; k++) if (m_Fremd[k].typ == Box::kGoogle && GleicherWirt (m_Fremd[k].ip, O[i] + 7)) bGoogle = TRUE;
		if (!bGoogle) m_Dlna.kennen (O[i]);
	}
	static Box B[Dlna::kGeraete];
	for (int i = 0; i < m_Dlna.n; i++) B[i] = m_Dlna.g[i].b;
	Eintragen (B, m_Dlna.n, Box::kDlna);
	// Merken, auch wer gerade aus ist. Meldet er sich unter neuer Adresse, gilt die
	static char Alt[Dlna::kGeraete][sizeof m_Ort[0]];
	const unsigned nAlt = m_nOrt;
	memcpy (Alt, m_Ort, sizeof Alt);
	m_nOrt = 0;
	for (int i = 0; i < m_Dlna.n; i++) strcpy (m_Ort[m_nOrt++], m_Dlna.g[i].ort);
	for (unsigned i = 0; i < nAlt && m_nOrt < Dlna::kGeraete; i++)
	{
		unsigned j = 0;
		while (j < m_nOrt && !GleicherWirt (m_Ort[j] + 7, Alt[i] + 7)) j++;
		if (j == m_nOrt) strcpy (m_Ort[m_nOrt++], Alt[i]);
	}
	CString Z;
	for (unsigned i = 0; i < m_nOrt; i++) Z.Append (m_Ort[i]), Z.Append ("\n");
	DateiSchreiben (GEMERKT_DLNA, (const char *) Z, Z.GetLength ());
	return bHand;
}
void CMusikDienst::Echos (void)		// alles aus Home Assistant
{
	enum { Max = 20 };
	static Box B[Max];
	static BoxStand S[Max];
	const char *pHaus, *pSchluessel;
	CSprachDienst *pS = CSprachDienst::Get ();
	const boolean bHaus = pS && pS->Haus (&pHaus, &pSchluessel);
	const int nAlle = bHaus ? m_Echo.liste (pHaus, pSchluessel, B, S, Max) : 0;
	if (nAlle < 0) return;
	int n = 0;
	for (int i = 0; i < nAlle; i++)		// was TafflynOS schon selbst erreicht, steht nicht noch einmal da
	{
		boolean bDa = FALSE;
		if (B[i].typ == Box::kHaus)
		{
			for (int k = 0; k < m_Boxen.n; k++) if (!strcasecmp (m_Boxen.b[k].name, B[i].name)) bDa = TRUE;
			for (int k = 0; k < m_nFremd; k++) if ((m_Fremd[k].typ == Box::kGoogle || m_Fremd[k].typ == Box::kDlna) && !strcasecmp (m_Fremd[k].name, B[i].name)) bDa = TRUE;
		}
		if (!bDa) { if (n != i) B[n] = B[i], S[n] = S[i]; n++; }
	}
	static Box T[Max];
	for (unsigned nTyp = Box::kHaus; nTyp <= Box::kEcho; nTyp++)
	{
		int z = 0;
		for (int i = 0; i < n; i++) if ((unsigned) B[i].typ == nTyp) T[z++] = B[i];
		Eintragen (T, z, nTyp);
	}
	const unsigned t = CTimer::Get ()->GetUptime ();
	for (int i = 0; i < n; i++)
	{
		const int k = Welcher (B[i].id) - AbFremd;
		if (k < 0) continue;
		Box &b = m_Fremd[k];
		BoxStand &s = m_FremdStand[k];
		s = S[i];
		if (s.lied[0] || (s.lage == BoxStand::Lage::Aus && t > b.senderAb + 20)) b.sender[0] = 0;
		if (b.sender[0] && s.lage != BoxStand::Lage::Aus) { strcpy (s.quelle, b.sender), s.dauer = 0, s.schlange = false; if (!strcmp (s.titel, s.quelle)) s.titel[0] = 0; }
		if (TReihe *r = Reihe (b.id)) ReihePruefen (*r, k, FALSE);
	}
}

// ---------------------------------------------------------------- Ein Lied nach dem anderen, für Lautsprecher ohne eigene Warteschlange
CMusikDienst::TReihe *CMusikDienst::Reihe (const char *pBox, boolean bNeu)
{
	const unsigned t = CTimer::Get ()->GetUptime ();
	TReihe *f = 0;
	for (unsigned i = 0; i < Reihen; i++)
	{
		TReihe &r = m_pReihe[i];
		if (r.n && !strcmp (r.Box, pBox)) { f = &r; break; }
	}
	if (!bNeu) return f;
	for (unsigned i = 0; !f && i < Reihen; i++) if (!m_pReihe[i].n) f = &m_pReihe[i];
	if (!f) { f = m_pReihe; for (unsigned i = 1; i < Reihen; i++) if (m_pReihe[i].bAn < f->bAn || (m_pReihe[i].bAn == f->bAn && m_pReihe[i].nGenutzt < f->nGenutzt)) f = &m_pReihe[i]; }
	const boolean bZufall = f->n && !strcmp (f->Box, pBox) && f->bZufall, bWieder = f->n && !strcmp (f->Box, pBox) && f->bWieder;
	memset (f, 0, sizeof *f);
	strcpy (f->Box, pBox);
	f->bZufall = bZufall, f->bWieder = bWieder, f->nGenutzt = t;
	return f;
}
void CMusikDienst::ReiheMischen (TReihe &r)	// alles nach dem laufenden Lied
{
	for (unsigned i = r.n; i > r.nNr + 2; i--)
	{
		u32 z;
		ZufallsBytes ((u8 *) &z, 4);
		const unsigned j = r.nNr + 1 + z % (i - r.nNr - 1);
		const TLied l = r.L[i - 1];
		r.L[i - 1] = r.L[j], r.L[j] = l;
	}
}
void CMusikDienst::ReiheSpiele (TReihe &r, int nStelle)
{
	const int k = Welcher (r.Box) - AbFremd;
	r.bAn = FALSE;
	if (k < 0) return;
	const boolean bDlna = m_Fremd[k].typ == Box::kDlna;
	const int d = bDlna ? m_Dlna.finde (r.Box) : -1;
	for (unsigned v = 0; v < 5 && r.nNr < r.n; v++, r.nNr++)	// Was der Lautsprecher nicht mag, wird übersprungen
	{
		static BoxTitel T;
		if (!Karte (r.L[r.nNr], &T)) continue;
		const unsigned t = CTimer::Get ()->GetUptime ();
		if (bDlna ? d >= 0 && m_Dlna.lade (d, T) : m_Echo.spiele (r.Box, T.url))
		{
			r.bAn = TRUE, r.bLief = FALSE, r.nSeit = r.nGesehen = r.nGenutzt = t, r.nRuhe = t + 3, r.nStelle = 0, r.nDauer = T.dauer;
			m_Fremd[k].sender[0] = 0;
			BoxStand &s = m_FremdStand[k];		// gleich zeigen, nicht erst nach der nächsten Frage
			s = BoxStand (), s.lage = BoxStand::Lage::Laedt;
			ReihePruefen (r, k, FALSE);
			if (nStelle > 1) { CScheduler::Get ()->MsSleep (800); if (bDlna ? m_Dlna.springe (d, nStelle) : m_Echo.springe (r.Box, nStelle)) r.nStelle = nStelle; }
			return;
		}
		if (bDlna && !m_Dlna.schaue (d, m_Fremd[k], m_FremdStand[k], &r.bLief)) break;	// gar nicht mehr da
	}
	kopiere (m_Fehler, sizeof m_Fehler, bDlna ? "Der Lautsprecher nimmt das Lied nicht an. Am sichersten geht MP3." : "Home Assistant konnte das Lied dort nicht abspielen.");
}
// Nach jedem Blick auf den Lautsprecher: Läuft es noch, ist es zu Ende, oder hat dort jemand etwas anderes angemacht?
void CMusikDienst::ReihePruefen (TReihe &r, int k, boolean bAnderes)
{
	using L = BoxStand::Lage;
	BoxStand &s = m_FremdStand[k];
	const unsigned t = CTimer::Get ()->GetUptime ();
	CString Lied;
	Lied.Format ("%s%08x", r.L[r.nNr] & AufNas ? "n" : "", (unsigned) (u32) r.L[r.nNr]);
	const boolean bSpielt = s.lage == L::Spielt || s.lage == L::Laedt, bRuhe = t < r.nRuhe;
	if ((bSpielt || s.lage == L::Pause) && !bRuhe && (bAnderes || s.quelle[0] || (s.lied[0] && strcmp (s.lied, Lied)))) { r.n = 0, r.bAn = FALSE; return; }
	if (!r.bAn && s.lage == L::Spielt && !bRuhe && !strcmp (s.lied, Lied)) r.bAn = r.bLief = TRUE;	// am Lautsprecher selbst weitergedrückt
	if (s.lage == L::Spielt && r.bAn && !bRuhe) r.bLief = TRUE, r.nFehler = 0, r.nGesehen = t, r.nStelle = s.stelle ? s.stelle : r.nStelle ? r.nStelle : (int) (t - r.nSeit);
	if (s.lage == L::Pause) r.nGesehen = t, r.nStelle = s.stelle ? s.stelle : r.nStelle;
	if (s.lage == L::Aus && r.bAn && !bRuhe)
	{
		const int nDauer = r.nDauer ? r.nDauer : s.dauer, nWohl = r.nStelle + (int) (t - r.nGesehen);
		if (r.bLief ? !nDauer || nWohl >= nDauer - 6 : t > r.nSeit + 12)
		{
			if (!r.bLief && ++r.nFehler > 3) { r.bAn = FALSE, kopiere (m_Fehler, sizeof m_Fehler, "Der Lautsprecher fängt nicht an zu spielen."); return; }
			if (++r.nNr >= r.n) { r.nNr = 0; if (!r.bWieder) { r.bAn = FALSE; return; } if (r.bZufall) ReiheMischen (r); }
			return ReiheSpiele (r);
		}
		if (r.bLief) r.bAn = FALSE;		// dort angehalten
	}
	if (s.lage == L::Unbekannt || (s.lage == L::Aus && !r.bAn)) return;
	static BoxTitel T;
	if (!Karte (r.L[r.nNr], &T)) return;
	strcpy (s.lied, Lied), s.quelle[0] = 0, s.schlange = true, s.nr = r.nNr + 1, s.von = r.n, s.zufall = r.bZufall, s.wieder = r.bWieder;
	strcpy (s.titel, T.titel), strcpy (s.kuenstler, T.kuenstler), strcpy (s.album, T.album), strcpy (s.bild, T.bild);
	if (T.dauer) s.dauer = T.dauer;
	if (!s.stelle && r.nStelle) s.stelle = r.nStelle;
	if (s.dauer && s.stelle > s.dauer) s.stelle = s.dauer;
}
void CMusikDienst::Schauen (int k)
{
	Box &b = m_Fremd[k];
	if (b.typ == Box::kGoogle) m_Guss.schaue (b.ip, b, m_FremdStand[k]);
	if (b.typ != Box::kDlna) return;
	bool bAnderes = false;
	const int d = m_Dlna.finde (b.id);
	if (d < 0 || !m_Dlna.schaue (d, b, m_FremdStand[k], &bAnderes)) return;
	if (TReihe *r = Reihe (b.id)) ReihePruefen (*r, k, bAnderes);
}

boolean CMusikDienst::Karte (TLied nLied, BoxTitel *pZiel) const
{
	const u32 m = (u32) nLied;
	const boolean bNas = nLied & AufNas;
	int nArt;
	CString U;
	*pZiel = BoxTitel ();
	if (bNas)
	{
		static Sammlung::Lied L;
		if (!CNasDienst::Get () || !CNasDienst::Get ()->Lied (m, &L) || (nArt = Art (L.pfad)) < 0) return FALSE;
		if (L.bild) U.Format ("http://%s:%u/c/%08x", g_Zustand.IP, PORT_MUSIK, L.album), strcpy (pZiel->bild, U);
		strcpy (pZiel->titel, L.titel), strcpy (pZiel->kuenstler, L.kuenstler), strcpy (pZiel->album, L.name), pZiel->dauer = L.dauer;
	}
	else
	{
		const int t = Finde (m);
		if (t < 0) return FALSE;
		const TTitel &T = m_pTitel[t];
		nArt = Art (T.Pfad);
		if (T.nBildLen) U.Format ("http://%s:%u/b/%08x", g_Zustand.IP, PORT_MUSIK, m), strcpy (pZiel->bild, U);
		strcpy (pZiel->titel, T.Titel), strcpy (pZiel->kuenstler, T.Kuenstler), strcpy (pZiel->album, T.Album), pZiel->dauer = T.nDauer;
	}
	const boolean bKlang = !Flach () && !nArt;	// nur MP3
	U.Format ("http://%s:%u/%s%c/%08x.%s", g_Zustand.IP, PORT_MUSIK, bKlang ? "e/" : "", bNas ? 'n' : 'm', m, bKlang ? "wav" : Arten[nArt].pEndung);
	strcpy (pZiel->url, U);
	pZiel->art = bKlang ? "audio/wav" : Arten[nArt].pArt;
	return TRUE;
}
// Marken vorher sammeln: Die Liste kann sich ändern, während die Lautsprecher antworten
unsigned CMusikDienst::Sammeln (const TAuftrag &a, unsigned *pErster)
{
	enum { Max = sizeof m_Lieder / sizeof m_Lieder[0] };
	static u32 I[Max];
	TLied *M = m_Lieder;
	unsigned n = 0;
	CNasDienst *pN = CNasDienst::Get ();
	*pErster = 0;
	if (!strcmp (a.Text, "titel")) M[n++] = a.nLied;
	else if (!strcmp (a.Text, "band"))
	{
		if (a.nWert >= (int) m_nBaender) return 0;
		const TBand &B = m_Band[a.nWert];
		for (; n < B.n; n++) M[n] = B.L[n];
	}
	else if (!strcmp (a.Text, "alles"))		// aus SD-Karte und NAS im Verhältnis ihrer Lieder
	{
		const unsigned nNas = pN ? pN->Zahl () : 0, nAlle = m_nTitel + nNas;
		if (!nAlle) return 0;
		const unsigned k = nAlle <= Max ? m_nTitel : (unsigned) ((u64) Max * m_nTitel / nAlle);
		u32 z;
		ZufallsBytes ((u8 *) &z, 4);
		for (unsigned i = 0; i < k; i++) M[n++] = m_pTitel[(z % m_nTitel + i) % m_nTitel].nMarke;
		const unsigned g = nNas ? pN->Zufall (I, Max - n) : 0;
		for (unsigned i = 0; i < g; i++) M[n++] = I[i] | AufNas;
		for (unsigned i = n; i > 1; i--) { ZufallsBytes ((u8 *) &z, 4); z %= i; const TLied t = M[i - 1]; M[i - 1] = M[z], M[z] = t; }
	}
	else if (a.nLied & AufNas)
	{
		static Sammlung::Lied L;
		if (!pN || !pN->Lied ((u32) a.nLied, &L)) return 0;
		for (const unsigned g = pN->Album (L.album, I, Max); n < g; n++) { if (I[n] == (u32) a.nLied) *pErster = n; M[n] = I[n] | AufNas; }
	}
	else
	{
		const int nStart = Finde ((u32) a.nLied);
		if (nStart < 0) return 0;
		for (unsigned i = 0; i < m_nTitel && n < Max; i++)
			if (m_pTitel[i].nOrdner == m_pTitel[nStart].nOrdner && !strcmp (m_pTitel[i].Album, m_pTitel[nStart].Album))
			{
				if ((int) i == nStart) *pErster = n;
				M[n++] = m_pTitel[i].nMarke;
			}
	}
	return n;
}
boolean CMusikDienst::LiedLesen (const char *p, TLied *pZiel) const
{
	const boolean bNas = *p == 'n';
	u32 m;
	if (!Hex (p + bNas, &m)) return FALSE;
	*pZiel = m | (bNas ? AufNas : 0);
	if (!bNas) return Finde (m) >= 0;
	Sammlung::Lied *L = new Sammlung::Lied;
	const boolean b = CNasDienst::Get () && CNasDienst::Get ()->Lied (m, L);
	delete L;
	return b;
}
boolean CMusikDienst::AbHier (const char *pLied, unsigned *pAnzahl)
{
	TLied l;
	if (!LiedLesen (pLied, &l)) return FALSE;
	for (unsigned i = 0; i < m_nLieder; i++)
		if (m_Lieder[i] == l) return *pAnzahl = m_nLieder - i, memmove (m_Lieder, m_Lieder + i, *pAnzahl * sizeof m_Lieder[0]), TRUE;
	return FALSE;
}
void CMusikDienst::Fremd (const TAuftrag &a, int i)
{
	const auto ist = [&] (const char *p) { return !strcmp (a.Was, p); };
	Box &b = m_Fremd[i];
	BoxStand &s = m_FremdStand[i];
	const boolean bGoogle = b.typ == Box::kGoogle, bDlna = b.typ == Box::kDlna, bEcho = b.typ == Box::kEcho;	// sonst: aus Home Assistant
	const boolean bAn = s.lage == BoxStand::Lage::Spielt || s.lage == BoxStand::Lage::Laedt;
	const Radio *pR = CModulDienst::Get () ? &CModulDienst::Get ()->DasRadio () : 0;
	const int d = bDlna ? m_Dlna.finde (b.id) : -1;
	const unsigned t = CTimer::Get ()->GetUptime ();
	TReihe *r = Reihe (b.id);
	boolean bGut = FALSE;
	if (bDlna && d < 0) return;
	if ((ist ("spiele") || ist ("sender")) && !strcmp (m_LaeuftBox, b.id)) m_nLaeuft = -1;
	if (ist ("spiele") && !bEcho && !strcmp (a.Text, "band")) m_nLaeuft = a.nWert, strcpy (m_LaeuftBox, b.id);
	const auto still = [&] (boolean bStill) { return bGoogle ? m_Guss.stumm (b.ip, bStill) : bDlna ? m_Dlna.stumm (d, bStill) : m_Echo.stumm (b.id, bStill); };
	if (ist ("laut"))
	{
		bGut = bGoogle ? m_Guss.laut (b.ip, a.nWert) : bDlna ? m_Dlna.laut (d, a.nWert) : m_Echo.laut (b.id, a.nWert);
		if (bGut) b.laut = a.nWert;
		if (bGut && b.stumm && a.nWert && still (FALSE)) b.stumm = false;
	}
	else if (ist ("stumm")) { bGut = still (a.nWert); if (bGut) b.stumm = a.nWert; }
	else if (ist ("pause"))
	{
		if (bGoogle) bGut = m_Guss.tu (b.ip, bAn ? s.quelle[0] ? "STOP" : "PAUSE" : "PLAY");
		else if (bAn)
		{
			if (r) r->bAn = FALSE, r->nRuhe = t + 5, r->nStelle = s.stelle;
			bGut = bDlna ? (!s.quelle[0] && m_Dlna.tu (d, "Pause")) || m_Dlna.tu (d, "Stop") : m_Echo.tu (b.id, "media_pause") || (!bEcho && m_Echo.tu (b.id, "media_stop"));
		}
		else if (s.lage == BoxStand::Lage::Pause && (bDlna ? m_Dlna.tu (d, "Play") : m_Echo.tu (b.id, "media_play"))) { bGut = TRUE; if (r) r->bAn = r->bLief = TRUE, r->nGesehen = t, r->nRuhe = t + 3; }
		else if (r) return ReiheSpiele (*r, r->nStelle);
		else bGut = bDlna ? m_Dlna.tu (d, "Play") : m_Echo.tu (b.id, "media_play");
	}
	else if (ist ("weiter"))
	{
		if (r) { r->nNr = a.nWert < 0 ? r->nNr ? r->nNr - 1 : 0 : r->nNr + 1 < r->n ? r->nNr + 1 : 0; return ReiheSpiele (*r); }
		bGut = bGoogle ? m_Guss.weiter (b.ip, a.nWert) : bDlna ? TRUE : m_Echo.tu (b.id, a.nWert < 0 ? "media_previous_track" : "media_next_track");
	}
	else if (ist ("stelle") && !bEcho)
	{
		bGut = bGoogle ? m_Guss.springe (b.ip, a.nWert) : bDlna ? m_Dlna.springe (d, a.nWert) : m_Echo.springe (b.id, a.nWert);
		if (bGut && r) r->nStelle = a.nWert, r->nGesehen = t;
	}
	else if (ist ("modus"))
	{
		if (r) { const boolean bNeu = (a.nWert & 1) && !r->bZufall; r->bZufall = a.nWert & 1, r->bWieder = (a.nWert & 2) != 0; if (bNeu) ReiheMischen (*r); s.zufall = r->bZufall, s.wieder = r->bWieder; return; }
		bGut = bGoogle ? m_Guss.modus (b.ip, a.nWert & 1, a.nWert & 2) : bDlna ? TRUE : m_Echo.modus (b.id, a.nWert & 1, a.nWert & 2);
	}
	else if (ist ("sender") && pR && a.nWert < pR->n)
	{
		static Radio::Sender x;
		x = pR->sender[a.nWert];
		if (r) r->n = 0, r->bAn = FALSE;
		bGut = bGoogle ? m_Guss.sender (b.ip, x.name, x.url, x.logo) : bDlna ? m_Dlna.sender (d, x.name, x.url, x.logo) : m_Echo.sender (b.id, x.name, x.url);
		if (bGut && !bGoogle) { strcpy (b.sender, x.name), b.senderAb = t; if (!bEcho) s = BoxStand (), s.lage = BoxStand::Lage::Laedt, strcpy (s.quelle, x.name); }
	}
	else if (ist ("neu") && bEcho) return;
	else if ((ist ("spiele") || ist ("dahinter")) && bEcho) { kopiere (m_Fehler, sizeof m_Fehler, "Echo-Lautsprecher nehmen keine eigenen Dateien an. Radiosender gehen."); return; }
	else if (!bGoogle && ist ("neu")) { if (r && r->bAn) ReiheSpiele (*r, s.stelle); return; }
	else if (!bGoogle && (ist ("spiele") || ist ("dahinter")))
	{
		unsigned nErster = 0;
		const unsigned n = Sammeln (a, &nErster);
		m_nLieder = 0;
		if (!n) return;
		const boolean bDazu = ist ("dahinter") && r;
		if (!bDazu) r = Reihe (b.id, TRUE);
		const unsigned nMax = sizeof r->L / sizeof r->L[0];
		for (unsigned k = 0; k < n && r->n < nMax; k++) r->L[r->n++] = m_Lieder[k];
		if (bDazu && (r->bAn || s.lage == BoxStand::Lage::Pause)) return;
		if (!bDazu) r->nNr = nErster;
		if (!bDazu && r->bZufall) ReiheMischen (*r);
		return ReiheSpiele (*r);
	}
	else if (ist ("spiele") || ist ("dahinter") || ist ("neu"))
	{
		enum { Happen = 40 };
		static BoxTitel T[Happen];
		unsigned nErster = 0, n = 0;
		if (!ist ("neu")) n = Sammeln (a, &nErster);
		else if (!bAn || !AbHier (s.lied, &n)) return;
		const int nStelle = ist ("neu") ? s.stelle : 0;
		m_nLieder = ist ("dahinter") ? 0 : n;
		if (!n) return;
		boolean bNeu = !ist ("dahinter");
		char IP[sizeof b.ip];
		strcpy (IP, b.ip);
		const unsigned nEin = m_nEin;
		for (unsigned k = bNeu && nErster >= Happen / 2 ? nErster - 3 : 0; k < n;)
		{
			int z = 0, nStart = 0;
			for (; k < n && z < Happen; k++) { if (k == nErster) nStart = z; z += Karte (m_Lieder[k], &T[z]); }
			if (!z) break;
			bGut = bNeu ? m_Guss.lade (IP, T, z, nStart < z ? nStart : 0) : m_Guss.dahinter (IP, T, z);
			if (bNeu && bGut && nStelle > 1) m_Guss.springe (IP, nStelle);
			bNeu = FALSE;
			if (!bGut) break;
			for (unsigned q = m_nAus; m_nEin != nEin && q != m_nEin; q++) if (!strcmp (m_Auftrag[q % Schlange].Was, "spiele")) return;	// etwas Neues ist gewünscht
		}
	}
	else return;
	if (!bGut) kopiere (m_Fehler, sizeof m_Fehler, bGoogle ? "Der Google-Lautsprecher hat nicht mitgemacht. Ist er eingeschaltet?" : bDlna ? "Der Lautsprecher hat nicht mitgemacht. Ist er eingeschaltet?" : "Home Assistant konnte das dort nicht ausführen.");
}

// ---------------------------------------------------------------- Ansagen und Radio von anderswo
void CMusikDienst::Fern (const char *pWas, const char *pBox, int nWert)
{
	if (m_nEin - m_nAus >= Schlange || strlen (pBox) >= sizeof Box::id) return;
	TAuftrag a = {};
	strcpy (a.Was, pWas), strcpy (a.Box, pBox), a.nWert = nWert;
	m_Auftrag[m_nEin % Schlange] = a;
	m_nEin++;
}
boolean CMusikDienst::Zeige (const char *pBox, Box *pZiel, BoxStand *pStand)
{
	m_nGesehen = CTimer::Get ()->GetUptime ();
	const int k = Welcher (pBox) - AbFremd;
	if (k < 0) return FALSE;
	return *pZiel = m_Fremd[k], *pStand = m_FremdStand[k], TRUE;
}
void CMusikDienst::Funde (CString *pZiel, boolean bKomma, boolean bSuche)
{
	static const char *const Art[] = {"Sonos", "Google", "", "", "Echo"};
	if (bSuche && !m_bSucht) { static unsigned nWieder = 0; const unsigned t = CTimer::Get ()->GetUptime (); if (t >= nWieder && (!m_bGesucht || t > 60)) nWieder = t + 60, m_bNeuSuchen = TRUE; }
	for (int i = 0; i < m_nFremd; i++)
	{
		const Box &b = m_Fremd[i];
		pZiel->Append (bKomma || i ? ",{\"ip\":" : "{\"ip\":");
		JsonText (pZiel, b.id), pZiel->Append (",\"name\":"), JsonText (pZiel, b.name), pZiel->Append (",\"art\":"), JsonText (pZiel, Art[(int) b.typ][0] ? Art[(int) b.typ] : b.marke), pZiel->Append ("}");
	}
}
const char *CMusikDienst::Ansage (const char *pBox, const char *pUrl, const char *pText, unsigned nDauer, unsigned nLaut)
{
	auto &A = m_Ansage;
	if (A.nLage != A.Frei) return "Der Lautsprecher ist noch beschäftigt.";
	kopiere (A.Box, sizeof A.Box, pBox), kopiere (A.Url, sizeof A.Url, pUrl);
	A.pText = pText, A.nDauer = nDauer, A.nLaut = nLaut, A.bGut = FALSE;
	A.nLage = A.Wartet;
	for (unsigned i = 0; A.nLage != A.Frei; i++)
	{
		if (A.nLage == A.Wartet && i > 1500) { A.nLage = A.Frei; return "Die Lautsprecher sind noch beschäftigt."; }	// 30 s
		CScheduler::Get ()->MsSleep (20);
	}
	return A.bGut ? "" : "Der Lautsprecher hat die Ansage nicht angenommen. Ist er eingeschaltet?";
}
void CMusikDienst::Wieder (int k, const BoxStand &alt)	// nach einer Ansage: weiter, wo es war. Was nicht von hier kam, lässt sich nicht zurückholen
{
	using L = BoxStand::Lage;
	if (alt.lage != L::Spielt && alt.lage != L::Laedt) return;
	TAuftrag a = {};
	strcpy (a.Box, m_Fremd[k].id);
	const Radio *pR = CModulDienst::Get () ? &CModulDienst::Get ()->DasRadio () : 0;
	for (int i = 0; pR && alt.quelle[0] && i < pR->n; i++) if (!strcmp (pR->sender[i].name, alt.quelle)) { strcpy (a.Was, "sender"), a.nWert = i; return Fremd (a, k); }
	TReihe *r = Reihe (a.Box);
	if (r) return ReiheSpiele (*r, alt.stelle);
	if (m_Fremd[k].typ != Box::kGoogle || !alt.lied[0]) return;
	m_FremdStand[k] = alt;
	strcpy (a.Was, "neu");
	Fremd (a, k);
}
void CMusikDienst::AnsageLauf (void)
{
	auto &A = m_Ansage;
	A.nLage = A.Laeuft;
	int k = Welcher (A.Box) - AbFremd;
	if (k < 0) Suchen (), k = Welcher (A.Box) - AbFremd;
	if (k >= 0)
	{
		static BoxStand alt;
		Box &b = m_Fremd[k];
		TReihe *r = Reihe (b.id);
		if (b.typ == Box::kEcho) A.bGut = m_Echo.sage (b.id, A.pText);
		else if (b.typ == Box::kDlna)
		{
			const int d = m_Dlna.finde (b.id);
			A.bGut = d >= 0 && m_Dlna.ansage (d, A.Url, A.nDauer, A.nLaut);
			if (r) r->nGesehen = CTimer::Get ()->GetUptime (), r->nRuhe = r->nGesehen + 4;
		}
		else if (b.typ == Box::kGoogle)
		{
			m_Guss.schaue (b.ip, b, m_FremdStand[k]);
			alt = m_FremdStand[k];
			A.bGut = m_Guss.ansage (b.ip, A.Url, A.nDauer, A.nLaut);
			Wieder (k, alt);
		}
		else
		{
			const boolean bLief = r && r->bAn;
			if (r) r->bAn = FALSE, r->nRuhe = ~0u;	// die Ansage gehört nicht in die Reihe
			Echos ();
			if ((k = Welcher (A.Box) - AbFremd) >= 0)
			{
				alt = m_FremdStand[k];
				const int nWar = m_Fremd[k].laut;
				const boolean bRuft = m_Fremd[k].ruft;
				if (A.nLaut && nWar >= 0) m_Echo.laut (A.Box, A.nLaut);
				A.bGut = m_Echo.ansage (A.Box, A.Url);
				CScheduler::Get ()->MsSleep (A.nDauer + 1500);
				for (unsigned i = 0; i < 8 && !bRuft; i++)
				{
					Echos ();
					if ((k = Welcher (A.Box) - AbFremd) < 0 || m_FremdStand[k].lage != BoxStand::Lage::Spielt) break;
					CScheduler::Get ()->MsSleep (1000);
				}
				if (A.nLaut && nWar >= 0) m_Echo.laut (A.Box, nWar);
				if (r) r->bAn = bLief, r->nGesehen = CTimer::Get ()->GetUptime (), r->nRuhe = r->nGesehen + 4;
				if (k >= 0 && !bRuft) Wieder (k, alt);
			}
			else if (r) r->nRuhe = 0;
		}
	}
	A.nLage = A.Frei;
}

void CMusikDienst::Spielen (int nChef, const TAuftrag &a)
{
	// „neu“: Der Equalizer ging gerade erst an, dafür braucht die Warteschlange andere Adressen. Das Lied geht an derselben Stelle weiter
	const boolean bDazu = !strcmp (a.Was, "dahinter"), bNeu = !strcmp (a.Was, "neu");
	unsigned nErster = 0, n = 0;
	int nStelle = 0;
	if (bNeu)
	{
		const BoxStand &s = m_Boxen.st[nChef];
		if (!m_Boxen.schaue (nChef) || s.lage != BoxStand::Lage::Spielt || !AbHier (s.lied, &n)) return;
		nStelle = s.stelle;
	}
	else n = Sammeln (a, &nErster);
	m_nLieder = bDazu ? 0 : n;
	if (!n) return;
	char Chef[sizeof Box::id];
	strcpy (Chef, m_Boxen.b[nChef].id);
	if (!bDazu && !m_Boxen.leeren (nChef)) return;
	const unsigned nEin = m_nEin;
	for (unsigned i = 0; i < n; i++)
	{
		if (m_nEin != nEin && i > nErster) for (unsigned k = m_nAus; k != m_nEin; k++) if (!strcmp (m_Auftrag[k % Schlange].Was, "spiele")) return;	// etwas Neues ist gewünscht
		static BoxTitel B;
		nChef = m_Boxen.finde (Chef);
		if (nChef < 0 || !Karte (m_Lieder[i], &B)) continue;
		if (!m_Boxen.anhaengen (nChef, B)) return;
		if (!bDazu && i == nErster) { if (!m_Boxen.abspielen (nChef, i + 1)) return; if (nStelle > 1) m_Boxen.springe (nChef, nStelle); }
	}
}
void CMusikDienst::Ausfuehren (const TAuftrag &a)
{
	const auto ist = [&] (const char *p) { return !strcmp (a.Was, p); };
	m_Boxen.vergissFehler ();
	m_Fehler[0] = 0;
	const int i = Welcher (a.Box);
	if (i >= AbFremd) return Fremd (a, i - AbFremd);
	if (i < 0) return;
	const int c = m_Boxen.chefVon (i);
	if (ist ("spiele") || ist ("favorit") || ist ("sender")) if (!strcmp (m_LaeuftBox, m_Boxen.b[c].id)) m_nLaeuft = -1;
	if (ist ("spiele") && !strcmp (a.Text, "band")) m_nLaeuft = a.nWert, strcpy (m_LaeuftBox, m_Boxen.b[c].id);
	if (ist ("laut")) { m_Boxen.laut (i, a.nWert); if (m_Boxen.b[i].stumm && a.nWert) m_Boxen.stumm (i, false); }
	else if (ist ("stumm")) m_Boxen.stumm (i, a.nWert);
	else if (ist ("klang")) m_Boxen.klangLesen (i);
	else if (ist ("bass")) m_Boxen.bass (i, a.nWert - 10);
	else if (ist ("hoehen")) m_Boxen.hoehen (i, a.nWert - 10);
	else if (ist ("fuelle")) m_Boxen.fuelle (i, a.nWert);
	else if (ist ("name")) m_Boxen.tauf (i, a.Ziel);
	else if (ist ("dazu")) { const int z = m_Boxen.finde (a.Ziel); if (z >= 0) m_Boxen.dazu (i, m_Boxen.chefVon (z)); }
	else if (ist ("allein")) m_Boxen.allein (i);
	else if (ist ("pause")) m_Boxen.pause (c);
	else if (ist ("weiter")) m_Boxen.weiter (c, a.nWert);
	else if (ist ("stelle")) m_Boxen.springe (c, a.nWert);
	else if (ist ("modus")) m_Boxen.modus (c, a.nWert & 1, a.nWert & 2);
	else if (ist ("spiele") || ist ("dahinter") || ist ("neu")) Spielen (c, a);
	else if (ist ("favorit")) m_Boxen.favorit (c, a.Ziel);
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

void CMusikDienst::Favoriten (void)
{
	const int n = m_Boxen.n ? m_Boxen.favoriten (0, m_Fav, FavMax) : 0;
	if (n >= 0) m_nFav = n;
	m_nFavAb = CTimer::Get ()->GetUptime () + 1;
	m_bFavHolen = FALSE;
}
static boolean KlangLesen (const char *p, s8 *pZiel)		// zehn Zahlen von 0 bis 24, 12 ist die Mitte
{
	s8 w[Klangwerk::kBaender];
	for (s8 &v : w)
	{
		int z = 0;
		if (*p < '0' || *p > '9') return FALSE;
		while (*p >= '0' && *p <= '9' && z < 100) z = z * 10 + *p++ - '0';
		if (z > 2 * Klangwerk::kDb) return FALSE;
		v = z - Klangwerk::kDb;
		if (*p == '.') p++;
	}
	return !*p && memcpy (pZiel, w, sizeof w);
}

// ---------------------------------------------------------------- Kassetten: je Zeile ein Lied, „#“ und ein Name fangen eine neue an
void CMusikDienst::BaenderLesen (void)
{
	static char t[Baender * (Bandlang * 10 + 70)];
	t[DateiLesen (GEMERKT_BAND, t, sizeof t - 1)] = 0;
	m_nBaender = 0;
	for (char *p = t; *p;)
	{
		char *z = p;
		while (*p && *p != '\n') p++;
		if (*p) *p++ = 0;
		u32 m;
		if (*z == '#') { if (m_nBaender == Baender) break; TBand &B = m_Band[m_nBaender++]; kopiere (B.Name, sizeof B.Name, z + 1), B.n = 0; }
		else if (m_nBaender && Hex (z + (*z == 'n'), &m)) { TBand &B = m_Band[m_nBaender - 1]; if (B.n < Bandlang) B.L[B.n++] = m | (*z == 'n' ? AufNas : 0); }
	}
}
boolean CMusikDienst::BaenderMerken (void)
{
	CString T, Z;
	for (unsigned i = 0; i < m_nBaender; i++)
	{
		const TBand &B = m_Band[i];
		T.Append ("#"), T.Append (B.Name), T.Append ("\n");
		for (unsigned k = 0; k < B.n; k++) Z.Format ("%s%08x\n", B.L[k] & AufNas ? "n" : "", (u32) B.L[k]), T.Append (Z);
	}
	return DateiSchreiben (GEMERKT_BAND, (const char *) T, T.GetLength ());
}
const char *CMusikDienst::Band (const char *pWas, const char *pForm, TFeld *pFeld)
{
	static const char Nicht[] = "Das geht gerade nicht.", Voll[] = "Die SD-Karte nimmt nichts an.";
	char w[64];
	if (!strcmp (pWas, "band-neu"))
	{
		if (!pFeld (pForm, "name", w, sizeof w) || !w[0]) return "Der Name ist leer oder zu lang.";
		if (m_nBaender == Baender) return "Mehr als zwölf Kassetten passen nicht ins Regal. Lösche zuerst eine.";
		for (char *p = w; *p; p++) if ((u8) *p < 32) *p = ' ';
		TBand &B = m_Band[m_nBaender++];
		strcpy (B.Name, w), B.n = 0;
		return BaenderMerken () ? "" : Voll;
	}
	const int i = pFeld (pForm, "band", w, sizeof w) ? Wert (w, 99) : -1;
	if (i < 0 || i >= (int) m_nBaender) return Nicht;
	if (!strcmp (pWas, "band-weg"))
	{
		m_nBaender--;
		for (unsigned k = i; k < m_nBaender; k++) m_Band[k] = m_Band[k + 1];
		if (m_nLaeuft == i) m_nLaeuft = -1; else if (m_nLaeuft > i) m_nLaeuft--;
		return BaenderMerken () ? "" : Voll;
	}
	TLied l;
	if (strcmp (pWas, "band-auf")) return Nicht;
	if (!pFeld (pForm, "id", w, sizeof w) || !LiedLesen (w, &l)) return "Dieses Lied ist nicht mehr da.";
	TBand &B = m_Band[i];
	if (B.n == Bandlang) return "Diese Kassette ist voll. Es passen 60 Lieder darauf.";
	if (B.n && B.L[B.n - 1] == l) return "Dieses Lied ist schon auf der Kassette.";
	B.L[B.n++] = l;
	return BaenderMerken () ? "" : Voll;
}

void CMusikDienst::Run (void)
{
	f_mkdir (MUSIK);
	m_IP[DateiLesen (GEMERKT, m_IP, sizeof m_IP - 1)] = 0;
	if (char *e = strchr (m_IP, '\n')) *e = 0;
	{	// Google-Lautsprecher vom letzten Mal: IP, Kennung, Name
		static char t[2000];
		static Box B[12];
		t[DateiLesen (GEMERKT_GOOGLE, t, sizeof t - 1)] = 0;
		int n = 0;
		for (char *p = t; *p && n < 12;)
		{
			char *f[3] = {p, 0, 0};
			for (int k = 1; *p && *p != '\n'; p++) if (*p == '\t' && k < 3) *p = 0, f[k++] = p + 1;
			if (*p) *p++ = 0;
			if (!f[2]) continue;
			Box &b = B[n++];
			kopiere (b.ip, sizeof b.ip, f[0]), kopiere (b.id, sizeof b.id, f[1]), kopiere (b.name, sizeof b.name, f[2]), strcpy (b.chef, b.id), b.typ = Box::kGoogle;
		}
		Eintragen (B, n, Box::kGoogle);
	}
	{
		char t[Klangwerk::kBaender * 3 + 4];
		t[DateiLesen (GEMERKT_KLANG, t, sizeof t - 1)] = 0;
		KlangLesen (t, m_Klang);
	}
	{
		static char t[Dlna::kGeraete * sizeof m_Ort[0] + 1];
		t[DateiLesen (GEMERKT_DLNA, t, sizeof t - 1)] = 0;
		for (char *p = t; *p && m_nOrt < Dlna::kGeraete;)
		{
			char *z = p;
			while (*p && *p != '\n') p++;
			if (*p) *p++ = 0;
			if (!strncmp (z, "http://", 7) && strlen (z) < sizeof m_Ort[0]) strcpy (m_Ort[m_nOrt++], z);
		}
	}
	BaenderLesen ();
	boolean bAuf = FALSE;
	unsigned nReihe = 0;
	unsigned nRaum = 0, nSchau = 0, nWieder = 0, nDran = 0, nPause = 60;
	while (1)
	{
		CScheduler::Get ()->MsSleep (40);
		if (m_Ansage.nLage == m_Ansage.Wartet) { AnsageLauf (); continue; }
		// Ansagen und das Modul Radio brauchen von hier nur die Lautsprecher, und auch das nur, wenn es kein Sonos ist
		CSprachDienst *pS = CSprachDienst::Get ();
		const boolean bMusik = modul::An (modul::Musik), bHilft = m_nAus != m_nEin || ((modul::An (modul::Radio) || modul::An (modul::Ansage)) && (m_bNeuSuchen || (pS && IstFremd (pS->Sonos ()))));
		if (!bMusik) for (unsigned i = 0; i < Reihen; i++) m_pReihe[i].n = 0, m_pReihe[i].bAn = FALSE;
		if (!bMusik && !bHilft) { CScheduler::Get ()->MsSleep (100); continue; }
		if (bMusik && !bAuf) bAuf = TRUE, new CNasDienst (m_pNetz), new CStromDienst (m_pNetz), new CMusikServer (this);
		const unsigned t = CTimer::Get ()->GetUptime ();
		if (bMusik && m_bNeuLesen)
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
		if (pS && !pS->Frei ()) continue;	// Erst zu Ende sprechen
		m_Guss.ruhe ();
		// Findet sich nichts, wird die Suche seltener: Wer keinen Sonos hat, soll nicht jede Minute gesucht werden
		const boolean bSchaut = m_nGesehen && t <= m_nGesehen + 12;
		if (m_bNeuSuchen || (!m_bGesucht && t >= nWieder) || (!m_Boxen.n && !m_nFremd && t >= nWieder)) { nPause = m_bNeuSuchen || bSchaut ? 60 : nPause < 1800 ? nPause * 2 : 1800; m_bNeuSuchen = FALSE; nWieder = t + nPause; Suchen (); nRaum = t + 20; nSchau = 0; continue; }
		if (m_nAus != m_nEin)
		{
			const TAuftrag a = m_Auftrag[m_nAus % Schlange];
			m_nAus++;
			Ausfuehren (a);
			nSchau = t;
			continue;
		}
		if (m_bFavHolen) { Favoriten (); continue; }
		if (t >= nReihe)	// Lieder nachlegen, auch wenn niemand die Seite offen hat
		{
			boolean bHaus = FALSE;
			nReihe = t + 4;
			for (unsigned i = 0; i < Reihen; i++)
			{
				TReihe &r = m_pReihe[i];
				const int k = r.n && r.bAn ? Welcher (r.Box) - AbFremd : -1;
				if (k < 0) continue;
				if (m_Fremd[k].typ == Box::kDlna) Schauen (k); else bHaus = TRUE;
			}
			if (bHaus) Echos ();
			for (unsigned i = 0; i < Reihen; i++) { const TReihe &r = m_pReihe[i]; if (r.n && r.bAn && (!r.bLief || !r.nDauer || r.nStelle > r.nDauer - 12)) nReihe = t + 1; }	// kurz vor dem Ende genauer hinsehen
			continue;
		}
		if ((!m_Boxen.n && !m_nFremd) || !bSchaut) continue;
		if (t >= nRaum) { nRaum = t + 20; if (m_Boxen.n && !m_Boxen.lies (m_IP) && t >= nWieder) nWieder = t + 60, Suchen (); else if (!m_Boxen.n) Echos (); continue; }
		if (t < nSchau) continue;
		// Jede Runde ein Raum: So bleibt die Bedienung flink
		if (nDran >= (unsigned) (m_Boxen.n + m_nFremd))
		{
			nDran = 0, nSchau = t + 2;
			for (int k = 0; k < m_nFremd; k++) if (m_Fremd[k].typ >= Box::kHaus) { Echos (); break; }	// alle in einer Antwort
			continue;
		}
		const int i = nDran++;
		if (i >= m_Boxen.n)
		{
			Schauen (i - m_Boxen.n);
			continue;
		}
		m_Boxen.lautLesen (i);
		if (m_Boxen.chefVon (i) == i) m_Boxen.schaue (i);
	}
}

// ---------------------------------------------------------------- von der Seite
const char *CMusikDienst::Befehl (const char *pWas, const char *pForm, TFeld *pFeld, char *pAntwort)
{
	static const char Nicht[] = "Das geht gerade nicht.";
	char w[sizeof Box::id] = "";
	if (!modul::An (modul::Musik)) return "Schalte das Modul zuerst ein.";
	if (!strcmp (pWas, "suchen")) return m_bNeuSuchen = TRUE, m_bGesucht = FALSE, "";
	if (!strcmp (pWas, "lesen")) return m_bNeuLesen = TRUE, m_bLiest = TRUE, "";
	if (!strcmp (pWas, "nas") || !strncmp (pWas, "nas-", 4)) return CNasDienst::Get () ? CNasDienst::Get ()->Befehl (pWas, pForm, pFeld) : Nicht;
	if (!strncmp (pWas, "sp-", 3) || !strncmp (pWas, "yt-", 3)) return CStromDienst::Get () ? CStromDienst::Get ()->Befehl (pWas, pForm, pFeld, pAntwort) : Nicht;
	if (!strncmp (pWas, "band-", 5)) return Band (pWas, pForm, pFeld);
	if (!strcmp (pWas, "eq"))
	{
		const boolean bVorher = Flach ();
		if (!pFeld (pForm, "wert", w, sizeof w) || !KlangLesen (w, m_Klang)) return Nicht;
		m_nKlang++;
		if (!DateiSchreiben (GEMERKT_KLANG, w, strlen (w))) return "Die SD-Karte nimmt nichts an.";
		TAuftrag n = {};
		if (!bVorher || Flach () || !pFeld (pForm, "box", n.Box, sizeof n.Box) || (!m_nLieder && !Reihe (n.Box)) || Welcher (n.Box) < 0 || m_nEin - m_nAus >= Schlange) return "";
		strcpy (n.Was, "neu");
		m_Auftrag[m_nEin % Schlange] = n;
		m_nEin++;
		return "";
	}
	if (!strcmp (pWas, "adresse"))		// wenn die Suche nichts findet
	{
		u8 IP[4];
		if (!pFeld (pForm, "ip", w, sizeof w)) return Nicht;
		char *d = strchr (w, ':');
		if (d) *d = 0;
		if (!IPLesen (w, IP) || (d && (Wert (d + 1, 65535) < 1 || strlen (d + 1) > 5))) return "Das ist keine Adresse, zum Beispiel 192.168.178.40.";
		strcpy (m_Hand, w), strcat (m_Hand, ":"), strcat (m_Hand, d ? d + 1 : "1400");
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
	if (strlen (pWas) >= sizeof a.Was || !pFeld (pForm, "box", a.Box, sizeof a.Box) || Welcher (a.Box) < 0) return Nicht;
	strcpy (a.Was, pWas);
	const boolean bWert = pFeld (pForm, "wert", w, sizeof w);
	const auto ist = [&] (const char *p) { return !strcmp (pWas, p); };
	if (ist ("laut")) { if (!bWert || (a.nWert = Wert (w, 100)) < 0) return Nicht; }
	else if (ist ("stumm")) { if (!bWert || (a.nWert = Wert (w, 1)) < 0) return Nicht; }
	else if (ist ("klang")) ;
	else if (ist ("bass") || ist ("hoehen")) { if (!bWert || (a.nWert = Wert (w, 20)) < 0) return Nicht; }	// 0 bis 20, 10 ist die Mitte
	else if (ist ("fuelle")) { if (!bWert || (a.nWert = Wert (w, 1)) < 0) return Nicht; }
	else if (ist ("name")) { if (!pFeld (pForm, "ziel", a.Ziel, sizeof a.Ziel) || strlen (a.Ziel) > 32 || !a.Ziel[0]) return "Der Name hat 1 bis 32 Zeichen."; }
	else if (ist ("modus")) { if (!bWert || (a.nWert = Wert (w, 3)) < 0) return Nicht; }
	else if (ist ("stelle")) { if (!bWert || (a.nWert = Wert (w, 86400)) < 0) return Nicht; }
	else if (ist ("weiter")) a.nWert = bWert && w[0] == '-' ? -1 : 1;
	else if (ist ("sender")) { if (!bWert || !CModulDienst::Get () || (a.nWert = Wert (w, CModulDienst::Get ()->DasRadio ().n - 1)) < 0) return Nicht; }
	else if (ist ("dazu")) { if (!pFeld (pForm, "ziel", a.Ziel, sizeof a.Ziel) || m_Boxen.finde (a.Ziel) < 0) return Nicht; }
	else if (ist ("spiele") || ist ("dahinter"))
	{
		if (!pFeld (pForm, "art", a.Text, sizeof a.Text)) return Nicht;
		const boolean bId = pFeld (pForm, "id", w, sizeof w);
		if (!strcmp (a.Text, "band")) { if (!bId || (a.nWert = Wert (w, 99)) < 0 || a.nWert >= (int) m_nBaender) return Nicht; if (!m_Band[a.nWert].n) return "Diese Kassette ist noch leer."; }
		else if (!strcmp (a.Text, "titel") || !strcmp (a.Text, "album")) { if (!bId || !LiedLesen (w, &a.nLied)) return "Dieses Lied ist nicht mehr da."; }
		else if (strcmp (a.Text, "alles")) return Nicht;
	}
	else if (ist ("favorit")) { if (Welcher (a.Box) >= AbFremd) return "Favoriten aus der Sonos-App spielen nur auf Sonos."; if (!pFeld (pForm, "id", a.Ziel, sizeof a.Ziel) || strncmp (a.Ziel, "FV:2/", 5)) return Nicht; }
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
	static const char *const Typ[] = {"sonos", "google", "dlna", "haus", "echo"};
	for (int i = 0; i < m_Boxen.n + m_nFremd; i++)
	{
		const int k = i - m_Boxen.n;
		const Box &b = k < 0 ? m_Boxen.b[i] : m_Fremd[k];
		s.f ("%s{\"id\":", i ? "," : ""), s.text (b.id), s.f (",\"name\":"), s.text (b.name), s.f (",\"chef\":"), s.text (k < 0 ? m_Boxen.b[m_Boxen.chefVon (i)].id : b.id), s.f (",\"typ\":\"%s\",\"laut\":%d,\"stumm\":%s", Typ[(int) b.typ], b.laut, b.stumm ? "true" : "false");
		if (b.marke[0]) s.f (",\"marke\":"), s.text (b.marke);
		if (b.bass < 99) s.f (",\"bass\":%d,\"hoehen\":%d,\"fuelle\":%s", b.bass, b.hoehen < 99 ? b.hoehen : 0, b.fuelle ? "true" : "false");
		if (k >= 0 || m_Boxen.chefVon (i) == i)
		{
			const BoxStand &t = k < 0 ? m_Boxen.st[i] : m_FremdStand[k];
			s.f (",\"stand\":{\"lage\":\"%s\",\"titel\":", L[(int) t.lage]), s.text (t.titel), s.f (",\"kuenstler\":"), s.text (t.kuenstler), s.f (",\"album\":"), s.text (t.album), s.f (",\"bild\":"), s.text (t.bild), s.f (",\"quelle\":"), s.text (t.quelle), s.f (",\"lied\":"), s.text (t.lied);
			s.f (",\"stelle\":%d,\"dauer\":%d,\"nr\":%d,\"von\":%d,\"schlange\":%s,\"zufall\":%s,\"wieder\":%s}", t.stelle, t.dauer, t.nr, t.von, t.schlange ? "true" : "false", t.zufall ? "true" : "false", t.wieder ? "true" : "false");
		}
		s.f ("}");
	}
	s.f ("],\"sender\":[");
	if (CModulDienst::Get ()) { const Radio &r = CModulDienst::Get ()->DasRadio (); for (int i = 0; i < r.n; i++) s.f ("%s{\"name\":", i ? "," : ""), s.text (r.sender[i].name), s.f (","), r.bild (s, i), s.f ("}"); }
	s.f ("],\"eq\":{\"an\":%s,\"b\":[", Flach () ? "false" : "true");
	for (int i = 0; i < Klangwerk::kBaender; i++) s.f ("%s%d", i ? "," : "", m_Klang[i]);
	s.f ("]},\"kass\":[");
	for (unsigned i = 0; i < m_nBaender; i++) s.f ("%s{\"n\":", i ? "," : ""), s.text (m_Band[i].Name), s.f (",\"z\":%u}", m_Band[i].n);
	s.f ("],\"band\":%d,\"bandbox\":", m_nLaeuft), s.text (m_LaeuftBox);
	if (CNasDienst::Get ()) s.f (",\"nas\":"), CNasDienst::Get ()->Stand (s);
	if (CStromDienst::Get ()) CStromDienst::Get ()->Stand (s);
	s.f ("}");
	return s.passt () ? s.n : 0;
}
unsigned CMusikDienst::Auskunft (const char *pWas, const char *pParams, TFeld *pFeld, char *pZiel, unsigned nMax)
{
	const auto ist = [&] (const char *p) { return !strcmp (pWas, p); };
	char w[120];
	CNasDienst *pN = CNasDienst::Get ();
	if (ist ("nas-alben") && pN) return pN->Alben (pFeld (pParams, "ab", w, sizeof w) ? strtoul (w, 0, 10) : 0, pZiel, nMax);
	if (ist ("nas-suche") && pN) return pN->Lieder (pFeld (pParams, "q", w, sizeof w) ? w : "", 0, pZiel, nMax);
	if (ist ("nas-album") && pN) { u32 m; return pFeld (pParams, "id", w, sizeof w) && Hex (w, &m) ? pN->Lieder (0, m, pZiel, nMax) : 0; }
	if (ist ("favoriten"))
	{
		Schreiber s{pZiel, nMax};
		if (m_Boxen.n && (!m_nFavAb || CTimer::Get ()->GetUptime () > m_nFavAb + 60)) return m_bFavHolen = TRUE, s.f ("{\"wartet\":1}"), s.n;
		s.f ("{\"l\":[");
		for (int i = 0; i < m_nFav && m_Boxen.n; i++)
		{
			const Boxen::Favorit &f = m_Fav[i];
			s.f ("%s{\"id\":", i ? "," : ""), s.text (f.id), s.f (",\"n\":"), s.text (f.name), s.f (",\"k\":"), s.text (f.art), s.f (",\"bild\":"), s.text (f.bild), s.f ("}");
		}
		s.f ("]}");
		return s.passt () ? s.n : 0;
	}
	if (CStromDienst::Get () && (ist ("sp-listen") || ist ("sp-suche") || ist ("sp-geraete"))) return CStromDienst::Get ()->Auskunft (pWas, pFeld (pParams, "q", w, sizeof w) ? w : "", pZiel, nMax);
	return 0;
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
