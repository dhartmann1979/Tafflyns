// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
#include "speicher.h"
#include "aktualisieren.h"
#include "kernel.h"
#include "zustand.h"
#include <circle/devicenameservice.h>
#include <circle/logger.h>
#include <circle/sched/scheduler.h>
#include <circle/startup.h>
#include <circle/timer.h>
#include <circle/util.h>

static const char Von[] = "speicher";
#define STUECK 0x10000u			// 64 KB
#define RASTER 8192u			// 4 MB: So große Happen löschen SD-Karten am liebsten
#define NEU "SD2:"
CSpeicher *CSpeicher::s_pIch = 0;

// Die neue Partition als eigenes Laufwerk. FatFs sucht unter SD2: das Gerät „emmc2“
class CFenster : public CDevice
{
public:
	CFenster (CDevice *p) : m_p (p), m_nAb (0), m_nLang (0) {}
	void Setzen (u64 nAb, u64 nLang) { m_nAb = nAb, m_nLang = nLang; }
	int Read (void *p, size_t n) override { return m_p->Read (p, n); }
	int Write (const void *p, size_t n) override { return m_p->Write (p, n); }
	u64 Seek (u64 n) override { return m_p->Seek (m_nAb + n) - m_nAb; }
	u64 GetSize (void) const override { return m_nLang; }
private:
	CDevice *m_p;
	u64 m_nAb, m_nLang;
};
static CFenster *s_pFenster;

static u32 Vier (const u8 *p) { return p[0] | p[1] << 8 | p[2] << 16 | (u32) p[3] << 24; }
static void Setz2 (u8 *p, unsigned n) { p[0] = (u8) n, p[1] = (u8) (n >> 8); }
static void Setz4 (u8 *p, u32 n) { Setz2 (p, n & 0xFFFF), Setz2 (p + 2, n >> 16); }
static boolean Lies (CDevice *d, u32 nBlock, void *p, u32 n) { d->Seek ((u64) nBlock * 512); return d->Read (p, n) == (int) n; }
static boolean Schreib (CDevice *d, u32 nBlock, const void *p, u32 n) { d->Seek ((u64) nBlock * 512); return d->Write (p, n) == (int) n; }

void CSpeicher::Starten (void) { if (!s_pIch) s_pIch = new CSpeicher; }

boolean CSpeicher::Lage (void)
{
	m_pKarte = CDeviceNameService::Get ()->GetDevice ("emmc1", TRUE);
	if (!m_pKarte) return FALSE;
	const u64 n = m_pKarte->GetSize ();
	if (!n || n == (u64) -1) return FALSE;
	m_nKarte = n / 512 > 0xFFFFFFFFu ? 0xFFFFFFFFu : (u32) (n / 512);
	alignas (64) u8 b[512];
	if (!Lies (m_pKarte, 0, b, 512) || b[510] != 0x55 || b[511] != 0xAA) return FALSE;
	m_nAb = Vier (b + 454), m_nZahl = Vier (b + 458);
	m_nEnde = m_nAb + m_nZahl;
	m_bFremd = FALSE;
	for (unsigned i = 1; i < 4; i++) if (b[446 + 16 * i + 4]) m_bFremd = TRUE;
	return m_nZahl > 0;
}

const char *CSpeicher::Erweitern (void)
{
	if (m_Lage != Bereit && m_Lage != Gescheitert) return "Das läuft schon.";
	if (CAktualisierung::Probe () || (CAktualisierung::Get () && CAktualisierung::Get ()->Beschaeftigt ())) return "Gerade läuft ein Update. Versuch es in ein paar Minuten noch einmal.";
	if (!Lage ()) return "Ich kann die Aufteilung der Karte nicht lesen.";
	if (m_bFremd) return "Auf der Karte ist noch eine andere Partition. Die fasse ich nicht an.";
	if (m_nEnde > m_nKarte || m_nKarte - m_nEnde < 2u << 20) return "Die Karte ist schon ganz genutzt oder zu klein.";
	m_bLos = TRUE;
	return "";
}

void CSpeicher::Run (void)
{
	CScheduler *pS = CScheduler::Get ();
	pS->Sleep (5);
	Lage ();
	while (1)
	{
		const unsigned t = CTimer::Get ()->GetUptime ();
		if (!m_nGemessen || t - m_nGemessen > 300)
		{
			memset (m_nKB, 0, sizeof m_nKB);
			Messen ("", -1);
			m_nGemessen = t ? t : 1;
		}
		pS->Sleep (1);
		if (!m_bLos) continue;
		m_bLos = FALSE;
		m_pFehler = "";
		CLogger::Get ()->Write (Von, LogNotice, "Erweitere die SD-Karte, %u MB", m_nKarte / 2048);
		m_pPuffer = new u8[STUECK], m_pPuffer2 = new u8[STUECK];
		const boolean bGut = Machen ();
		delete [] m_pPuffer;
		delete [] m_pPuffer2;
		if (!bGut)
		{
			f_unmount (NEU);
			if (!*m_pFehler) m_pFehler = "Die Karte hat nicht alles angenommen. Es bleibt alles, wie es war.";
			m_Lage = Gescheitert;
			CLogger::Get ()->Write (Von, LogError, "Erweitern ging nicht");
			continue;
		}
		m_Lage = Fertig, m_nProzent = 100;
		CLogger::Get ()->Write (Von, LogNotice, "Karte erweitert, Neustart");
		pS->Sleep (4);				// die Seite soll es noch erfahren
		reboot ();
	}
}

// Wer den Platz belegt. nArt: -1 = oberste Ebene
void CSpeicher::Messen (const char *pPfad, int nArt)
{
	DIR D;
	FILINFO I;
	CString P (SD "/");
	P.Append (pPfad);
	if (f_opendir (&D, P) != FR_OK) return;
	while (f_readdir (&D, &I) == FR_OK && I.fname[0])
	{
		const boolean bDaten = !strcmp (I.fname, "mesh") || !strcmp (I.fname, "sprache") || !strcmp (I.fname, "module") || !strcmp (I.fname, "sicherung");
		const char *pEnde = strchr (I.fname, '.');
		const boolean bEigen = pEnde && (!strcmp (pEnde, ".conf") || !strcmp (I.fname, "bruecke.bin") || !strcmp (I.fname, "anmeldung.bin") || (!strcmp (pEnde, ".txt") && strcmp (I.fname, "config.txt")));
		const int a = nArt >= 0 ? nArt : bDaten ? 1 : !strcmp (I.fname, "wesen") ? 2 : !strncmp (I.fname, "protokoll", 9) ? 3 : bEigen ? 1 : 0;
		if (I.fattrib & AM_DIR)
		{
			CString U (pPfad);
			if (*pPfad) U.Append ("/");
			U.Append (I.fname);
			Messen (U, a);
		}
		else m_nKB[a] += (I.fsize + 1023) / 1024;
		CScheduler::Get ()->Yield ();
	}
	f_closedir (&D);
}

boolean CSpeicher::Null (u32 nAb, u32 nZahl)
{
	memset (m_pPuffer, 0, STUECK);
	const u32 nAlle = nZahl;
	while (nZahl)
	{
		const u32 n = nZahl < STUECK / 512 ? nZahl : STUECK / 512;
		if (!Schreib (m_pKarte, nAb, m_pPuffer, n * 512)) return FALSE;
		nAb += n, nZahl -= n;
		m_nProzent = 30 - (u64) nZahl * 30 / nAlle;
		CScheduler::Get ()->Yield ();
	}
	return TRUE;
}

// FAT32 nach der Beschreibung von Microsoft (fatgen103)
boolean CSpeicher::Format (u32 nAb, u32 nZahl)
{
	const u32 nGB = nZahl >> 21;
	const u32 nJe = nGB < 8 ? 8 : nGB < 16 ? 16 : nGB < 32 ? 32 : 64;	// Blöcke je Zuordnungseinheit
	u32 nVorn = 32;
	const u32 nTeiler = (256 * nJe + 2) / 2, nFAT = (u32) (((u64) nZahl - nVorn + nTeiler - 1) / nTeiler);
	nVorn += (RASTER - (nAb + nVorn + 2 * nFAT) % RASTER) % RASTER;		// die Daten beginnen auf einer 4-MB-Grenze
	const u32 nEinheiten = (nZahl - nVorn - 2 * nFAT) / nJe;
	if (nEinheiten < 65525 || nEinheiten > 0x0FFFFFF0) return FALSE;	// weniger wäre FAT16
	if (!Null (nAb, nVorn + 2 * nFAT + nJe)) return FALSE;
	alignas (64) u8 b[512];
	memset (b, 0, sizeof b);
	memcpy (b, "\xEB\x58\x90" "MSWIN4.1", 11);
	Setz2 (b + 11, 512), b[13] = (u8) nJe, Setz2 (b + 14, nVorn), b[16] = 2, b[21] = 0xF8;
	Setz2 (b + 24, 63), Setz2 (b + 26, 255), Setz4 (b + 28, nAb), Setz4 (b + 32, nZahl), Setz4 (b + 36, nFAT);
	Setz4 (b + 44, 2), Setz2 (b + 48, 1), Setz2 (b + 50, 6), b[64] = 0x80, b[66] = 0x29;
	ZufallsBytes (b + 67, 4);
	memcpy (b + 71, "TAFFLYNOS  FAT32   ", 19);
	b[510] = 0x55, b[511] = 0xAA;
	if (!Schreib (m_pKarte, nAb, b, 512) || !Schreib (m_pKarte, nAb + 6, b, 512)) return FALSE;
	memset (b, 0, sizeof b);
	Setz4 (b, 0x41615252), Setz4 (b + 484, 0x61417272), Setz4 (b + 488, nEinheiten - 1), Setz4 (b + 492, 2), Setz4 (b + 508, 0xAA550000);
	if (!Schreib (m_pKarte, nAb + 1, b, 512) || !Schreib (m_pKarte, nAb + 7, b, 512)) return FALSE;
	memset (b, 0, sizeof b);
	Setz4 (b, 0x0FFFFFF8), Setz4 (b + 4, 0x0FFFFFFF), Setz4 (b + 8, 0x0FFFFFFF);
	if (!Schreib (m_pKarte, nAb + nVorn, b, 512) || !Schreib (m_pKarte, nAb + nVorn + nFAT, b, 512)) return FALSE;
	memset (b, 0, sizeof b);
	memcpy (b, "TAFFLYNOS  ", 11), b[11] = 8;			// der Name des Laufwerks
	return Schreib (m_pKarte, nAb + nVorn + 2 * nFAT, b, 512);
}

boolean CSpeicher::Datei (const char *pPfad, boolean bNurVergleichen, unsigned *pAnders)
{
	CString Von (SD), Nach (NEU);
	Von.Append (pPfad), Nach.Append (pPfad);
	for (unsigned nMal = 0; nMal < 3; nMal++)
	{
		static FIL A, B;
		UINT n, m;
		if (f_open (&A, Von, FA_READ) != FR_OK) return FALSE;
		boolean bGleich = f_open (&B, Nach, FA_READ) == FR_OK;
		if (bGleich)
		{
			bGleich = f_size (&A) == f_size (&B);
			while (bGleich)
			{
				if (f_read (&A, m_pPuffer, STUECK, &n) != FR_OK) { f_close (&A), f_close (&B); return FALSE; }
				bGleich = f_read (&B, m_pPuffer2, STUECK, &m) == FR_OK && n == m && !memcmp (m_pPuffer, m_pPuffer2, n);
				if (!bNurVergleichen) CScheduler::Get ()->Yield ();
				if (n < STUECK) break;
			}
			f_close (&B);
		}
		if (bGleich) return f_close (&A) == FR_OK;
		++*pAnders;
		if (f_lseek (&A, 0) != FR_OK || f_open (&B, Nach, FA_WRITE | FA_CREATE_ALWAYS) != FR_OK) { f_close (&A); return FALSE; }
		boolean bGut = TRUE;
		do
		{
			bGut = f_read (&A, m_pPuffer, STUECK, &n) == FR_OK && f_write (&B, m_pPuffer, n, &m) == FR_OK && n == m;
			m_nBytesDa += n;
			if (!bNurVergleichen) m_nProzent = 30 + (m_nBytes ? m_nBytesDa * 60 / m_nBytes : 0), CScheduler::Get ()->Yield ();
			if (m_nProzent > 90) m_nProzent = 90;
		}
		while (bGut && n == STUECK);
		bGut = f_close (&B) == FR_OK && bGut;
		f_close (&A);
		if (!bGut) return FALSE;
	}
	return FALSE;
}

boolean CSpeicher::Ordner (const char *pPfad, boolean bNurVergleichen, unsigned *pAnders)
{
	DIR D;
	FILINFO I;
	CString P (SD), Z (NEU);
	P.Append (*pPfad ? pPfad : "/");
	if (*pPfad)
	{
		Z.Append (pPfad);
		const FRESULT r = f_mkdir (Z);
		if (r != FR_OK && r != FR_EXIST) return FALSE;
	}
	if (f_opendir (&D, P) != FR_OK) return FALSE;
	boolean bGut = TRUE;
	FRESULT r = FR_OK;
	while (bGut && (r = f_readdir (&D, &I)) == FR_OK && I.fname[0])
	{
		CString U (pPfad);
		U.Append ("/");
		U.Append (I.fname);
		if (I.fattrib & AM_DIR) bGut = !strcmp (I.fname, "System Volume Information") || Ordner (U, bNurVergleichen, pAnders);
		else bGut = Datei (U, bNurVergleichen, pAnders);
	}
	f_closedir (&D);
	return bGut && r == FR_OK;
}

boolean CSpeicher::Machen (void)
{
	const u32 nAb = (m_nEnde + RASTER - 1) / RASTER * RASTER, nZahl = (m_nKarte - nAb) / RASTER * RASTER;
	if (!s_pFenster)
	{
		s_pFenster = new CFenster (m_pKarte);
		CDeviceNameService::Get ()->AddDevice ("emmc2", s_pFenster, TRUE);
	}
	s_pFenster->Setzen ((u64) nAb * 512, (u64) nZahl * 512);
	m_Lage = Anlegen, m_nProzent = 0;
	static FATFS s_Fs;
	if (!Format (nAb, nZahl) || f_mount (&s_Fs, NEU, 1) != FR_OK) return FALSE;
	m_Lage = Kopieren;
	m_nBytes = m_nBytesDa = 0;
	for (unsigned k : m_nKB) m_nBytes += (u64) k * 1024;
	unsigned nAnders = 0;
	if (!Ordner ("", FALSE, &nAnders)) return FALSE;
	m_Lage = Vergleichen, m_nProzent = 92;
	CScheduler::Get ()->Sleep (2);
	// Ab hier kommt keine andere Aufgabe mehr dran: Was sich beim Kopieren geändert hat, wird nachgeholt, bis alles gleich ist
	unsigned i = 0;
	do
	{
		nAnders = 0;
		if (!Ordner ("", TRUE, &nAnders)) return FALSE;
	}
	while (nAnders && ++i < 4);
	if (nAnders || f_unmount (NEU) != FR_OK) return FALSE;
	alignas (64) u8 b[512], p[512];
	if (!Lies (m_pKarte, 0, b, 512)) return FALSE;
	static const u8 kEintrag[8] = {0x80, 0xFE, 0xFF, 0xFF, 0x0C, 0xFE, 0xFF, 0xFF};
	memcpy (b + 446, kEintrag, 8);
	Setz4 (b + 454, nAb), Setz4 (b + 458, nZahl);
	if (!Schreib (m_pKarte, 0, b, 512)) return FALSE;
	return Lies (m_pKarte, 0, p, 512) && !memcmp (b, p, 512);
}

void CSpeicher::Json (CString *pZiel)
{
	CString T;
	FATFS *pF;
	DWORD nFrei;
	unsigned nMB = 0, nFreiMB = 0;
	if (f_getfree (SD, &nFrei, &pF) == FR_OK) nMB = (u64) (pF->n_fatent - 2) * pF->csize / 2048, nFreiMB = (u64) nFrei * pF->csize / 2048;
	const boolean bGeht = m_pKarte && !m_bFremd && m_nEnde <= m_nKarte && m_nKarte - m_nEnde >= 2u << 20;
	T.Format ("\"karte\":{\"mb\":%u,\"nutzbar\":%u,\"frei\":%u,\"geht\":%s,\"lage\":%u,\"prozent\":%u,\"fehler\":", m_pKarte ? m_nKarte / 2048 : 0, nMB, nFreiMB, bGeht ? "true" : "false", (unsigned) m_Lage, m_nProzent);
	pZiel->Append (T);
	pZiel->Append ("\"");
	pZiel->Append (m_pFehler);
	T.Format ("\",\"kb\":[%u,%u,%u,%u]}", m_nKB[0], m_nKB[1], m_nKB[2], m_nKB[3]);
	pZiel->Append (T);
}
