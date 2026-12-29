// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
#include "datenbank.h"
#include "aktualisieren.h"
#include "kernel.h"
#include "zustand.h"
#include "daten/packen.h"
#include "module/wetter.h"
#include "daten/sqlite.h"
#include <sqlite3.h>
#include <circle/logger.h>
#include <circle/sched/scheduler.h>
#include <circle/timer.h>
#include <circle/util.h>
#include <fatfs/ff.h>

#define DATEI SD "/tafflynos.db"
#define LAGER SD "/sicherung"
#define HOLEN LAGER "/holen.txt"		// Name der Sicherung, die der nächste Start zurückholt
#define STAPEL 0x40000
#ifndef ALTE_WEG_NACH
#define ALTE_WEG_NACH 600			// Sekunden nach dem Start
#endif
#define STIMMEN_MAX (12u << 20)			// so viel darf gesprochene Sprache belegen
static const char Von[] = "datenbank";

#ifndef TAFFLYN_PC
// Was SQLite aus string.h braucht und Circle nicht hat
extern "C"
{
char *strrchr (const char *p, int c) { const char *r = 0; do if (*p == (char) c) r = p; while (*p++); return (char *) r; }
size_t strspn (const char *p, const char *q) { size_t n = 0; while (p[n] && strchr (q, p[n])) n++; return n; }
size_t strcspn (const char *p, const char *q) { size_t n = 0; while (p[n] && !strchr (q, p[n])) n++; return n; }
}
#endif

namespace datenbank
{
static sqlite3 *s_p;
static boolean s_bPause;			// Pflege läuft: zwischendurch die anderen dranlassen
static u8 *s_pStapel;
static CTask *volatile s_pWer;			// volatile: Der Compiler sieht nicht, dass der Stapelwechsel weiterrechnet
static unsigned s_nTiefe;
static struct { boolean bAn; unsigned nTag, nStunde, nZuletzt, nVorher, nNachher, nDauer; int nErgebnis; } s_Pflege = {TRUE, 6, 3, 0, 0, 0, 0, 0};	// sonntags um drei
static boolean s_bLaeuft, s_bJetzt;
static unsigned s_nSicherung, s_nSicherungKB;	// letzte Sicherung, Uhrzeit und Größe
static boolean s_bSicherungFehler;

// ---------------------------------------------------------------- Dateien für SQLite
struct TDatei { sqlite3_file Basis; FIL F; boolean bOffen; DWORD *pTafel; unsigned nRuhe; };
// FatFs hangelt sich zu jeder Stelle vom Anfang der Datei durch, Eintrag für Eintrag von der Karte. Eine Tafel der Stücke, aus denen die Datei
// besteht, spart das. Wächst die Datei, stimmt sie nicht mehr und FatFs braucht seinen alten Weg. Neu gebaut wird sie nach ein paar Zugriffen ohne Wachstum
static void TafelWeg (TDatei *d) { d->F.cltbl = 0; delete [] d->pTafel; d->pTafel = 0; d->nRuhe = 0; }
static void Tafel (TDatei *d)
{
	if (d->pTafel || ++d->nRuhe < 8) return;
	d->nRuhe = 0;
	if (f_size (&d->F) < 65536) return;
	for (DWORD n = 64; n <= 16384;)
	{
		if (!(d->pTafel = new DWORD[n])) return;
		d->pTafel[0] = n;
		d->F.cltbl = d->pTafel;
		const FRESULT r = f_lseek (&d->F, CREATE_LINKMAP);
		if (r == FR_OK) return;
		const DWORD nSoll = d->pTafel[0];
		TafelWeg (d);
		if (r != FR_NOT_ENOUGH_CORE || nSoll <= n) return;
		n = nSoll + 16;
	}
}
static void Luft (void)
{
	static unsigned n;
	if (s_bPause && ++n % 8 == 0) CScheduler::Get ()->Yield ();
}
static int fZu (sqlite3_file *p) { TDatei *d = (TDatei *) p; TafelWeg (d); if (d->bOffen) f_close (&d->F); d->bOffen = FALSE; return SQLITE_OK; }
static int fLies (sqlite3_file *p, void *z, int n, sqlite3_int64 o)
{
	FIL *f = &((TDatei *) p)->F;
	UINT k = 0;
	Luft ();
	Tafel ((TDatei *) p);
	if ((u64) o < f_size (f) && (f_lseek (f, o) != FR_OK || f_read (f, z, n, &k) != FR_OK)) return SQLITE_IOERR_READ;
	if (k == (UINT) n) return SQLITE_OK;
	memset ((u8 *) z + k, 0, n - k);
	return SQLITE_IOERR_SHORT_READ;
}
static int fSchreib (sqlite3_file *p, const void *q, int n, sqlite3_int64 o)
{
	FIL *f = &((TDatei *) p)->F;
	UINT k = 0;
	Luft ();
	if ((u64) o + n > f_size (f)) TafelWeg ((TDatei *) p); else Tafel ((TDatei *) p);
	if (f_lseek (f, o) != FR_OK || f_tell (f) != (FSIZE_t) o) return SQLITE_FULL;
	if (f_write (f, q, n, &k) != FR_OK) return SQLITE_IOERR_WRITE;
	return k == (UINT) n ? SQLITE_OK : SQLITE_FULL;
}
static int fKuerze (sqlite3_file *p, sqlite3_int64 n) { FIL *f = &((TDatei *) p)->F; TafelWeg ((TDatei *) p); return f_lseek (f, n) == FR_OK && f_truncate (f) == FR_OK ? SQLITE_OK : SQLITE_IOERR_TRUNCATE; }
static int fSicher (sqlite3_file *p, int) { return f_sync (&((TDatei *) p)->F) == FR_OK ? SQLITE_OK : SQLITE_IOERR_FSYNC; }
static int fGroesse (sqlite3_file *p, sqlite3_int64 *n) { *n = f_size (&((TDatei *) p)->F); return SQLITE_OK; }
static int fNichts (sqlite3_file *, int) { return SQLITE_OK; }
static int fFrei (sqlite3_file *, int *b) { *b = 0; return SQLITE_OK; }
static int fSteuer (sqlite3_file *, int, void *) { return SQLITE_NOTFOUND; }
static int fBlock (sqlite3_file *) { return 512; }
static int fArt (sqlite3_file *) { return 0; }
static const sqlite3_io_methods kDatei = {1, fZu, fLies, fSchreib, fKuerze, fSicher, fGroesse, fNichts, fNichts, fFrei, fSteuer, fBlock, fArt, 0, 0, 0, 0, 0, 0};

static int vOeffne (sqlite3_vfs *, const char *pName, sqlite3_file *p, int nWie, int *pWie)
{
	TDatei *d = (TDatei *) p;
	memset (d, 0, sizeof *d);
	if (!pName) return SQLITE_CANTOPEN;		// Zwischenlager liegen im Arbeitsspeicher
	if (f_open (&d->F, pName, FA_READ | FA_WRITE | (nWie & SQLITE_OPEN_CREATE ? FA_OPEN_ALWAYS : FA_OPEN_EXISTING)) != FR_OK) return SQLITE_CANTOPEN;
	d->bOffen = TRUE;
	d->Basis.pMethods = &kDatei;
	if (pWie) *pWie = nWie;
	return SQLITE_OK;
}
static int vWeg (sqlite3_vfs *, const char *p, int) { const FRESULT r = f_unlink (p); return r == FR_OK ? SQLITE_OK : r == FR_NO_FILE ? SQLITE_IOERR_DELETE_NOENT : SQLITE_IOERR_DELETE; }
static int vDa (sqlite3_vfs *, const char *p, int, int *b) { FILINFO I; *b = f_stat (p, &I) == FR_OK && I.fsize; return SQLITE_OK; }
static int vPfad (sqlite3_vfs *, const char *p, int n, char *z) { sqlite3_snprintf (n, z, "%s", p); return SQLITE_OK; }
static int vZufall (sqlite3_vfs *, int n, char *z) { ZufallsBytes ((u8 *) z, n); return n; }
static int vWarte (sqlite3_vfs *, int n) { return n; }
static int vUhr (sqlite3_vfs *, double *p) { *p = CTimer::Get ()->GetUniversalTime () / 86400.0 + 2440587.5; return SQLITE_OK; }
static int vFehler (sqlite3_vfs *, int, char *) { return 0; }
static int vUhr64 (sqlite3_vfs *, sqlite3_int64 *p) { *p = (sqlite3_int64) CTimer::Get ()->GetUniversalTime () * 1000 + 210866760000000LL; return SQLITE_OK; }
static sqlite3_vfs s_Vfs = {2, sizeof (TDatei), 120, 0, "circle", 0, vOeffne, vWeg, vDa, vPfad, 0, 0, 0, 0, vZufall, vWarte, vUhr, vFehler, vUhr64, 0, 0, 0};
extern "C" int sqlite3_os_init (void) { return sqlite3_vfs_register (&s_Vfs, 1); }
extern "C" int sqlite3_os_end (void) { return SQLITE_OK; }

// ---------------------------------------------------------------- Eigener Stapel
// Aufgaben haben oft nur 32 KB Stapel, SQLite braucht mehr. Darum läuft es auf einem eigenen, ohne dass die Aufgabe wechselt
typedef void TRuf (void *);
static void __attribute__ ((noipa)) AufStapel (TRuf *f, void *p, u8 *pOben)
{
#ifdef TAFFLYN_PC			// daten/pruefen_datenbank.cpp
	(void) pOben, f (p);
#elif AARCH == 64
	register u64 x0 asm ("x0") = (u64) p;
	register u64 x1 asm ("x1") = (u64) f;
	register u64 x2 asm ("x2") = (u64) pOben;
	asm volatile ("mov x19, sp\n mov sp, x2\n blr x1\n mov sp, x19\n" : "+r" (x0), "+r" (x1), "+r" (x2) : :
		"x3", "x4", "x5", "x6", "x7", "x8", "x9", "x10", "x11", "x12", "x13", "x14", "x15", "x16", "x17", "x18", "x19", "x30", "v0", "v1", "v2", "v3", "v4", "v5", "v6", "v7",
		"v8", "v9", "v10", "v11", "v12", "v13", "v14", "v15", "v16", "v17", "v18", "v19", "v20", "v21", "v22", "v23", "v24", "v25", "v26", "v27", "v28", "v29", "v30", "v31", "cc", "memory");
#else
	register u32 r0 asm ("r0") = (u32) p;
	register u32 r1 asm ("r1") = (u32) f;
	register u32 r2 asm ("r2") = (u32) pOben;
	asm volatile ("mov r4, sp\n mov sp, r2\n blx r1\n mov sp, r4\n" : "+r" (r0), "+r" (r1), "+r" (r2) : : "r3", "r4", "r12", "lr", "d0", "d1", "d2", "d3", "d4", "d5", "d6", "d7", "cc", "memory");
#endif
}
static boolean Frei (void) { return !s_pWer || s_pWer == CScheduler::Get ()->GetCurrentTask (); }
template <class F> static void Mach (F f)
{
	CScheduler *pS = CScheduler::Get ();
	CTask *pIch = pS->GetCurrentTask ();
	if (s_pWer == pIch) { f (); return; }		// schon auf dem eigenen Stapel
	while (s_pWer) pS->MsSleep (5);			// nur während der Pflege
	s_pWer = pIch;
	AufStapel ([] (void *q) { (*(F *) q) (); }, &f, s_pStapel + STAPEL);
	s_pWer = 0;
}

void Auf (void (*f) (void *), void *p) { Mach ([&] { (*f) (p); }); }

// ---------------------------------------------------------------- Kleine Helfer. Nur auf dem eigenen Stapel aufrufen
static boolean Los (const char *pSql) { const int r = sqlite3_exec (s_p, pSql, 0, 0, 0); if (r != SQLITE_OK) CLogger::Get ()->Write (Von, LogWarning, "%s (%d)", sqlite3_errmsg (s_p), r); return r == SQLITE_OK; }
static boolean Fest (void)		// COMMIT. Klappt es nicht (Karte voll), darf die Klammer nicht offen bleiben, sonst wird nie wieder etwas gespeichert
{
	if (Los ("COMMIT")) return TRUE;
	if (!sqlite3_get_autocommit (s_p)) Los ("ROLLBACK");
	return FALSE;
}
struct Satz		// ein vorbereiteter Befehl. ? der Reihe nach füllen
{
	sqlite3_stmt *p; int n;
	Satz (const char *pSql) : p (0), n (0) { if (s_p && sqlite3_prepare_v2 (s_p, pSql, -1, &p, 0) != SQLITE_OK) CLogger::Get ()->Write (Von, LogWarning, "%s", sqlite3_errmsg (s_p)); }
	~Satz (void) { sqlite3_finalize (p); }
	Satz &t (const char *z) { sqlite3_bind_text (p, ++n, z, -1, SQLITE_STATIC); return *this; }
	Satz &i (s64 v) { sqlite3_bind_int64 (p, ++n, v); return *this; }
	Satz &b (const void *q, unsigned l) { if (l) sqlite3_bind_blob (p, ++n, q, l, SQLITE_STATIC); else sqlite3_bind_zeroblob (p, ++n, 0); return *this; }
	boolean zeile (void) { return p && sqlite3_step (p) == SQLITE_ROW; }
	boolean fertig (void) { return p && sqlite3_step (p) == SQLITE_DONE; }
	s64 z (int k = 0) { return sqlite3_column_int64 (p, k); }
};
static s64 Zahl (const char *pSql) { Satz s (pSql); return s.zeile () ? s.z () : 0; }

static const char Anfang[] =
	"PRAGMA page_size=4096;PRAGMA locking_mode=EXCLUSIVE;PRAGMA journal_mode=PERSIST;PRAGMA synchronous=FULL;PRAGMA journal_size_limit=1048576;PRAGMA cache_size=-1024;";
#define TABELLEN(wo) \
	"CREATE TABLE IF NOT EXISTS " wo "ablage(name TEXT PRIMARY KEY,inhalt BLOB NOT NULL,geaendert INTEGER NOT NULL);" \
	"CREATE TABLE IF NOT EXISTS " wo "verlauf(quelle TEXT NOT NULL,zeit INTEGER NOT NULL,w0 INTEGER,w1 INTEGER,w2 INTEGER,w3 INTEGER,w4 INTEGER,w5 INTEGER,PRIMARY KEY(quelle,zeit))WITHOUT ROWID;"
static const char Tabellen[] = TABELLEN ("")
	"CREATE TABLE IF NOT EXISTS stimme(name TEXT PRIMARY KEY,inhalt BLOB NOT NULL,geaendert INTEGER NOT NULL);"
	"CREATE TABLE IF NOT EXISTS lied(pfad TEXT PRIMARY KEY,groesse INTEGER NOT NULL,angaben BLOB NOT NULL);"
	"CREATE TABLE IF NOT EXISTS protokoll(nr INTEGER PRIMARY KEY,start INTEGER NOT NULL,text TEXT NOT NULL);"
	"CREATE INDEX IF NOT EXISTS protokoll_start ON protokoll(start);"
	"CREATE TABLE IF NOT EXISTS uebernommen(name TEXT PRIMARY KEY,groesse INTEGER NOT NULL,pruef INTEGER NOT NULL);"
	"PRAGMA user_version=1;";

// ---------------------------------------------------------------- Ablage
static const char *Name (const char *p) { return strncmp (p, SD "/", 4) ? p : p + 4; }
static boolean Stimme (const char *n) { return !strncmp (n, "sprache/stimme/", 15); }
boolean Gehoert (const char *pPfad)
{
	const char *n = Name (pPfad);
	static const char *const Einzeln[] = {"wlan.conf", "wlan-gut.txt", "netz.txt", "bruecke.bin", "bruecke-auftrag.bin", "bruecke-fund.bin", "anmeldung.bin", "system.txt", "einrichten.txt", "kabel.txt", "zuruecksetzen.txt", "wesen/bewohner.txt", "wesen/welt.txt", "vorrat/aufgeraeumt.txt", "sicherung/einspielen.tfp"};
	for (const char *e : Einzeln) if (!strcmp (n, e)) return TRUE;
	return !strcmp (n, "wesen/einzug.bin") || !strncmp (n, "wesen/koffer/", 13) || !strncmp (n, "mesh/", 5) || !strncmp (n, "sprache/", 8) || !strncmp (n, "module/", 7) || !strncmp (n, "stammbaum/", 10) || !strncmp (n, "uhr/", 4);
}
static boolean Ablegen (const char *n, const void *p, unsigned l)
{
	Satz s (Stimme (n) ? "INSERT INTO stimme VALUES(?,?,?)ON CONFLICT DO UPDATE SET inhalt=excluded.inhalt,geaendert=excluded.geaendert"
			   : "INSERT INTO ablage VALUES(?,?,?)ON CONFLICT DO UPDATE SET inhalt=excluded.inhalt,geaendert=excluded.geaendert WHERE inhalt IS NOT excluded.inhalt");
	return s.t (n).b (p, l).i (CTimer::Get ()->GetUniversalTime ()).fertig ();
}
unsigned Lesen (const char *pName, void *pZiel, unsigned nMax)
{
	unsigned n = 0;
	const char *k = Name (pName);
	Mach ([&] {
		Satz s (Stimme (k) ? "SELECT inhalt FROM stimme WHERE name=?" : "SELECT inhalt FROM ablage WHERE name=?");
		if (!s.t (k).zeile ()) return;
		const void *q = sqlite3_column_blob (s.p, 0);
		const unsigned l = sqlite3_column_bytes (s.p, 0);
		if (l && l <= nMax) memcpy (pZiel, q, n = l);
	});
	return n;
}
boolean Schreiben (const char *pName, const void *p, unsigned n) { boolean b = FALSE; Mach ([&] { b = Ablegen (Name (pName), p, n); }); return b; }
int Groesse (const char *pName)
{
	int n = -1;
	const char *k = Name (pName);
	Mach ([&] { Satz s (Stimme (k) ? "SELECT length(inhalt)FROM stimme WHERE name=?" : "SELECT length(inhalt)FROM ablage WHERE name=?"); if (s.t (k).zeile ()) n = s.z (); });
	return n;
}
boolean Loeschen (const char *pName)
{
	boolean b = FALSE;
	const char *k = Name (pName);
	Mach ([&] {
		const unsigned l = strlen (k);
		if (l && k[l - 1] == '*')
		{
			b = TRUE;
			static const char *const Q[] = {"DELETE FROM ablage WHERE substr(name,1,?)=substr(?,1,?)", "DELETE FROM stimme WHERE substr(name,1,?)=substr(?,1,?)"};
			for (const char *q : Q) { Satz s (q); b = s.i (l - 1).t (k).i (l - 1).fertig () && b; }
			return;
		}
		Satz s (Stimme (k) ? "DELETE FROM stimme WHERE name=?" : "DELETE FROM ablage WHERE name=?");
		b = s.t (k).fertig ();
	});
	return b;
}
void Liste (const char *pAnfang, TEintrag *pFund, void *pParam)
{
	Mach ([&] {
		const unsigned l = strlen (pAnfang);
		Satz s ("SELECT name,length(inhalt)FROM ablage WHERE substr(name,1,?)=? ORDER BY name");
		s.i (l).t (pAnfang);
		while (s.zeile ()) (*pFund) ((const char *) sqlite3_column_text (s.p, 0), s.z (1), pParam);
	});
}

// ---------------------------------------------------------------- Protokoll, Verlauf, Musik
static unsigned s_nStart;
void ProtokollBeginn (void) { Mach ([] { s_nStart = Zahl ("SELECT max(start)FROM protokoll") + 1; Satz s ("DELETE FROM protokoll WHERE start<=?"); s.i ((s64) s_nStart - 10).fertig (); }); }
boolean Protokoll (const char *pText, unsigned n)
{
	boolean b = FALSE;
	if (!s_p || !s_nStart || !Frei ()) return FALSE;	// auch bei einem Absturz mitten in der Datenbank
	Mach ([&] { Satz s ("INSERT INTO protokoll(start,text)VALUES(?,?)"); s.i (s_nStart); if (s.p) sqlite3_bind_text (s.p, 2, pText, n, SQLITE_STATIC); b = s.fertig (); });
	return b;
}
unsigned ProtokollLesen (unsigned nDavor, char *pZiel, unsigned nMax)
{
	unsigned nGesamt = 0, n = 0;
	Mach ([&] {
		{ Satz s ("SELECT sum(length(CAST(text AS BLOB)))FROM protokoll WHERE start=?"); if (s.i ((s64) s_nStart - nDavor).zeile ()) nGesamt = s.z (); }
		if (!nMax) return;
		unsigned nWeg = nGesamt > nMax ? nGesamt - nMax : 0;
		Satz s ("SELECT CAST(text AS BLOB)FROM protokoll WHERE start=? ORDER BY nr");
		s.i ((s64) s_nStart - nDavor);
		while (s.zeile ())
		{
			const char *q = (const char *) sqlite3_column_blob (s.p, 0);
			unsigned l = sqlite3_column_bytes (s.p, 0);
			const unsigned w = nWeg < l ? nWeg : l;
			nWeg -= w, l -= w;
			if (l > nMax - n) l = nMax - n;
			memcpy (pZiel + n, q + w, l), n += l;
		}
	});
	return nMax ? n : nGesamt;
}
boolean VerlaufSchreiben (const char *pQuelle, const TMinute *p, unsigned n)
{
	boolean b = TRUE;
	Mach ([&] {
		const boolean bAllein = !s_nTiefe;	// sonst schließt Sammeln die Klammer
		if (bAllein) Los ("BEGIN");
		{
		Satz s ("INSERT OR REPLACE INTO verlauf VALUES(?,?,?,?,?,?,?,?)");
		for (unsigned i = 0; i < n && s.p; i++) { s.n = 0; s.t (pQuelle).i (p[i].nZeit); for (int w : p[i].w) s.i (w); b = s.fertig () && b; sqlite3_reset (s.p); }
		b = b && s.p;
		}
		if (bAllein) b = Fest () && b;
	});
	return b;
}
unsigned VerlaufLesen (const char *pQuelle, u32 nAb, unsigned nSchritt, CString *pZiel, unsigned nMax)
{
	unsigned n = 0;
	Mach ([&] {
		Satz s ("SELECT zeit/?2*?2,avg(w0),max(w1),avg(w2),avg(w3),avg(w4),avg(w5)FROM verlauf WHERE quelle=?1 AND zeit>=?3 GROUP BY 1 ORDER BY 1");
		s.t (pQuelle).i (nSchritt ? nSchritt : 60).i (nAb);
		CString T;
		while (n < nMax && s.zeile ())
		{
			T.Format ("%s[%u,%d,%d,%d,%d,%d,%d]", n++ ? "," : "", (unsigned) s.z (0), (int) s.z (1), (int) s.z (2), (int) s.z (3), (int) s.z (4), (int) s.z (5), (int) s.z (6));
			pZiel->Append (T);
		}
	});
	return n;
}
unsigned LiedLesen (const char *pPfad, u32 nGroesse, void *pZiel, unsigned nMax)
{
	unsigned n = 0;
	Mach ([&] {
		Satz s ("SELECT angaben FROM lied WHERE pfad=? AND groesse=?");
		if (!s.t (pPfad).i (nGroesse).zeile ()) return;
		const void *q = sqlite3_column_blob (s.p, 0);
		const unsigned l = sqlite3_column_bytes (s.p, 0);
		if (l && l <= nMax) memcpy (pZiel, q, n = l);
	});
	return n;
}
boolean LiedSchreiben (const char *pPfad, u32 nGroesse, const void *p, unsigned n) { boolean b = FALSE; Mach ([&] { Satz s ("INSERT OR REPLACE INTO lied VALUES(?,?,?)"); b = s.t (pPfad).i (nGroesse).b (p, n).fertig (); }); return b; }
void Sammeln (boolean bBeginn) { Mach ([&] { if (bBeginn) { if (!s_nTiefe++) Los ("BEGIN"); } else if (s_nTiefe && !--s_nTiefe) Fest (); }); }

// ---------------------------------------------------------------- Alte Dateien übernehmen
// Eine Datei gewinnt, wenn sie neu ist oder sich geändert hat. So kann man auch weiter eine wlan.conf von Hand auf die Karte legen
static boolean Uebernehmen (const char *n, unsigned *pZahl)
{
	CString P (SD "/");
	P.Append (n);
	FIL *f = new FIL;
	boolean bGut = f_open (f, P, FA_READ) == FR_OK;
	const unsigned l = bGut ? f_size (f) : 0;
	u8 *b = 0;
	if (bGut)
	{
		UINT k = 0;
		b = new u8[l + 1];
		bGut = b && f_read (f, b, l, &k) == FR_OK && k == l;
		f_close (f);
	}
	delete f;
	if (bGut)
	{
		const s64 c = packen::crc (b, l);
		boolean bBekannt;
		{ Satz s ("SELECT 1 FROM uebernommen WHERE name=? AND groesse=? AND pruef=?"); bBekannt = s.t (n).i (l).i (c).zeile (); }
		if (!bBekannt)
		{
			bGut = Ablegen (n, b, l);
			Satz s ("INSERT OR REPLACE INTO uebernommen VALUES(?,?,?)");
			bGut = s.t (n).i (l).i (c).fertig () && bGut;
			if (bGut) ++*pZahl;
		}
	}
	delete [] b;
	return bGut;
}
static const char *const Ordner[] = {"mesh", "sprache", "module", "sprache/stimme"};
static const char *const Alte[] = {"wlan.conf", "netz.txt", "bruecke.bin", "anmeldung.bin", "system.txt", "einrichten.txt", "kabel.txt", "zuruecksetzen.txt", "wesen/bewohner.txt", "wesen/welt.txt", "vorrat/aufgeraeumt.txt", "sicherung/einspielen.tfp"};
template <class F> static void JedeAlte (unsigned nOrdner, F f)
{
	for (const char *a : Alte) { CString P (SD "/"); P.Append (a); if (f_stat (P, 0) == FR_OK) f (a); }
	DIR *D = new DIR;
	FILINFO *I = new FILINFO;
	for (unsigned o = 0; o < nOrdner; o++)
	{
		CString P (SD "/");
		P.Append (Ordner[o]);
		if (f_opendir (D, P) != FR_OK) continue;
		while (f_readdir (D, I) == FR_OK && I->fname[0])
		{
			const char *e = strrchr (I->fname, '.');
			if (I->fattrib & AM_DIR || (e && !strcmp (e, ".neu"))) continue;
			CString N (Ordner[o]);
			N.Append ("/");
			N.Append (I->fname);
			f ((const char *) N);
		}
		f_closedir (D);
	}
	delete I;
	delete D;
}

// ---------------------------------------------------------------- Gepackte Sicherung
static boolean Name10 (const char *p) { for (unsigned i = 0; i < 10; i++) if (i == 4 || i == 7 ? p[i] != '-' : p[i] < '0' || p[i] > '9') return FALSE; return TRUE; }
static CString SicherungPfad (const char *pTag) { CString P; P.Format (LAGER "/tafflynos-%s.db.gz", pTag); return P; }
unsigned Sicherungen (char (*pTage)[11], unsigned nMax)		// neueste zuerst
{
	DIR D;
	FILINFO I;
	unsigned n = 0;
	if (f_opendir (&D, LAGER) != FR_OK) return 0;
	while (f_readdir (&D, &I) == FR_OK && I.fname[0])
	{
		const char *t = I.fname + 10;
		if (strncmp (I.fname, "tafflynos-", 10) || strlen (t) != 16 || !Name10 (t) || strcmp (t + 10, ".db.gz")) continue;
		I.fname[20] = 0;
		unsigned i = 0;
		while (i < n && strcmp (pTage[i], t) > 0) i++;
		if (i >= nMax) continue;
		if (n < nMax) n++;
		memmove (pTage[i + 1], pTage[i], (n - i - 1) * 11);
		strcpy (pTage[i], t);
	}
	f_closedir (&D);
	return n;
}
static void Tag (CString *pZiel, u32 t)
{
	unsigned nTag = t / 86400, nJahr = 1970, nMonat = 1;
	while (nTag >= (CTimer::IsLeapYear (nJahr) ? 366u : 365u)) nTag -= CTimer::IsLeapYear (nJahr++) ? 366 : 365;
	while (nTag >= CTimer::GetDaysOfMonth (nMonat - 1, nJahr)) nTag -= CTimer::GetDaysOfMonth (nMonat++ - 1, nJahr);
	pZiel->Format ("%04u-%02u-%02u", nJahr, nMonat, nTag + 1);
}
// Die ganze Datenbank braucht gleich etwas, das in keiner Klammer von Sammeln stehen darf
static void Klammern (void) { for (unsigned i = 0; s_nTiefe && i < 600; i++) CScheduler::Get ()->MsSleep (100); }
// Alles außer Protokoll und Zwischenspeichern, als eigene kleine Datenbank im Speicher. Danach sqlite3_free
static u8 *Abzug (unsigned *pLaenge)
{
	u8 *z = 0;
	Klammern ();
	Mach ([&] {
		// Der Platz wird vorher geschätzt: Müsste er wachsen, stünde alles für einen Moment doppelt da
		const s64 nPlatz = (Zahl ("SELECT total(length(inhalt)+length(name)+64)FROM ablage") + Zahl ("SELECT count(*)FROM verlauf") * 48) * 5 / 4 + 0x20000;
		sqlite3_int64 n = 0;
		if (!Los ("ATTACH ':memory:' AS k")) return;
		s_bPause = TRUE;
		u8 *p = nPlatz < 64 << 20 ? (u8 *) sqlite3_malloc64 (nPlatz) : 0;
		if (p && sqlite3_deserialize (s_p, "k", p, 0, nPlatz, SQLITE_DESERIALIZE_RESIZEABLE) != SQLITE_OK) sqlite3_free (p), p = 0;
		if (p)
		{
			const boolean b = Los (TABELLEN ("k.") "INSERT INTO k.ablage SELECT*FROM main.ablage WHERE name<>'sicherung/einspielen.tfp';INSERT INTO k.verlauf SELECT*FROM main.verlauf;PRAGMA k.user_version=1;");
			z = sqlite3_serialize (s_p, "k", &n, SQLITE_SERIALIZE_NOCOPY);
			if (z && (!b || n > 64 << 20)) sqlite3_free (z), z = 0;		// mehr nimmt Annehmen nicht zurück
		}
		s_bPause = FALSE;
		Los ("DETACH k");
		sqlite3_db_release_memory (s_p);	// was die Sicherung alles gelesen hat, braucht danach niemand
		*pLaenge = n;
	});
	return z;
}
// Der Verlauf eines Jahres hätte je Quelle eine halbe Million Zeilen. Der Monitor zeigt ältere Tage ohnehin nur in groben Schritten (CMonitor::Verlauf):
// Nach zwei Tagen genügt ein Wert je zehn Minuten, nach acht Tagen einer je Stunde. Ein Tag nach dem anderen, damit niemand lange wartet
static void Verdichten (void)
{
	const u32 nHeute = CTimer::Get ()->GetUniversalTime () / 86400 * 86400;
	static const struct { unsigned nTage, nSchritt; } Stufe[] = {{8, 3600}, {2, 600}};
	unsigned nTage = 0;
	for (char Quelle[40] = "";;)
	{
		boolean bDa = FALSE;
		Mach ([&] { Satz s ("SELECT min(quelle)FROM verlauf WHERE quelle>?"); if (s.t (Quelle).zeile ()) { const char *q = (const char *) sqlite3_column_text (s.p, 0); if ((bDa = q && strlen (q) < sizeof Quelle)) strcpy (Quelle, q); } });
		if (!bDa) break;
		for (const auto &S : Stufe)
		{
			const u32 nBis = nHeute - S.nTage * 86400;
			for (u32 nAb = 0; nAb < nBis;)
			{
				boolean bGut = FALSE;
				Klammern ();
				Mach ([&] {
					{
						Satz s ("SELECT min(zeit)FROM verlauf WHERE quelle=? AND zeit>=? AND zeit<? AND zeit%?<>0");
						if (!s.t (Quelle).i (nAb).i (nBis).i (S.nSchritt).zeile () || !s.z ()) return;
						nAb = s.z () / 86400 * 86400;
					}
					if (!Los ("BEGIN")) return;
					{
						Satz a ("INSERT OR REPLACE INTO verlauf SELECT quelle,zeit/?1*?1,CAST(round(avg(w0))AS INTEGER),max(w1),CAST(round(avg(w2))AS INTEGER),CAST(round(avg(w3))AS INTEGER),CAST(round(avg(w4))AS INTEGER),CAST(round(avg(w5))AS INTEGER)FROM verlauf WHERE quelle=?2 AND zeit>=?3 AND zeit<?3+86400 GROUP BY zeit/?1");
						Satz b ("DELETE FROM verlauf WHERE quelle=?2 AND zeit>=?3 AND zeit<?3+86400 AND zeit%?1<>0");
						bGut = a.i (S.nSchritt).t (Quelle).i (nAb).fertig () && b.i (S.nSchritt).t (Quelle).i (nAb).fertig ();
					}
					if (bGut) bGut = Fest (); else Los ("ROLLBACK");
				});
				if (!bGut) break;
				nAb += 86400, nTage++;
				CScheduler::Get ()->MsSleep (10);
			}
		}
	}
	if (nTage > 4) CLogger::Get ()->Write (Von, LogNotice, "Verlauf verdichtet, %u Tage", nTage);
}
static boolean Rohschreiben (const char *pPfad, const void *p, unsigned n)
{
	CString Neu (pPfad);
	Neu.Append (".neu");
	FIL F;
	UINT k = 0;
	if (f_open (&F, Neu, FA_WRITE | FA_CREATE_ALWAYS) != FR_OK) return FALSE;
	boolean b = f_write (&F, p, n, &k) == FR_OK && k == n;
	b = f_close (&F) == FR_OK && b;
	if (!b) return f_unlink (Neu), FALSE;		// die halbe Datei nähme sonst der vollen Karte noch mehr Platz
	f_unlink (pPfad);
	return f_rename (Neu, pPfad) == FR_OK;
}
static u8 *Rohlesen (const char *pPfad, unsigned *pLaenge)
{
	FIL F;
	UINT k = 0;
	if (f_open (&F, pPfad, FA_READ) != FR_OK) return 0;
	const unsigned n = f_size (&F);
	u8 *p = n <= 64u << 20 ? new u8[n + 1] : 0;
	const boolean b = p && f_read (&F, p, n, &k) == FR_OK && k == n;
	f_close (&F);
	if (!b) { delete [] p; return 0; }
	return *pLaenge = n, p;
}
boolean Sichern (void)
{
	const u32 t = CTimer::Get ()->GetUniversalTime ();
	unsigned n = 0;
	if (t > 1780000000) Verdichten ();
	u8 *p = Abzug (&n);
	CString T;
	Tag (&T, t);
	f_mkdir (LAGER);
	const CString Fertig (SicherungPfad (T)), Neu (LAGER "/tafflynos.neu");
	struct TZiel { FIL F; unsigned n; } *Z = new TZiel;
	Z->n = 0;
	boolean b = p && f_open (&Z->F, Neu, FA_WRITE | FA_CREATE_ALWAYS) == FR_OK;
	if (b)		// gepackt wird in Stücken gleich auf die Karte, dazwischen kommen die anderen dran
	{
		b = packen::gz (p, n, [] (void *q, const uint8_t *s, size_t l) { TZiel *z = (TZiel *) q; UINT k = 0; const bool g = f_write (&z->F, s, l, &k) == FR_OK && k == l; z->n += l; CScheduler::Get ()->Yield (); return g; }, Z);
		b = f_close (&Z->F) == FR_OK && b;
		if (b) f_unlink (Fertig), b = f_rename (Neu, Fertig) == FR_OK;
		if (!b) f_unlink (Neu);
	}
	n = Z->n;
	delete Z;
	sqlite3_free (p);
	s_bSicherungFehler = !b;
	if (!b) return FALSE;
	s_nSicherung = t, s_nSicherungKB = (n + 1023) / 1024;
	char Tage[32][11];
	const unsigned k = Sicherungen (Tage, 31);
	unsigned nGut = 0;
	for (unsigned i = 0; i < k; i++) if (strcmp (Tage[i], T) <= 0 && ++nGut > 7) f_unlink (SicherungPfad (Tage[i]));	// die letzten sieben bleiben
	for (unsigned i = 0; i < k && nGut >= 7; i++) if (strcmp (Tage[i], T) > 0) f_unlink (SicherungPfad (Tage[i]));	// aus der Zukunft: Da ging die Uhr falsch
	return TRUE;
}
// Prüft einen gepackten Abzug und legt ihn für den nächsten Start bereit
const char *Annehmen (const u8 *p, unsigned n)
{
	const char *pFehler = "Das ist keine Sicherung von TafflynOS, oder sie ist beschädigt.";
	const size_t l = packen::groesse (p, n);
	if (l < 4096 || l > 64u << 20) return pFehler;
	u8 *z = new u8[l];
	if (z && packen::aus (p, n, z, l) && !memcmp (z, "SQLite format 3", 16))
	{
		f_mkdir (LAGER);
		pFehler = Rohschreiben (LAGER "/holen.db", z, l) ? "" : "Auf der SD-Karte ist zu wenig Platz. Es wurde nichts geändert.";
	}
	delete [] z;
	return pFehler;
}
const char *Zurueckholen (const char *pTag)
{
	if (strlen (pTag) != 10 || !Name10 (pTag)) return "Diese Sicherung gibt es nicht.";
	unsigned n = 0;
	u8 *p = Rohlesen (SicherungPfad (pTag), &n);
	const char *f = p ? Annehmen (p, n) : "Diese Sicherung gibt es nicht.";
	delete [] p;
	return f;
}

// ---------------------------------------------------------------- Öffnen
static int Versuch (void)
{
	int r = sqlite3_open_v2 (DATEI, &s_p, SQLITE_OPEN_READWRITE | SQLITE_OPEN_CREATE | SQLITE_OPEN_EXRESCODE, 0);
	if (r == SQLITE_OK) r = sqlite3_exec (s_p, Anfang, 0, 0, 0);
	if (r == SQLITE_OK) r = sqlite3_exec (s_p, Tabellen, 0, 0, 0);
	if (r == SQLITE_OK) { Satz s ("PRAGMA quick_check(1)"); r = s.zeile () && !strcmp ((const char *) sqlite3_column_text (s.p, 0), "ok") ? SQLITE_OK : SQLITE_CORRUPT; }
	if (r != SQLITE_OK) CLogger::Get ()->Write (Von, LogError, "Laesst sich nicht oeffnen: %s (%d)", sqlite3_errmsg (s_p), r), sqlite3_close (s_p), s_p = 0;
	return r;
}
static void PflegeLesen (void)
{
	char t[100];
	t[Lesen ("module/datenbank.txt", t, sizeof t - 1)] = 0;
	unsigned w[8] = {}, k = 0;
	for (const char *p = t; *p && k < 8; k++) { while (*p >= '0' && *p <= '9') w[k] = w[k] * 10 + *p++ - '0'; if (*p) p++; }
	if (k < 7) return;
	s_Pflege = {w[0] != 0, w[1] % 7, w[2] % 24, w[3], w[4], w[5], w[6], (int) w[7]};
}
static boolean PflegeMerken (void)
{
	CString T;
	T.Format ("%u %u %u %u %u %u %u %u\n", s_Pflege.bAn ? 1 : 0, s_Pflege.nTag, s_Pflege.nStunde, s_Pflege.nZuletzt, s_Pflege.nVorher, s_Pflege.nNachher, s_Pflege.nDauer, (unsigned) s_Pflege.nErgebnis);
	return Schreiben ("module/datenbank.txt", (const char *) T, T.GetLength ());
}
boolean Oeffnen (void)
{
	s_pStapel = new u8[STAPEL];
	FILINFO I;
	// Eine Sicherung soll zurück: erst dann tauschen, wenn die alte Datenbank beiseite liegt
	if (f_stat (LAGER "/holen.db", &I) == FR_OK)
	{
		f_unlink (SD "/tafflynos-davor.db");
		f_rename (DATEI, SD "/tafflynos-davor.db");
		f_unlink (DATEI "-journal");
		if (f_rename (LAGER "/holen.db", DATEI) != FR_OK) f_rename (SD "/tafflynos-davor.db", DATEI);
		CLogger::Get ()->Write (Von, LogNotice, "Sicherung zurueckgeholt");
	}
	Mach ([] {
		if (sqlite3_initialize () != SQLITE_OK) return;
		int r = Versuch ();
		if (r == SQLITE_OK) return;
		// Beschädigt: beiseite legen und die neueste heile Sicherung nehmen, sonst frisch anfangen
		f_unlink (SD "/tafflynos-defekt.db");
		f_rename (DATEI, SD "/tafflynos-defekt.db");
		f_unlink (DATEI "-journal");
		char Tage[8][11];
		const unsigned n = Sicherungen (Tage, 7);
		for (unsigned i = 0; i < n && !s_p; i++)
		{
			if (*Zurueckholen (Tage[i])) continue;
			f_unlink (DATEI);
			f_unlink (DATEI "-journal");
			if (f_rename (LAGER "/holen.db", DATEI) == FR_OK && Versuch () == SQLITE_OK) CLogger::Get ()->Write (Von, LogWarning, "War beschaedigt, Stand vom %s zurueckgeholt", Tage[i]);
		}
		if (!s_p) f_unlink (DATEI), f_unlink (DATEI "-journal"), Versuch ();
	});
	if (!s_p) return FALSE;
	if (f_stat (SD "/passwort-vergessen.txt", 0) == FR_OK) Loeschen ("anmeldung.bin"), f_unlink (SD "/anmeldung.bin"), f_unlink (SD "/passwort-vergessen.txt");
	unsigned nNeu = 0;
	Mach ([&] {
		Los ("BEGIN");
		JedeAlte (3, [&] (const char *n) { if (!Uebernehmen (n, &nNeu)) CLogger::Get ()->Write (Von, LogWarning, "%s nicht uebernommen", n); });
		Fest ();
	});
	PflegeLesen ();
	CLogger::Get ()->Write (Von, LogNotice, "SQLite " SQLITE_VERSION ", %u KB, %u alte Dateien uebernommen", (unsigned) (f_stat (DATEI, &I) == FR_OK ? I.fsize / 1024 : 0), nNeu);
	return TRUE;
}
void Schliessen (void) { if (s_p) Mach ([] { while (s_nTiefe) s_nTiefe = 0, Fest (); sqlite3_close (s_p); s_p = 0; }); }

// ---------------------------------------------------------------- Pflege
static unsigned KB (void) { FILINFO I; return f_stat (DATEI, &I) == FR_OK ? I.fsize / 1024 : 0; }
static void Pflegen (void)
{
	const unsigned t0 = CTimer::Get ()->GetUptime ();
	CLogger::Get ()->Write (Von, LogNotice, "Woechentliche Pflege beginnt");
	s_bLaeuft = TRUE;
	const unsigned nVorher = KB ();
	int r = 0;
	if (CTimer::Get ()->GetUniversalTime () > 1780000000) Verdichten ();
	Klammern ();
	Mach ([&] {
		s_bPause = TRUE;
		const u32 t = CTimer::Get ()->GetUniversalTime ();
		{ Satz s ("DELETE FROM verlauf WHERE zeit<?"); s.i ((s64) t - 400 * 86400LL).fertig (); }
		while (Zahl ("SELECT total(length(inhalt))FROM stimme") > STIMMEN_MAX && Los ("DELETE FROM stimme WHERE name IN(SELECT name FROM stimme ORDER BY geaendert LIMIT 8)")) ;
		Los ("DELETE FROM uebernommen WHERE name NOT IN(SELECT name FROM ablage)");
		r = Los ("REINDEX") && Los ("ANALYZE") && Los ("VACUUM") ? 1 : 2;
		Satz s ("PRAGMA integrity_check(1)");
		if (!s.zeile () || strcmp ((const char *) sqlite3_column_text (s.p, 0), "ok")) r = 3;
		s_bPause = FALSE;
		sqlite3_db_release_memory (s_p);
	});
	s_Pflege.nVorher = nVorher, s_Pflege.nNachher = KB (), s_Pflege.nZuletzt = CTimer::Get ()->GetUniversalTime (), s_Pflege.nDauer = CTimer::Get ()->GetUptime () - t0, s_Pflege.nErgebnis = r;
	PflegeMerken ();
	s_bLaeuft = FALSE;
	CLogger::Get ()->Write (Von, r == 1 ? LogNotice : LogWarning, "Pflege fertig: %u statt %u KB, %u s", s_Pflege.nNachher, nVorher, s_Pflege.nDauer);
}
static void Wegraeumen (void)	// die alten Dateien, wenn die neue Fassung ihre Probe bestanden hat
{
	unsigned nWeg = 0, nNeu = 0;
	JedeAlte (4, [&] (const char *n)
	{
		boolean b = FALSE;
		Mach ([&] { b = Uebernehmen (n, &nNeu); });
		CString P (SD "/");
		P.Append (n);
		if (b && f_unlink (P) == FR_OK) nWeg++, Mach ([&] { Satz q ("DELETE FROM uebernommen WHERE name=?"); q.t (n).fertig (); });	// legt sie jemand wieder hin, gilt sie
		CScheduler::Get ()->MsSleep (2);
	});
	for (int i = 3; i >= 0; i--) { CString P (SD "/"); P.Append (Ordner[i]); f_unlink (P); }	// geht nur, wenn sie leer sind
	f_unlink (SD "/protokoll.txt"), f_unlink (SD "/protokoll-davor.txt"), f_unlink (SD "/tafflynos-davor.db");
	if (nWeg) CLogger::Get ()->Write (Von, LogNotice, "%u alte Dateien aufgeraeumt, alles steht in der Datenbank", nWeg);
}
class CPflege : public CTask
{
public:
	CPflege (void) : CTask (0x10000) { SetName (Von); }
	void Run (void) override
	{
		boolean bWeg = FALSE;
		char Tage[8][11];
		if (Sicherungen (Tage, 7)) { FILINFO I; if (f_stat (SicherungPfad (Tage[0]), &I) == FR_OK) s_nSicherungKB = (I.fsize + 1023) / 1024; }
		while (1)
		{
			CScheduler::Get ()->Sleep (5);
			const unsigned nUp = CTimer::Get ()->GetUptime ();
			if (g_Zustand.bNeustart) continue;
			if (!bWeg && nUp > ALTE_WEG_NACH && !CAktualisierung::Probe ()) bWeg = TRUE, Wegraeumen ();
			const u32 t = CTimer::Get ()->GetUniversalTime ();
			if (s_bJetzt) { s_bJetzt = FALSE; Pflegen (); continue; }
			if (t < 1780000000 || nUp < 60) continue;
			// Ab zwei Uhr Weltzeit, also nachts um drei oder vier. War die Basis da aus, holt sie es nach
			CString T;
			Tag (&T, t);
			const unsigned n = Sicherungen (Tage, 7);
			static unsigned nVersuch;
			if ((!n || (t % 86400 >= 7200 && f_stat (SicherungPfad (T), 0) != FR_OK)) && (!nVersuch || nUp - nVersuch > 3600)) nVersuch = nUp, Sichern ();
			const u32 o = Wetter::ortszeit (t);
			if (s_Pflege.bAn && (o / 86400 + 3) % 7 == s_Pflege.nTag && o % 86400 / 3600 == s_Pflege.nStunde && t - s_Pflege.nZuletzt > 86400) Pflegen ();
		}
	}
};
void Starten (void) { if (s_p) new CPflege; }
const char *PflegeSetzen (boolean bAn, unsigned nTag, unsigned nStunde)
{
	if (nTag > 6 || nStunde > 23) return "Wähle einen Wochentag und eine Stunde.";
	s_Pflege.bAn = bAn, s_Pflege.nTag = nTag, s_Pflege.nStunde = nStunde;
	return PflegeMerken () ? "" : "Die SD-Karte nimmt nichts an.";
}
void PflegeJetzt (void) { s_bJetzt = TRUE; }
void Json (CString *pZiel)
{
	CString T;
	char Tage[8][11];
	const unsigned nTage = Sicherungen (Tage, 7);
	unsigned z[5] = {};
	if (!s_bLaeuft && s_p) Mach ([&] { unsigned i = 0; static const char *const Q[] = {"SELECT count(*)FROM ablage", "SELECT count(*)FROM verlauf", "SELECT count(*)FROM protokoll", "SELECT count(*)FROM stimme", "SELECT count(*)FROM lied"}; for (const char *q : Q) z[i++] = Zahl (q); });
	T.Format ("{\"da\":%s,\"version\":\"" SQLITE_VERSION "\",\"kb\":%u,\"zeilen\":[%u,%u,%u,%u,%u],\"pflege\":{\"an\":%s,\"tag\":%u,\"stunde\":%u,\"zuletzt\":%u,\"vorher\":%u,\"nachher\":%u,\"dauer\":%u,\"ergebnis\":%d,\"laeuft\":%s},\"sicherung\":{\"kb\":%u,\"fehler\":%s,\"tage\":[",
		  s_p ? "true" : "false", KB (), z[0], z[1], z[2], z[3], z[4], s_Pflege.bAn ? "true" : "false", s_Pflege.nTag, s_Pflege.nStunde, s_Pflege.nZuletzt, s_Pflege.nVorher, s_Pflege.nNachher, s_Pflege.nDauer, s_Pflege.nErgebnis,
		  s_bLaeuft || s_bJetzt ? "true" : "false", s_nSicherungKB, s_bSicherungFehler ? "true" : "false");
	pZiel->Append (T);
	for (unsigned i = 0; i < nTage; i++) T.Format ("%s\"%s\"", i ? "," : "", Tage[i]), pZiel->Append (T);
	pZiel->Append ("]}}");
}
}
