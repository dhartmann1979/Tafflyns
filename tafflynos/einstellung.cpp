// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
#include "einstellung.h"
#include "datenbank.h"
#include "kernel.h"
#include <circle/logger.h>
#include <circle/util.h>

#define DATEI SD "/system.txt"
#define VORMERK SD "/zuruecksetzen.txt"
#define VORGABE "time.cloudflare.com"
namespace einstellung
{
static struct { boolean bAuto; char Zeit[64]; unsigned nVon, nBis; boolean bGemalt; } E = {TRUE, VORGABE, 0, 0, TRUE};

static void Leeren (const char *pOrdner)
{
	DIR D;
	FILINFO I;
	while (f_opendir (&D, pOrdner) == FR_OK)	// nach jedem Löschen von vorn
	{
		boolean bWeg = FALSE;
		while (!bWeg && f_readdir (&D, &I) == FR_OK && I.fname[0])
		{
			CString P (pOrdner);
			P.Append ("/");
			P.Append (I.fname);
			if (I.fattrib & AM_DIR) Leeren (P);
			bWeg = f_unlink (P) == FR_OK;
		}
		f_closedir (&D);
		if (!bWeg) return;
	}
}

void Laden (void)
{
	if (DateiDa (VORMERK))
	{
		// Einträge und, falls noch da, die Dateien älterer Fassungen
		static const char *const Weg[] = {"wlan.conf", "netz.txt", "bruecke.bin", "anmeldung.bin", "system.txt", "einrichten.txt", "kabel.txt"};
		static const char *const Ordner[] = {"mesh", "sprache", "module", "uhr"};
		for (const char *o : Ordner) { CString P (SD "/"), N (o); P.Append (o); Leeren (P); N.Append ("/*"); datenbank::Loeschen (N); }
		for (const char *w : Weg) { CString P (SD "/"); P.Append (w); f_unlink (P); datenbank::Loeschen (w); }
		Leeren (SD "/sicherung");
		DateiWeg (VORMERK), f_unlink (VORMERK);			// zuletzt: Nach einem Stromausfall geht es weiter
		CLogger::Get ()->Write ("einstellung", LogNotice, "Alles zurueckgesetzt");
	}
	char t[160];
	t[DateiLesen (DATEI, t, sizeof t - 1)] = 0;
	if (strstr (t, "auto=0")) E.bAuto = FALSE;
	if (strstr (t, "gemalt=0")) E.bGemalt = FALSE;
	if (const char *p = strstr (t, "zeit="))
	{
		unsigned n = 0;
		for (p += 5; (u8) *p > ' ' && n < sizeof E.Zeit - 1; p++) E.Zeit[n++] = *p;
		E.Zeit[n] = 0;
		if (!n) strcpy (E.Zeit, VORGABE);
	}
	if (const char *p = strstr (t, "takt="))
	{
		unsigned n[2] = {};
		p += 5;
		for (unsigned &x : n) { while (*p >= '0' && *p <= '9' && x < 10000) x = x * 10 + *p++ - '0'; if (*p == '-') p++; }
		E.nVon = n[0], E.nBis = n[1];
	}
}
static const char *Sichern (void)
{
	CString T;
	T.Format ("auto=%u\nzeit=%s\ntakt=%u-%u\ngemalt=%u\n", E.bAuto ? 1 : 0, E.Zeit, E.nVon, E.nBis, E.bGemalt ? 1 : 0);
	return DateiSchreiben (DATEI, (const char *) T, T.GetLength ()) ? "" : "Die SD-Karte nimmt nichts an.";
}
boolean Auto (void) { return E.bAuto; }
const char *Zeitserver (void) { return E.Zeit; }
const char *SetzeAuto (boolean bAn) { E.bAuto = bAn; return Sichern (); }
const char *SetzeZeitserver (const char *pName)
{
	if (!*pName) pName = VORGABE;
	if (strlen (pName) >= sizeof E.Zeit) return "Der Name ist zu lang.";
	for (const char *p = pName; *p; p++) if (!strchr ("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789.-", *p)) return "Das ist ein Name wie fritz.box oder eine IP-Adresse.";
	strcpy (E.Zeit, pName);
	return Sichern ();
}
unsigned TaktVon (void) { return E.nVon; }
unsigned TaktBis (void) { return E.nBis; }
const char *SetzeTakt (unsigned nVon, unsigned nBis) { E.nVon = nVon, E.nBis = nBis; return Sichern (); }
boolean WeltGemalt (void) { return E.bGemalt; }
const char *SetzeWelt (boolean bGemalt) { E.bGemalt = bGemalt; return Sichern (); }
boolean Zuruecksetzen (void) { return DateiSchreiben (VORMERK, "1", 1); }
}
