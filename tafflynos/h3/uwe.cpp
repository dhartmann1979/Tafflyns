// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
// Der Funkchip des Orange Pi Zero 2: AW859A, das ist ein UWE5622 von Unisoc. Er hängt am zweiten SD-Anschluss (PG0 bis PG5) und braucht seine
// Firmware von der Karte (SD:/firmware/uwe5622). Die Anmeldung mit WPA2 rechnet dieses Programm, nicht der Chip.
// Alles läuft ohne eigene Aufgabe: Pumpe () holt ab, was der Chip hat, und wird vom Netz, vom Warten und vom Suchen gerufen
#include "h3.h"
#include "uwe.h"
#include "../linux/system.h"
#include <bearssl.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#ifndef UWE_PROBE
#include <circle/logger.h>
#include <circle/sched/scheduler.h>
#include <fatfs/ff.h>
#endif

#define ORT "SD:/firmware/uwe5622/"
typedef uint8_t u8_;
typedef uint16_t u16_;
typedef uint32_t u32_;

// ---------------------------------------------------------------- Was darunter liegt. Die Probe (linux/probe/uwe) bringt ihr eigenes mit
#ifdef UWE_PROBE
enum { LogGut, LogSchlecht };
void Melde (int nArt, const char *pFormat, ...);
unsigned Datei (const char *pName, void *pZiel, unsigned nAb, unsigned nMax);
void Pause (unsigned ms);
void Strom (int bAn);
#else
#define LogGut LogNotice
#define LogSchlecht LogWarning
static void Melde (int nArt, const char *pFormat, ...)
{
	va_list V;
	va_start (V, pFormat);
	CLogger::Get ()->WriteV ("uwe", (TLogSeverity) nArt, pFormat, V);
	va_end (V);
}
static unsigned Datei (const char *pName, void *pZiel, unsigned nAb, unsigned nMax)
{
	FIL D;
	UINT n = 0;
	char Pfad[64];
	snprintf (Pfad, sizeof Pfad, ORT "%s", pName);
	if (f_open (&D, Pfad, FA_READ) != FR_OK) return 0;
	if (f_lseek (&D, nAb) != FR_OK || f_read (&D, pZiel, nMax, &n) != FR_OK) n = 0;
	f_close (&D);
	return n;
}
static void Pause (unsigned ms) { CScheduler::Get ()->MsSleep (ms); }
static void Strom (int bAn)
{
	h3_stift_setze (PIO, 6, 18, 0), h3_stift (PIO, 6, 18, 1, 0);	// PG18: aus
	if (!bAn) return;
	setze (PIO + 0x340, 0, 1 << 6);			// Anschluss PG läuft mit 1,8 V
	setze (PIO + 0x344, 1 << 6, 0);
	R32 (0x07000060) = 1 << 16 | 2 << 1 | 1;	// 32 kHz aus dem Quarz (24 MHz durch 750) ...
	h3_stift (PIO, 6, 10, 3, 0);			// ... an PG10
	Pause (20);
	h3_stift_setze (PIO, 6, 18, 1);
	Pause (200);
}
#endif
static unsigned Ms (void) { return (unsigned) (lx_us () / 1000); }
static unsigned Zwei (const u8_ *p) { return p[0] | p[1] << 8; }
static u32_ Vier (const u8_ *p) { return Zwei (p) | (u32_) Zwei (p + 2) << 16; }
static unsigned ZweiB (const u8_ *p) { return p[0] << 8 | p[1]; }
static void Setze2 (u8_ *p, unsigned w) { p[0] = w, p[1] = w >> 8; }
static void Setze4 (u8_ *p, u32_ w) { Setze2 (p, w), Setze2 (p + 2, w >> 16); }

// ---------------------------------------------------------------- SDIO
enum { BLOCK = 840, DIREKT = 0x0F, PAKET = 0x20, PUFFER = 39 * BLOCK };	// PUFFER: höchstens so viel auf einmal
enum { R1 = SdAntwort | SdPruef };
static u8_ *s_pEin, *s_pAus;		// je PUFFER
static int s_bLangsam, s_bSchnell;	// s_bLangsam: 50 MHz ging auf dieser Platine schief, dann bleibt es bei 25. s_bSchnell: läuft gerade mit 50

static int Reg (int nFunktion, u32_ nReg, int nWert)		// nWert < 0: lesen. -1 = Fehler
{
	uint32_t r[4];
	if (!sd_befehl (1, 52, (nWert >= 0 ? 1u << 31 | (nWert & 255) : 0) | (u32_) nFunktion << 28 | nReg << 9, R1, r) || r[0] & 0xCB00) return -1;
	return r[0] & 255;
}
static int Schub (int bSchreiben, u32_ nReg, int bWeiter, void *p, unsigned n)	// ganze Blöcke oder bis 512 Bytes
{
	uint32_t r[4];
	const unsigned nBlock = n % BLOCK || !n ? 0 : n / BLOCK;
	const u32_ Arg = (bSchreiben ? 1u << 31 : 0) | 1u << 28 | (nBlock ? 1u << 27 : 0) | (bWeiter ? 1u << 26 : 0) | nReg << 9 | (nBlock ? nBlock : n & 511);
	return sd_daten (1, 53, Arg, R1 | (bSchreiben ? SdSchreiben : 0), r, nBlock ? BLOCK : n, nBlock ? nBlock : 1) && !(r[0] & 0xCB00)
	       && sd_schiebe (1, bSchreiben, p, n) && (!bSchreiben || sd_belegt (1, 500));
}
static int Ziel (u32_ nAdresse)
{
	for (int i = 0; i < 4; i++) if (Reg (0, 0x15C + i, nAdresse >> 8 * i & 255) < 0) return 0;
	return 1;
}
static int Speicher (int bSchreiben, u32_ nAdresse, void *pDaten, unsigned n)	// im Chip
{
	u8_ *p = (u8_ *) pDaten;
	if (!Ziel (nAdresse)) return 0;
	while (n)
	{
		const unsigned k = n >= BLOCK ? BLOCK : n > 512 ? 512 : n;
		if (!Schub (bSchreiben, DIREKT, 1, p, k)) { Reg (0, 6, 1); return 0; }
		p += k, n -= k;
	}
	return 1;
}
static int Wort (int bSchreiben, u32_ nAdresse, u32_ *p) { return Speicher (bSchreiben, nAdresse, p, 4); }

static int Karte (void)			// wie jede SDIO-Karte
{
	uint32_t r[4] = {0};
	sd_beginne (1);
	if (!sd_takt (1, 400000)) { Melde (LogSchlecht, "Der zweite SD-Anschluss antwortet nicht"); return 0; }
	h3_warte (2000);
	Reg (0, 6, 8);
	sd_befehl (1, 0, 0, SdAnfang, 0);
	h3_warte (2000);
	if (!sd_befehl (1, 5, 0, SdAntwort, r)) { Melde (LogSchlecht, "Der Funkchip antwortet nicht"); return 0; }
	const u32_ nSpannung = r[0] & 0x300000 ? r[0] & 0x300000 : r[0] & 0xFFFF00;
	const unsigned ab = Ms ();
	do
	{
		if (Ms () - ab > 1000 || !sd_befehl (1, 5, nSpannung, SdAntwort, r)) { Melde (LogSchlecht, "Der Funkchip wird nicht bereit: %x", (unsigned) r[0]); return 0; }
		if (!(r[0] >> 31)) Pause (10);
	}
	while (!(r[0] >> 31));
	if (!sd_befehl (1, 3, 0, R1, r) || !sd_befehl (1, 7, r[0] & 0xFFFF0000, R1, r) || !sd_belegt (1, 500)) { Melde (LogSchlecht, "Der Funkchip laesst sich nicht ansprechen"); return 0; }
	const int nBreite = Reg (0, 7, -1);
	if (nBreite < 0 || Reg (0, 7, (nBreite & ~3) | 2) < 0) return 0;
	sd_breite (1, 1);
	if (!sd_takt (1, 25000000)) return 0;
	h3_warte (1000);
	if (Reg (0, 2, 2) < 0) return 0;			// Funktion 1 an
	const unsigned nSeit = Ms ();
	while (!(Reg (0, 3, -1) & 2)) if (Ms () - nSeit > 1000) { Melde (LogSchlecht, "Der Funkchip schaltet nicht ein"); return 0; } else Pause (5);
	if (Reg (0, 0x110, BLOCK & 255) < 0 || Reg (0, 0x111, BLOCK >> 8) < 0) return 0;
	s_bSchnell = 0;
	const int nGang = s_bLangsam ? -1 : Reg (0, 0x13, -1);	// kann er den schnellen Gang?
	if (nGang < 0 || !(nGang & 1) || Reg (0, 0x13, 2) < 0) return 1;
	s_bSchnell = 1;
	if (!sd_takt (1, 50000000)) return 0;
	h3_warte (1000);
	for (int i = 0; i < 50; i++) if (Reg (0, 0x110, -1) != (BLOCK & 255) || Reg (0, 0x111, -1) != BLOCK >> 8) return 0;
	return 1;
}
static void Gestolpert (void)			// eine Übertragung kam nicht heil an. Häuft sich das, geht es langsamer weiter
{
	static unsigned s_nMal, s_nAb;
	Reg (0, 6, 1);
	if (!s_bSchnell) return;
	if (Ms () - s_nAb > 60000) s_nMal = 0, s_nAb = Ms ();
	if (++s_nMal < 3) return;
	Melde (LogSchlecht, "Die Leitung zum Funkchip macht Fehler, weiter mit 25 MHz");
	s_bLangsam = 1, s_bSchnell = s_nMal = 0;
	Reg (0, 0x13, 0);
	sd_takt (1, 25000000);
	h3_warte (1000);
}

// ---------------------------------------------------------------- Firmware laden. Danach will der Chip einmal wissen, ob ein Treiber für ihn spricht
static u8_ Mehr (u8_ a, u8_ b, u8_ c) { return (a & b) ^ (a & c) ^ (b & c); }
static u8_ Wahl (u8_ a, u8_ b, u8_ c) { return (a & b) ^ (~a & c); }
static void Streuen (const u8_ *pSaat, u8_ *p)	// 4 Bytes werden 36
{
	u8_ h[32];
	br_sha256_context C;
	br_sha256_init (&C), br_sha256_update (&C, pSaat, 4), br_sha256_out (&C, h);
	for (int i = 0; i < 4; i++) memcpy (p + 9 * i, h + 8 * i, 8), p[9 * i + 8] = pSaat[i];
}
void uwe_antwort (const unsigned char *pEin, unsigned char *pAus)
{
	u8_ Saat[4], b[36];
	for (int i = 0; i < 4; i++) Saat[i] = Mehr (pEin[3 * i], pEin[3 * i + 1], pEin[3 * i + 2]) ^ pEin[i + 12];
	Streuen (Saat, b);
	for (int i = 0; i < 12; i++) pAus[i] = Mehr (b[3 * i], b[3 * i + 1], b[3 * i + 2]);
	for (int i = 0; i < 4; i++) Saat[i] = Wahl (pAus[3 * i], pAus[3 * i + 1], pAus[3 * i + 2]);
	Streuen (Saat, b);
	for (int i = 0; i < 12; i++) pAus[i] = Wahl (b[3 * i], b[3 * i + 1], b[3 * i + 2]);
	for (int i = 0; i < 4; i++) pAus[i + 12] = Mehr (pAus[3 * i], pAus[3 * i + 1], pAus[3 * i + 2]) ^ Saat[i];
}

enum : u32_ { CHIP = 0x4083C208, RUHE = 0x40088288, PROGRAMM = 0x40500000, STAND = 0x405E73B0, WARTET = 0xF0F0F0F1, GESCHRIEBEN = 0xF0F0F0F2, FRAGT = 0xF0F0F0F6, GEANTWORTET = 0xF0F0F0F7, LAEUFT = 0xF0F0F0FF };
static int Laden (void)
{
	u32_ w = 0;
	if (!Wort (0, CHIP, &w)) { Melde (LogSchlecht, "Der Chip laesst sich nicht lesen"); return 0; }
	Melde (LogGut, "Chip %08x", (unsigned) w);
	if (w >> 16 != 0x2355) return 0;
	static u8_ s_Teil[32768] __attribute__ ((aligned (4)));
	unsigned n, nAb = 0;
	const unsigned t = Ms ();
	while ((n = Datei ("wcnmodem.bin", s_Teil, nAb, sizeof s_Teil)))
	{
		if (!Speicher (1, PROGRAMM + nAb, s_Teil, (n + 3) & ~3u)) { Melde (LogSchlecht, "Laden scheitert bei %u", nAb); return 0; }
		nAb += n;
		if (n < sizeof s_Teil) break;
		Pause (1);
	}
	if (nAb < 100000) { Melde (LogSchlecht, "Es fehlt " ORT "wcnmodem.bin"); return 0; }
	if (!Wort (0, RUHE, &w)) return 0;
	w &= ~1u;
	if (!Wort (1, RUHE, &w)) return 0;
	unsigned nLage = 0;
	for (int i = 0; i < 100; i++)
	{
		if (!Wort (0, STAND, &w)) { Melde (LogSchlecht, "Der Chip antwortet beim Start nicht mehr"); return 0; }
		nLage = w;
		if (w == LAEUFT) { Melde (LogGut, "Firmware laeuft, %u KB in %u ms, Leitung %u MHz", nAb / 1024, Ms () - t, s_bSchnell ? 50 : 25); return 1; }
		if (w == WARTET)
		{
			w = 1 | 1 << 4 | 1 << 11 | 2 << 18;	// ein Puffer am Stück, 840 Bytes, Meldung über die Datenleitung
			if (!Wort (1, STAND + 0x1C, &w) || !(w = GESCHRIEBEN, Wort (1, STAND, &w))) return 0;
		}
		else if (w == FRAGT)
		{
			u8_ e[16] __attribute__ ((aligned (4))), a[16] __attribute__ ((aligned (4)));
			if (!Speicher (0, STAND + 0x40, e, 16)) return 0;
			uwe_antwort (e, a);
			if (!Speicher (1, STAND + 0x40, a, 16) || !(w = GEANTWORTET, Wort (1, STAND, &w))) return 0;
		}
		Pause (20);
	}
	Melde (LogSchlecht, "Die Firmware wird nicht fertig: %08x", nLage);
	return 0;
}

// ---------------------------------------------------------------- Pakete. Mehrere in einem Schub, jedes mit einem Kopf von 4 Bytes, am Ende ein leerer
enum { BLAU = 3, BEFEHLE = 8, DATEN = 10, VON_BLAU = 5, VON_BEFEHLE = 10, VON_DATEN = 12 };	// Kanäle zum Chip und zurück
enum { ArtBefehl, ArtEreignis, ArtDaten, ArtEmpfang };
static unsigned s_nAus;
static u8_ *Dazu (unsigned nKanal, unsigned n)			// Platz für ein Paket
{
	u8_ *p = s_pAus + s_nAus;
	Setze4 (p, n << 7 | nKanal << 24);
	s_nAus += 4 + ((n + 3) & ~3u);
	return p + 4;
}
static int Ab (void)
{
	Setze4 (s_pAus + s_nAus, 1u << 23);
	s_nAus += 4;
	const unsigned n = (s_nAus + BLOCK - 1) / BLOCK * BLOCK;
	memset (s_pAus + s_nAus, 0, n - s_nAus);
	s_nAus = 0;
	for (int i = 0; i < 3; i++)
	{
		if (Schub (1, PAKET, 0, s_pAus, n)) return 1;
		const int bVorher = s_bSchnell;
		Gestolpert ();
		if (bVorher && !s_bSchnell) i = -1;		// langsamer geworden: neue Versuche
		h3_warte (100);
	}
	Melde (LogSchlecht, "Senden an den Chip scheitert");
	return 0;
}

// ---------------------------------------------------------------- Befehle. Der Chip nimmt immer nur einen, der nächste geht nach der Antwort hinaus
enum { GET_INFO = 1, SET_REGDOM, OPEN, CLOSE, POWER_SAVE, SYNC_VERSION = 9, CONNECT, SCAN, DISCONNECT = 13, KEY, GET_STATION = 16, START_AP, TX_MGMT = 21, REGISTER_FRAME, REMAIN_CHAN, CANCEL_REMAIN, SET_IE, BUENDELN = 40, BA = 68, TX_DATA = 72, DOWNLOAD_INI = 76 };
struct TAntwort { volatile int nFertig; int nStatus; unsigned nKanal, n; u8_ Daten[300]; };	// nFertig: 1 = da, -1 = ausgeblieben
struct TBefehl { u8_ nNr, nWer; u16_ n; u32_ nZeichen; unsigned nFrist; TAntwort *pAntwort; u8_ *p; };
enum { PLAETZE = 16 };
static TBefehl s_Reihe[PLAETZE];
static unsigned s_nVorn, s_nBefehle, s_nSeit, s_nZeichen;
static int s_bUnterwegs, s_bLaeuft, s_nWer, s_bWLAN;		// s_nWer: Nummer der offenen Seite (Station oder Zugangspunkt)
static unsigned s_nStumm;				// so oft hintereinander kam keine Antwort

static void Naechster (void)
{
	if (s_bUnterwegs || !s_nBefehle) return;
	TBefehl &B = s_Reihe[s_nVorn];
	u8_ *p = Dazu (BEFEHLE, 12 + B.n);
	memset (p, 0, 12);
	p[0] = ArtBefehl | 1 << 4 | B.nWer << 5;
	p[1] = B.nNr;
	Setze2 (p + 2, 12 + B.n);
	Setze4 (p + 4, B.nZeichen = ++s_nZeichen);
	memcpy (p + 12, B.p, B.n);
	s_bUnterwegs = 1;
	s_nSeit = Ms ();
	Ab ();
}
static int Stelle (int nWer, int nNr, const void *p, unsigned n, TAntwort *pAntwort = 0, unsigned nFrist = 3000)
{
	if (pAntwort) pAntwort->nFertig = 0;
	u8_ *pKopie = s_nBefehle < PLAETZE && s_bLaeuft ? (u8_ *) lx_neu (n + 1) : 0;
	if (!pKopie) { if (pAntwort) pAntwort->nFertig = -1; return 0; }
	if (n) memcpy (pKopie, p, n);
	s_Reihe[(s_nVorn + s_nBefehle++) % PLAETZE] = {(u8_) nNr, (u8_) nWer, (u16_) n, 0, nFrist, pAntwort, pKopie};
	Naechster ();
	return 1;
}
static int s_bBlau, s_nAktKanal = -1;		// s_nAktKanal: ESP-NOW, siehe unten. -1 = aus, 0 = Kanal des WLANs
static unsigned s_nAbgelehnt;
static void Leeren (void)					// niemand soll auf einen Chip warten, der nicht mehr antwortet
{
	for (; s_nBefehle; s_nVorn = (s_nVorn + 1) % PLAETZE, s_nBefehle--)
	{
		lx_frei (s_Reihe[s_nVorn].p);
		if (TAntwort *A = s_Reihe[s_nVorn].pAntwort) A->nStatus = -99, A->n = 0, A->nFertig = -1;
	}
	s_bUnterwegs = 0;
}
static void Haengt (void)					// Wiederbeleben () startet ihn neu, wenn ihn das WLAN braucht
{
	if (!s_bLaeuft) return;
	Melde (LogSchlecht, "Der Funkchip antwortet nicht mehr");
	s_bLaeuft = s_bBlau = 0;
	Leeren ();
}
static void Fertig (int nFertig, const u8_ *p, unsigned n)	// der vorderste ist beantwortet
{
	TBefehl B = s_Reihe[s_nVorn];
	s_nVorn = (s_nVorn + 1) % PLAETZE, s_nBefehle--, s_bUnterwegs = 0;
	lx_frei (B.p);
	if (nFertig < 0)
	{
		Melde (LogSchlecht, "Befehl %u bleibt ohne Antwort", B.nNr);
		if (B.nNr != TX_MGMT) s_nStumm++;		// das zählt AktionTakt () selbst
	}
	else s_nStumm = 0;
	const int nStatus = nFertig > 0 ? (int8_t) p[8] : -99;
	if (nStatus && nFertig > 0 && (B.nNr < TX_MGMT || B.nNr > CANCEL_REMAIN || s_nAbgelehnt++ < 10)) Melde (LogSchlecht, "Befehl %u abgelehnt: %d", B.nNr, nStatus);
	if (TAntwort *A = B.pAntwort)
	{
		A->nStatus = nStatus;
		A->n = 0;
		if (nFertig > 0)
		{
			A->nKanal = p[0] >> 5;
			A->n = n - 12 < sizeof A->Daten ? n - 12 : sizeof A->Daten;
			memcpy (A->Daten, p + 12, A->n);
		}
		A->nFertig = nFertig;
	}
	if (s_nStumm >= 5) Haengt ();
	Naechster ();
}
static void Pumpe (void);
static int Frage (int nWer, int nNr, const void *p, unsigned n, TAntwort *pAntwort = 0, unsigned nFrist = 3000)	// wartet auf die Antwort
{
	static TAntwort s_Leer;
	static int s_bBesetzt;
	TAntwort *A = pAntwort;
	if (!A) { while (s_bBesetzt) Pause (2); s_bBesetzt = 1, A = &s_Leer; }
	Stelle (nWer, nNr, p, n, A, nFrist);
	while (!A->nFertig) { Pumpe (); if (!A->nFertig) Pause (1); }
	const int bGut = A->nFertig > 0 && !A->nStatus;
	if (!pAntwort) s_bBesetzt = 0;
	return bGut;
}

// ---------------------------------------------------------------- Einstellungen der Antenne: aus der Textdatei des Herstellers in die Form, die der Chip will
enum { TEIL1 = 328, TEIL2 = 1464, TEIL3 = 1500 };
static const struct { const char *pName; u16_ nOrt; u8_ nBreite, nMax; } kFeld[] =
{
	{"Major", 0, 2, 1}, {"Minor", 2, 2, 1}, {"Calib_Bypass", 4, 2, 1}, {"TxChain_Mask", 6, 1, 1}, {"RxChain_Mask", 7, 1, 1},
	{"DPD_LUT_idx", 8, 1, 8}, {"TPC_Goal_Chain0", 16, 2, 8}, {"TPC_Goal_Chain1", 32, 2, 8},
	{"2G_Channel_Chain0", 112, 1, 14}, {"2G_Channel_Chain1", 126, 1, 14}, {"5G_Channel_Chain0", 140, 1, 25}, {"5G_Channel_Chain1", 165, 1, 25},
	{"11b_Power", 192, 1, 4}, {"11ag_Power", 196, 1, 8}, {"11n_Power", 204, 1, 17}, {"11ac_Power", 221, 1, 20},
	{"Green_WIFI_offset", 244, 1, 1}, {"HT40_Power_offset", 245, 1, 1}, {"VHT40_Power_offset", 246, 1, 1}, {"VHT80_Power_offset", 247, 1, 1},
	{"SAR_Power_offset", 248, 1, 1}, {"Mean_Power_offset", 249, 1, 1}, {"TPC_mode", 250, 1, 1}, {"MAGIC_word", 251, 1, 1},
	{"reg_domain1", 252, 4, 1}, {"reg_domain2", 256, 4, 1}, {"BW20M", 260, 1, 39}, {"BW40M", 299, 1, 21}, {"BW80M", 320, 1, 6},
	{"DFS_switch", TEIL1 + 1248, 1, 1}, {"power_save_switch", TEIL1 + 1249, 1, 1}, {"ex-Fem_and_ex-LNA_param_setup", TEIL1 + 1250, 1, 1}, {"rssi_report_diff", TEIL1 + 1251, 1, 1},
	{"address", TEIL1 + 1252, 4, 16}, {"value", TEIL1 + 1316, 4, 16},
	{"bt_performance_cfg0", TEIL1 + 1380, 4, 1}, {"bt_performance_cfg1", TEIL1 + 1384, 4, 1}, {"wifi_performance_cfg0", TEIL1 + 1388, 4, 1}, {"wifi_performance_cfg2", TEIL1 + 1392, 4, 1},
	{"strategy_cfg0", TEIL1 + 1396, 4, 1}, {"strategy_cfg1", TEIL1 + 1400, 4, 1}, {"strategy_cfg2", TEIL1 + 1404, 4, 1}, {"compatibility_cfg0", TEIL1 + 1408, 4, 1}, {"compatibility_cfg1", TEIL1 + 1412, 4, 1},
	{"ant_cfg0", TEIL1 + 1416, 4, 1}, {"ant_cfg1", TEIL1 + 1420, 4, 1}, {"isolation_cfg0", TEIL1 + 1424, 4, 1}, {"isolation_cfg1", TEIL1 + 1428, 4, 1},
};
static const u8_ kKanal[39] = {1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 36, 40, 44, 48, 52, 56, 60, 64, 100, 104, 108, 112, 116, 120, 124, 128, 132, 136, 140, 144, 149, 153, 157, 161, 165};
static long Zahl (const char *&p)			// dezimal oder 0x, mit Vorzeichen
{
	long n = 0;
	int bMinus = 0;
	if (*p == '-') bMinus = 1, p++;
	if (*p == '0' && (p[1] | 32) == 'x')
	{
		for (p += 2;; p++)
		{
			const char c = *p | 32;
			if (*p >= '0' && *p <= '9') n = n * 16 + *p - '0'; else if (c >= 'a' && c <= 'f') n = n * 16 + c - 'a' + 10; else break;
		}
	}
	else while (*p >= '0' && *p <= '9') n = n * 10 + *p++ - '0';
	return bMinus ? -n : n;
}
unsigned uwe_einstellungen (const char *p, unsigned char *pZiel)	// Größe des dritten Teils
{
	unsigned nDritter = 0;
	memset (pZiel, 0, TEIL1 + TEIL2 + TEIL3);
	while (*p)
	{
		char Name[40];
		unsigned n = 0;
		while (*p && *p != '\n' && *p != '=' && *p != '#' && *p != '[') { if (*p > ' ' && n < sizeof Name - 1) Name[n++] = *p; p++; }
		Name[n] = 0;
		if (*p == '=')
		{
			p++;
			unsigned nOrt = 0, nBreite = 0, nMax = 0;
			if (!strcmp (Name, "rf_config")) nOrt = TEIL1 + TEIL2, nBreite = 1, nMax = TEIL3;
			else if (!strncmp (Name, "Chain", 5) && (Name[5] == '0' || Name[5] == '1') && Name[6] == '_')
			{
				const int k = Name[5] - '0', bLut = !strncmp (Name + 7, "LUT_", 4);
				const char *q = Name + (bLut ? 11 : 7);
				const long z = Zahl (q);
				if (bLut) { if (z < 8) nOrt = 48 + 32 * k + 4 * z, nBreite = 1, nMax = 4; }
				else for (unsigned i = 0; i < 39; i++) if (kKanal[i] == z) nOrt = TEIL1 + 624 * k + 16 * i, nBreite = 1, nMax = 16;
			}
			else for (const auto &F : kFeld) if (!strcmp (Name, F.pName)) nOrt = F.nOrt, nBreite = F.nBreite, nMax = F.nMax;
			for (unsigned i = 0; i < nMax; i++)
			{
				while (*p == ' ' || *p == '\t' || *p == ',') p++;
				if (*p != '-' && (*p < '0' || *p > '9')) break;
				const long w = Zahl (p);
				for (unsigned k = 0; k < nBreite; k++) pZiel[nOrt + i * nBreite + k] = w >> 8 * k;
				if (nOrt == TEIL1 + TEIL2) nDritter = i + 1;
			}
		}
		while (*p && *p != '\n') p++;
		if (*p) p++;
	}
	return nDritter;
}
static int Einstellungen (void)
{
	static char s_Text[16384];
	static u8_ s_Teile[TEIL1 + TEIL2 + TEIL3], s_Paket[TEIL3 + 6];
	const unsigned nText = Datei ("wifi_2355b001_1ant.ini", s_Text, 0, sizeof s_Text - 1);
	if (!nText) { Melde (LogSchlecht, "Es fehlt " ORT "wifi_2355b001_1ant.ini"); return 0; }
	s_Text[nText] = 0;
	const unsigned nDritter = uwe_einstellungen (s_Text, s_Teile);
	const unsigned nTeil[3] = {TEIL1, TEIL2, nDritter};
	const u8_ *p = s_Teile;
	for (int i = 0; i < 3; p += nTeil[i++])
	{
		if (!nTeil[i]) continue;
		memset (s_Paket, 0, 4), s_Paket[0] = i + 1;
		memcpy (s_Paket + 4, p, nTeil[i]);
		unsigned c = 0xFFFF;				// Prüfsumme CRC-16, gespiegelt
		for (unsigned k = 0; k < nTeil[i]; k++) { c ^= p[k]; for (int b = 0; b < 8; b++) c = c & 1 ? c >> 1 ^ 0xA001 : c >> 1; }
		Setze2 (s_Paket + 4 + nTeil[i], c);
		if (!Frage (0, DOWNLOAD_INI, s_Paket, nTeil[i] + 6)) return 0;
	}
	return 1;
}

// ---------------------------------------------------------------- WLANs in der Nähe
struct TNetz { u8_ BSSID[6], nKanal, nGruppe; int nStark; unsigned nSchutz; u8_ Schutz[64]; };	// Schutz: das Element RSN, wie der Router es sendet
enum { Offen, WPA2, NurWPA3, Alt, Firma };		// wie TArt in wlansuche.h
static const u8_ kRSN[3] = {0x00, 0x0F, 0xAC};
static int Art (const u8_ *p, unsigned n, int bSchutz, TNetz *N)
{
	int bWPA1 = 0;
	for (unsigned i = 0; i + 2 <= n && i + 2 + p[i + 1] <= n; i += 2 + p[i + 1])
	{
		const u8_ *d = p + i + 2;
		const unsigned l = p[i + 1];
		if (p[i] == 221 && l >= 4 && !memcmp (d, "\x00\x50\xF2\x01", 4)) bWPA1 = 1;
		if (p[i] == 3 && l == 1) N->nKanal = d[0];
		if (p[i] != 48 || l < 8 || N->nSchutz) continue;
		const unsigned nPaar = Zwei (d + 6);
		if (nPaar > 16 || 10 + 4 * nPaar > l) continue;
		const unsigned nArt = Zwei (d + 8 + 4 * nPaar);
		int bPSK = 0, bNeu = 0, bCCMP = 0;
		for (unsigned k = 0; k < nPaar; k++) if (d[11 + 4 * k] == 4) bCCMP = 1;
		for (unsigned k = 0; k < nArt && 14 + 4 * (nPaar + k) <= l; k++)
		{
			const u8_ *a = d + 10 + 4 * (nPaar + k);
			if (memcmp (a, kRSN, 3)) continue;
			if (a[3] == 2) bPSK = 1;
			if (a[3] == 6 || a[3] == 8 || a[3] == 18 || a[3] == 24) bNeu = 1;
		}
		N->nGruppe = d[5];
		if (l + 2 <= sizeof N->Schutz) memcpy (N->Schutz, p + i, N->nSchutz = l + 2);
		return bPSK ? bCCMP ? WPA2 : Alt : bNeu ? NurWPA3 : Firma;
	}
	return bWPA1 || bSchutz ? Alt : Offen;
}
static void (*s_pDazu) (const char *, unsigned, int, int, void *);
static void *s_pDazuFuer;
static int s_nSuche;					// 1 = läuft, 0 = fertig

static int Suche (const u8_ *pNamen, unsigned nNamen, TAntwort *A)	// Kanäle 1 bis 13
{
	u8_ b[12 + 4 * 33] = {0};
	Setze4 (b, 0x1FFF);
	Setze2 (b + 8, nNamen);
	if (nNamen) memcpy (b + 10, pNamen, nNamen);		// verborgene Netze antworten nur auf ihren Namen
	s_nSuche = 1;
	return Stelle (s_nWer, SCAN, b, 12 + nNamen, A, 9000);
}

// ---------------------------------------------------------------- Anmelden mit WPA2 (IEEE 802.11, 12.7.6): vier Briefe hin und her, dann stehen die Schlüssel
struct THeim { u8_ nName, Name[32]; int bOffen, bPMK; char Wort[65]; u8_ PMK[32]; };
static THeim s_Heim[4];
static unsigned s_nHeim, s_nZiel;			// s_nZiel: mit welchem davon gerade
static TNetz s_Fund;
static int s_bFund, s_nGescheitert;
enum TLage { Aus, Sucht, Tritt, Meldet, Drin, Wartet, Zugang };	// Zugang: Einrichtungs-WLAN
static TLage s_Lage;
static unsigned s_nLageSeit, s_nWarte;
static u8_ s_MAC[6], s_Zufall[32], s_Router[6], s_PTK[48], s_Zaehler[8], s_Gruppe[32], s_nGruppe;
static int s_bPTK, s_bZaehler, s_bEingesetzt, s_nStaerke;
static void Lage (TLage L) { s_Lage = L, s_nLageSeit = Ms (); }

static void Hmac (const void *pKey, unsigned nKey, const void *p, unsigned n, u8_ *pAus)
{
	br_hmac_key_context K;
	br_hmac_context C;
	br_hmac_key_init (&K, &br_sha1_vtable, pKey, nKey);
	br_hmac_init (&C, &K, 0), br_hmac_update (&C, p, n), br_hmac_out (&C, pAus);
}
void uwe_pmk (const char *pWort, const unsigned char *pName, unsigned nName, unsigned char *pAus)	// PBKDF2, 4096 Runden
{
	br_hmac_key_context K;
	br_hmac_context C;
	br_hmac_key_init (&K, &br_sha1_vtable, pWort, strlen (pWort));
	for (u8_ nTeil = 1; nTeil <= 2; nTeil++)
	{
		const u8_ z[4] = {0, 0, 0, nTeil};
		u8_ u[20], t[20];
		br_hmac_init (&C, &K, 0), br_hmac_update (&C, pName, nName), br_hmac_update (&C, z, 4), br_hmac_out (&C, u);
		memcpy (t, u, 20);
		for (int i = 1; i < 4096; i++)
		{
			br_hmac_init (&C, &K, 0), br_hmac_update (&C, u, 20), br_hmac_out (&C, u);
			for (int k = 0; k < 20; k++) t[k] ^= u[k];
		}
		memcpy (pAus + 20 * (nTeil - 1), t, nTeil == 1 ? 20 : 12);
	}
}
static void Schluessel (const u8_ *pPMK, const u8_ *pRouter, const u8_ *pANonce, u8_ *pPTK)
{
	u8_ b[100], h[20];
	memcpy (b, "Pairwise key expansion", 23);
	const int k = memcmp (pRouter, s_MAC, 6) < 0, m = memcmp (pANonce, s_Zufall, 32) < 0;
	memcpy (b + 23, k ? pRouter : s_MAC, 6), memcpy (b + 29, k ? s_MAC : pRouter, 6);
	memcpy (b + 35, m ? pANonce : s_Zufall, 32), memcpy (b + 67, m ? s_Zufall : pANonce, 32);
	for (u8_ i = 0; i < 3; i++) b[99] = i, Hmac (pPMK, 32, b, 100, h), memcpy (pPTK + 20 * i, h, i < 2 ? 20 : 8);
}
static int Auspacken (const u8_ *pKEK, const u8_ *p, unsigned n, u8_ *pAus)	// AES Key Wrap, RFC 3394. n mit den 8 Bytes Prüfwert
{
	if (n < 24 || n % 8) return 0;
	br_aes_ct_cbcdec_keys K;
	br_aes_ct_cbcdec_init (&K, pKEK, 16);
	const unsigned nTeile = n / 8 - 1;
	u8_ A[8];
	memcpy (A, p, 8), memcpy (pAus, p + 8, n - 8);
	for (int j = 5; j >= 0; j--) for (unsigned i = nTeile; i; i--)
	{
		u8_ b[16], iv[16] = {0};
		memcpy (b, A, 8), memcpy (b + 8, pAus + 8 * (i - 1), 8);
		const unsigned t = nTeile * j + i;
		b[7] ^= t, b[6] ^= t >> 8;
		br_aes_ct_cbcdec_run (&K, iv, b, 16);
		memcpy (A, b, 8), memcpy (pAus + 8 * (i - 1), b + 8, 8);
	}
	for (int i = 0; i < 8; i++) if (A[i] != 0xA6) return 0;
	return 1;
}

static struct { u8_ bDa, nWer, MAC[6], bBuendel, bGebuendelt, nPakete, nAbsagen; unsigned nGefragt; } s_Gegen[32];	// wen der Chip kennt. Die Nummer gehört in den Kopf jedes Pakets
static int Gegenueber (const u8_ *pMAC)
{
	if (s_Lage == Zugang && pMAC[0] & 1) return 4;
	for (int i = 6; i < 32; i++) if (s_Gegen[i].bDa && !memcmp (s_Gegen[i].MAC, pMAC, 6)) return i;
	if (s_Lage != Zugang) for (int i = 6; i < 32; i++) if (s_Gegen[i].bDa) return i;
	return -1;
}
static int Kopf (u8_ *d, int nArt, const u8_ *pPaket, unsigned n)	// 11 Bytes vor jedem Paket
{
	const int g = Gegenueber (pPaket);
	if (g < 0) return 0;
	memset (d, 0, 11);
	d[0] = nArt | s_nWer << 5;
	d[1] = 11;
	d[2] = ZweiB (pPaket + 12) == 0x0806 ? 4 : 0;		// ARP ohne Umwege
	Setze2 (d + 3, n);
	d[5] = g == 4 ? 1 : 0;
	d[6] = g;
	return 1;
}
static void Brief (unsigned nArt, unsigned nFassung, const u8_ *pDazu, unsigned nDazu)	// EAPOL-Key an den Router, unterschrieben
{
	u8_ b[16 + 14 + 99 + 64];
	u8_ *e = b + 16, *k = e + 14;
	const unsigned n = 99 + nDazu;
	memset (b, 0, sizeof b);
	memcpy (e, s_Router, 6), memcpy (e + 6, s_MAC, 6), e[12] = 0x88, e[13] = 0x8E;
	k[0] = nFassung, k[1] = 3, k[2] = (n - 4) >> 8, k[3] = n - 4;
	k[4] = 2, k[5] = nArt >> 8, k[6] = nArt;
	memcpy (k + 9, s_Zaehler, 8);
	if (nDazu) memcpy (k + 17, s_Zufall, 32), memcpy (k + 99, pDazu, nDazu);
	k[97] = nDazu >> 8, k[98] = nDazu;
	u8_ h[20];
	Hmac (s_PTK, 16, k, n, h);
	memcpy (k + 81, h, 16);
	memcpy (b, "01234", 5);
	if (!Kopf (b + 5, ArtBefehl, e, 14 + n)) { Melde (LogSchlecht, "Der Chip kennt den Router nicht"); return; }
	Stelle (s_nWer, TX_DATA, b, 16 + 14 + n);
}
static void NeueSchluessel (void);
static void Einsetzen (int bPaar, unsigned nNr, const u8_ *pKey, unsigned nKey, const u8_ *pFolge)
{
	u8_ b[1 + 26 + 32] = {0};
	b[0] = 3;
	b[1] = nNr, b[2] = bPaar;
	if (bPaar) memcpy (b + 3, s_Router, 6);
	if (pFolge) memcpy (b + 9, pFolge, 8);
	b[25] = nKey == 32 ? 3 : 4;				// TKIP oder CCMP
	b[26] = nKey;
	memcpy (b + 27, pKey, nKey);
	if (nKey == 32) memcpy (b + 27 + 16, pKey + 24, 8), memcpy (b + 27 + 24, pKey + 16, 8);
	Stelle (s_nWer, KEY, b, 27 + nKey);
	if (bPaar) NeueSchluessel ();
}
static void Eigenes (u8_ *p)				// Element RSN, 22 Bytes: das steht in der Anmeldung und noch einmal im zweiten Brief
{
	static const u8_ k[22] = {48, 20, 1, 0, 0x00, 0x0F, 0xAC, 4, 1, 0, 0x00, 0x0F, 0xAC, 4, 1, 0, 0x00, 0x0F, 0xAC, 2, 0, 0};
	memcpy (p, k, 22);
	p[7] = s_Fund.nGruppe;
}
static void Post (const u8_ *e, unsigned n)			// EAPOL vom Router
{
	const u8_ *k = e + 14;
	if (s_Lage != Tritt && s_Lage != Meldet && s_Lage != Drin) return;
	if (n < 14 + 99 || k[1] != 3 || k[4] != 2 || memcmp (e, s_MAC, 6)) return;
	const unsigned nArt = ZweiB (k + 5), nDazu = ZweiB (k + 97), nGanz = 4 + ZweiB (k + 2);
	if (nGanz > n - 14 || nGanz < 99 || 99 + nDazu > nGanz || !(nArt & 0x80)) return;
	if ((nArt & 7) != 2) { Melde (LogSchlecht, "Anmeldung nach Art %u kann TafflynOS nicht", nArt & 7); return; }
	const int bPaar = nArt >> 3 & 1;
	if (nArt & 0x100)					// unterschrieben: stimmt das?
	{
		u8_ b[600], h[20];
		if (!s_bPTK || nGanz > sizeof b || memcmp (e + 6, s_Router, 6)) return;
		if (s_bZaehler && memcmp (k + 9, s_Zaehler, 8) <= 0) return;		// schon gesehen
		memcpy (b, k, nGanz), memset (b + 81, 0, 16);
		Hmac (s_PTK, 16, b, nGanz, h);
		if (memcmp (h, k + 81, 16)) { Melde (LogSchlecht, "Falsche Unterschrift vom Router"); return; }
	}
	if (bPaar && !(nArt & 0x100))				// erster Brief
	{
		THeim &H = s_Heim[s_nZiel];
		if (H.bOffen || (s_bZaehler && memcmp (e + 6, s_Router, 6))) return;
		memcpy (s_Router, e + 6, 6), memcpy (s_Zaehler, k + 9, 8);
		if (!s_bPTK || s_bEingesetzt) lx_zufall (s_Zufall, 32);
		Schluessel (H.PMK, s_Router, k + 17, s_PTK);
		s_bPTK = 1, s_bZaehler = 0, s_bEingesetzt = 0;
		u8_ r[22];
		Eigenes (r);
		Brief (0x010A, k[0], r, 22);
		return;
	}
	if (!(nArt & 0x100) || !(nArt & 0x1000) || nDazu > 512) return;
	u8_ d[512];
	if (!Auspacken (s_PTK + 16, k + 99, nDazu, d)) { Melde (LogSchlecht, "Der Gruppenschluessel laesst sich nicht auspacken"); return; }
	const u8_ *pGruppe = 0;
	unsigned nGruppe = 0, nNr = 0;
	int bWieGefunden = !bPaar || !s_Fund.nSchutz;
	for (unsigned i = 0; i + 2 <= nDazu - 8 && i + 2 + d[i + 1] <= nDazu - 8 && !(d[i] == 0xDD && !d[i + 1]); i += 2 + d[i + 1])
	{
		if (d[i] == 48 && d[i + 1] + 2u == s_Fund.nSchutz && !memcmp (d + i, s_Fund.Schutz, s_Fund.nSchutz)) bWieGefunden = 1;
		if (d[i] == 0xDD && d[i + 1] >= 6 + 16 && !memcmp (d + i + 2, kRSN, 3) && d[i + 5] == 1) nNr = d[i + 6] & 3, pGruppe = d + i + 8, nGruppe = d[i + 1] - 6;
	}
	if (!bWieGefunden) { Melde (LogSchlecht, "Der Router nennt jetzt einen anderen Schutz als vorhin, Abbruch"); return; }
	memcpy (s_Zaehler, k + 9, 8), s_bZaehler = 1;
	Brief (bPaar ? 0x030A : 0x0302, k[0], 0, 0);		// vierter Brief, oder die Bestätigung eines neuen Gruppenschlüssels
	if (bPaar && !s_bEingesetzt) Einsetzen (1, 0, s_PTK + 32, 16, 0), s_bEingesetzt = 1, s_nGruppe = 0;
	if (pGruppe && (nGruppe == 16 || nGruppe == 32) && (s_nGruppe != nGruppe + nNr || memcmp (s_Gruppe, pGruppe, nGruppe)))	// nie zweimal derselbe
	{
		Einsetzen (0, nNr, pGruppe, nGruppe, k + 65);
		memcpy (s_Gruppe, pGruppe, nGruppe), s_nGruppe = nGruppe + nNr;
	}
	if (s_Lage != Drin)
	{
		static const u8_ kWach[2] = {4, 0};		// nicht schlafen, der Strom kommt aus der Steckdose
		Stelle (s_nWer, POWER_SAVE, kWach, 2);
		Lage (Drin), s_nGescheitert = 0;
		Melde (LogGut, "Im WLAN, Kanal %u, %d dBm", s_Fund.nKanal, s_nStaerke);
	}
}

static void Spaeter (unsigned ms) { Lage (Wartet), s_nWarte = ms; }
static void Beitreten (void)
{
	const THeim &H = s_Heim[s_nZiel];
	u8_ b[18 + 32 + 32] = {0};
	if (!H.bOffen)
	{
		u8_ r[3 + 22] = {3, 22, 0};			// so steht es in der Anmeldung beim Router
		Eigenes (r + 3);
		Stelle (s_nWer, SET_IE, r, sizeof r);
		b[0] = 2;					// WPA2 mit AES und Passwort
		b[12] = 0x80 | 4, b[13] = 0x80 | (s_Fund.nGruppe == 2 ? 3 : 4), b[14] = 0x80 | 2;
	}
	memcpy (b + 4, s_Fund.BSSID, 6);
	b[10] = s_Fund.nKanal;
	b[17] = H.nName;
	memcpy (b + 18 + 32, H.Name, H.nName);
	s_bPTK = s_bZaehler = s_bEingesetzt = 0, s_nGruppe = 0;
	memcpy (s_Router, s_Fund.BSSID, 6);
	Lage (Tritt);
	s_nStaerke = s_Fund.nStark;
	Stelle (s_nWer, CONNECT, b, sizeof b);
}
static void Uhrwerk (void)				// was nach einer Weile fällig ist
{
	const unsigned nHer = Ms () - s_nLageSeit;
	switch (s_Lage)
	{
	case Wartet:
		if (nHer < s_nWarte || s_nSuche) break;
		{
			u8_ b[4 * 33];
			unsigned n = 0;
			for (unsigned i = 0; i < s_nHeim; i++) b[n] = s_Heim[i].nName, memcpy (b + n + 1, s_Heim[i].Name, s_Heim[i].nName), n += 1 + s_Heim[i].nName;
			s_bFund = 0;
			Lage (Sucht);
			Suche (b, n, 0);
		}
		break;
	case Sucht:
		if (s_nSuche && nHer < 12000) break;
		s_nSuche = 0;
		if (s_bFund) Beitreten ();
		else { if (s_nGescheitert++ < 3) Melde (LogSchlecht, "Kein bekanntes WLAN gefunden"); Spaeter (2000); }
		break;
	case Tritt:
	case Meldet:
		if (nHer < 10000) break;
		Melde (LogSchlecht, s_Lage == Tritt ? "Der Router antwortet nicht" : s_bPTK ? "Die Anmeldung bleibt haengen. Stimmt das Passwort?" : "Der Router beginnt die Anmeldung nicht");
		{ static const u8_ k[2] = {3, 0}; Stelle (s_nWer, DISCONNECT, k, 2, 0, 5500); }
		Spaeter (3000);
		break;
	default:
		break;
	}
}

// ---------------------------------------------------------------- Pakete ins Netz. Der Chip sagt, wie viele er noch nimmt
enum { VORRAT = 64, GROESSE = 1536 };
static u8_ *s_pVorrat;
static TAntwort s_ABuendel;
static int s_nBuendel, s_bBuendelGilt;		// s_nBuendel: für wen gerade gefragt wird, 0 = niemand
static void Buendeln (void)			// Der Chip darf viele Pakete am Stück funken, wenn die Gegenseite zustimmt. Das fragt er erst auf Wunsch
{
	if (s_nBuendel)
	{
		if (!s_ABuendel.nFertig) return;
		auto &G = s_Gegen[s_nBuendel];
		if (s_bBuendelGilt)
		{
			G.bGebuendelt = s_ABuendel.nFertig > 0 && !s_ABuendel.nStatus && s_ABuendel.n && !s_ABuendel.Daten[0];
			if (!G.bGebuendelt) G.nAbsagen++;
		}
		s_nBuendel = 0;
	}
	for (int g = 6; g < 32; g++)
	{
		auto &G = s_Gegen[g];
		if (!G.bDa || !G.bBuendel || G.bGebuendelt || G.nPakete < 10 || G.nAbsagen >= 3 || (G.nGefragt && Ms () - G.nGefragt < 3000)) continue;
		u8_ b[12] = {(u8_) g};
		memcpy (b + 1, G.MAC, 6);
		b[7] = 1;
		Setze2 (b + 8, 1 << 1 | VORRAT << 6);	// sofort bestätigen, bis zu 64 Pakete
		G.nGefragt = Ms ();
		if (Stelle (G.nWer, BUENDELN, b, 12, &s_ABuendel)) s_nBuendel = g, s_bBuendelGilt = 1;
		return;
	}
}
static u16_ s_nLang[VORRAT];
static unsigned s_nErster, s_nVoll, s_nStau, s_Frei[4];
static int s_bZaehlt;				// 1 = der Chip teilt zu
static void Abschicken (void)
{
	while (s_nVoll)
	{
		unsigned nDrin = 0;
		while (s_nVoll && nDrin < 8 && s_nAus + 4 + 14 + GROESSE + 8 < 16384)
		{
			unsigned c = 0;
			if (s_bZaehlt) { while (c < 4 && !s_Frei[c]) c++; if (c == 4) break; }
			const u8_ *q = s_pVorrat + s_nErster * GROESSE;
			const unsigned n = s_nLang[s_nErster];
			u8_ d[11];
			s_nErster = (s_nErster + 1) % VORRAT, s_nVoll--;
			if (!Kopf (d, ArtDaten, q, n)) continue;	// Gegenüber ist weg
			if (d[6] < 32 && s_Gegen[d[6]].nPakete < 10) s_Gegen[d[6]].nPakete++;
			d[7] = c;
			if (s_bZaehlt) s_Frei[c]--;
			u8_ *p = Dazu (DATEN, 3 + 11 + n);
			memset (p, 0, 3), memcpy (p + 3, d, 11), memcpy (p + 14, q, n);
			nDrin++;
		}
		if (!nDrin) break;
		s_nStau = Ms ();
		Ab ();
	}
	if (s_nVoll && Ms () - s_nStau > 3000) { Melde (LogSchlecht, "Der Chip nimmt keine Pakete an, %u verworfen", s_nVoll); s_nVoll = 0, s_nStau = Ms (); }
}
static void Zuteilen (const u8_ *p)
{
	if (!(p[0] | p[1] | p[2] | p[3])) return;
	for (int i = 0; i < 4; i++) s_Frei[i] += p[i];
}
int uwe_senden (const void *p, unsigned n)
{
	if (!s_bLaeuft || n > GROESSE || n < 14 || (s_Lage != Drin && s_Lage != Zugang)) return 0;
	if (s_nVoll == VORRAT) { Pumpe (); if (s_nVoll == VORRAT) return 0; }
	if (!s_nVoll) s_nStau = Ms ();
	const unsigned i = (s_nErster + s_nVoll++) % VORRAT;
	memcpy (s_pVorrat + i * GROESSE, p, n), s_nLang[i] = n;
	Abschicken ();
	return 1;
}

// ---------------------------------------------------------------- Vom Chip
enum { LAGER = 320, FENSTER = 64, SITZUNGEN = 16, LUECKE = 100 };
static u8_ *s_pLager;				// LAGER Pakete, verkettet: freie, fertige und solche, die noch auf ein früheres warten
static u16_ s_nLagerLang[LAGER];
static signed char s_nLagerStark[LAGER];
static short s_nNach[LAGER], s_nFrei, s_nKopf, s_nEnde;
static unsigned s_nBereit;
// Gebündelte Pakete kommen durcheinander an, weil einzelne noch einmal gefunkt werden. Ordnen muss sie dieses Programm: je Gegenüber und
// Dringlichkeit eine Sitzung mit einem Fenster von höchstens 64 Nummern. Fehlt eine Nummer länger als LUECKE, geht es ohne sie weiter
struct TPlatz { u8_ bBelegt, bGanz, bGeheim; u16_ nFolge; short nErster, nLetzter; unsigned long long nPN; };
struct TSitzung { u8_ bDa, nWer, nTid, bNeu; u16_ nAn, nBreite; unsigned nDrin, nSeit, nAlt; unsigned long long nPN; TPlatz Platz[FENSTER]; };
static TSitzung s_Sitzung[SITZUNGEN];
static unsigned s_nVerspaetet, s_nDoppelt;	// fürs Protokoll

static void LagerLeer (void)
{
	for (int i = 0; i < LAGER; i++) s_nNach[i] = i + 1 < LAGER ? i + 1 : -1;
	s_nFrei = 0, s_nKopf = s_nEnde = -1, s_nBereit = 0;
	memset (s_Sitzung, 0, sizeof s_Sitzung);
}
static int Einlagern (const u8_ *p, unsigned n)	// -1 = voll
{
	const int i = s_nFrei;
	if (i < 0) return -1;
	s_nFrei = s_nNach[i], s_nNach[i] = -1;
	memcpy (s_pLager + i * GROESSE, p, n), s_nLagerLang[i] = n;
	return i;
}
static void Weg (int i) { while (i >= 0) { const int k = s_nNach[i]; s_nNach[i] = s_nFrei, s_nFrei = i, i = k; } }	// samt allen dahinter
static void Bereit (int i)
{
	for (; i >= 0; i = s_nNach[i])
	{
		if (s_nEnde < 0) s_nKopf = i; else s_nNach[s_nEnde] = i;
		s_nEnde = i, s_nBereit++;
	}
}
static void Raeume (TSitzung &S, TPlatz &P)		// in der richtigen Reihenfolge weiterreichen. Die Nummer der Verschlüsselung muss dabei steigen
{
	if (P.nErster >= 0)
	{
		if (P.bGeheim && P.nPN <= S.nPN && !S.bNeu) Weg (P.nErster), s_nDoppelt++;
		else
		{
			if (P.bGeheim) { if (P.nPN <= S.nPN) S.bNeu = 0; S.nPN = P.nPN; }
			Bereit (P.nErster);
		}
	}
	P.bBelegt = 0, S.nDrin--;
}
static void Weiter (TSitzung &S)
{
	for (TPlatz *P; (P = &S.Platz[S.nAn % FENSTER])->bBelegt && P->bGanz; S.nAn = (S.nAn + 1) & 4095) Raeume (S, *P);
}
static void Bis (TSitzung &S, unsigned nFolge)		// was davor fehlt, kommt nicht mehr
{
	for (unsigned n = (nFolge - S.nAn) & 4095, i = 0; i < n && i < FENSTER && S.nDrin; i++) if (TPlatz &P = S.Platz[(S.nAn + i) % FENSTER]; P.bBelegt) Raeume (S, P);
	S.nAn = nFolge & 4095;
}
static void Ordne (TSitzung &S, unsigned nFolge, int bGanz, int bGeheim, unsigned long long nPN, int i)	// i < 0: diese Nummer bringt nichts
{
	const unsigned nVorher = S.nAn, nDrin = S.nDrin;
	if (((nFolge - S.nAn) & 4095) >= 2048)
	{
		if (i < 0 || ++S.nAlt < 100) { Weg (i); return; }	// schon dagewesen
		Bis (S, S.nAn + FENSTER);				// so viele? Dann zählt die Gegenseite neu
		S.nAn = nFolge;
	}
	if (i >= 0) S.nAlt = 0;
	if (((nFolge - S.nAn) & 4095) >= S.nBreite) Bis (S, nFolge - S.nBreite + 1), Weiter (S);
	TPlatz &P = S.Platz[nFolge % FENSTER];
	if (!P.bBelegt) P = {1, (u8_) bGanz, (u8_) bGeheim, (u16_) nFolge, (short) i, (short) i, nPN}, S.nDrin++;
	else if (P.nFolge == nFolge && !P.bGanz && P.nPN == nPN)	// mehrere Pakete unter einer Nummer
	{
		P.bGanz = bGanz;
		if (i >= 0) { if (P.nErster < 0) P.nErster = i; else s_nNach[P.nLetzter] = i; P.nLetzter = i; }
	}
	else Weg (i);
	Weiter (S);
	if (!nDrin || S.nAn != nVorher) S.nSeit = Ms ();
}
static TSitzung *Sitzung (unsigned nWer, unsigned nTid)
{
	for (auto &S : s_Sitzung) if (S.bDa && S.nWer == nWer && S.nTid == nTid) return &S;
	return 0;
}
static void Beende (unsigned nWer, int nTid)		// nTid < 0: alle
{
	for (auto &S : s_Sitzung) if (S.bDa && S.nWer == nWer && (nTid < 0 || S.nTid == nTid)) Bis (S, S.nAn + FENSTER), S.bDa = 0;
}
static void NeueSchluessel (void) { for (auto &S : s_Sitzung) S.bNeu = 1; }	// ab jetzt zählt die Verschlüsselung wieder von vorn
static void Nachsehen (void)
{
	const unsigned t = Ms ();
	for (auto &S : s_Sitzung) if (S.bDa && S.nDrin && t - S.nSeit > LUECKE)
	{
		unsigned n = 0;
		while (!S.Platz[(S.nAn + n) % FENSTER].bBelegt) n++;
		Bis (S, S.nAn + n + 1), Weiter (S);
		S.nSeit = t, s_nVerspaetet++;
	}
}

// ---------------------------------------------------------------- Action-Rahmen (Verwaltungsrahmen nach 802.11): So sieht ESP-NOW für jeden anderen Funkchip aus.
// Hier gehen nur ganze Rahmen mit ihrem Kopf von 24 Bytes durch, den Inhalt macht der Teil darüber. Neben dem WLAN gilt immer dessen Kanal.
// Lehnt der Chip das Senden ab, leidet das WLAN nicht darunter: nach drei Befehlen ohne Antwort ist damit Schluss
static int s_nOffen;					// 1 Station, 2 Zugangspunkt
enum { AKTIONEN = 8, WARTENDE = 48 };
static struct TAktion { unsigned nNummer, nSeit; int bAlle, bAngenommen; TAntwort A; } s_Aktion[AKTIONEN];
static struct { unsigned nNummer; int bGut; } s_AktFertig[16];
static unsigned s_nAktNummer, s_nAktVorn, s_nAktVoll, s_nAktDa, s_nAktStumm, s_nAktBleibt;
static short s_nAktKopf = -1, s_nAktEnde = -1;
static int s_bAktGemeldet, s_nAktHoert, s_nOffenKanal;	// s_nAktHoert: auf welchem Kanal er ohne WLAN bleibt
static void AktionLeer (void)			// der Chip fängt von vorn an
{
	memset (s_Aktion, 0, sizeof s_Aktion);
	s_nAktVoll = s_nAktDa = s_nAktStumm = s_nAktHoert = 0, s_nAktKopf = s_nAktEnde = -1, s_bAktGemeldet = 0;
}
static int AktionKanal (void)
{
	if (s_nAktKanal < 0 || !s_bLaeuft) return 0;
	return s_Lage == Drin || s_Lage == Meldet ? s_Fund.nKanal : s_Lage == Zugang ? s_nOffenKanal : s_Lage == Aus ? s_nAktHoert : 0;
}
static void AktionFertig (TAktion &K, int bGut)
{
	if (s_nAktVoll == 16) s_nAktVorn = (s_nAktVorn + 1) % 16, s_nAktVoll--;
	s_AktFertig[(s_nAktVorn + s_nAktVoll++) % 16] = {K.nNummer, bGut};
	K.nNummer = 0;
}
static void AktionTakt (void)
{
	for (auto &K : s_Aktion)
	{
		if (!K.nNummer || !K.A.nFertig) continue;
		if (!K.bAngenommen)
		{
			K.bAngenommen = 1, K.nSeit = Ms ();
			if (K.A.nFertig > 0) s_nAktStumm = 0;
			else if (++s_nAktStumm == 3) Melde (LogSchlecht, "Der Chip antwortet nicht auf ESP-NOW, das Senden bleibt aus");
			if (K.A.nFertig < 0 || K.A.nStatus) AktionFertig (K, 0);
			else if (K.bAlle) AktionFertig (K, 1);	// Rundrufe bestätigt niemand
		}
		else if (Ms () - K.nSeit > 500) AktionFertig (K, 0);
	}
	if (s_nAktKanal < 0 || !s_nOffen) return;
	if (!s_bAktGemeldet)				// diese Rahmen will der Rechner sehen: Action und Action ohne Bestätigung
	{
		static const u8_ kMit[3] = {0xD0, 0, 1}, kOhne[3] = {0xE0, 0, 1};
		s_bAktGemeldet = 1;
		Stelle (s_nWer, REGISTER_FRAME, kMit, 3), Stelle (s_nWer, REGISTER_FRAME, kOhne, 3);
	}
	if (s_nAktKanal && s_Lage == Aus && !s_nSuche && (!s_nAktHoert || Ms () - s_nAktBleibt > 5500))	// ohne WLAN: immer wieder auf dem Kanal bleiben
	{
		u8_ b[14] = {(u8_) s_nAktKanal, 0};
		Setze4 (b + 2, 5000), Setze4 (b + 6, 1);
		s_nAktHoert = s_nAktKanal, s_nAktBleibt = Ms ();
		Stelle (s_nWer, REMAIN_CHAN, b, 14, 0, 1000);
	}
}
static void AktionRahmen (const u8_ *f, unsigned l, int nStark)
{
	if (s_nAktKanal < 0 || l < 28 || l > GROESSE || (f[0] != 0xD0 && f[0] != 0xE0) || f[24] != 127 || s_nAktDa >= WARTENDE) return;
	const int i = Einlagern (f, l);
	if (i < 0) return;
	static int s_bErster;
	if (!s_bErster) s_bErster = 1, Melde (LogGut, "Erstes ESP-NOW-Paket: %u Bytes von %02x:%02x, %s, %d dBm", l, f[14], f[15], f[4] & 1 ? "Rundruf" : "an uns", nStark);
	s_nLagerStark[i] = nStark;
	if (s_nAktEnde < 0) s_nAktKopf = i; else s_nNach[s_nAktEnde] = i;
	s_nAktEnde = i, s_nAktDa++;
}
static void Ereignis (const u8_ *p, unsigned n)
{
	const u8_ *d = p + 12;
	const unsigned nWer = p[0] >> 5;
	n -= 12;
	switch (p[1])
	{
	case 0x80:					// Beitritt
		if (n < 1 || s_Lage != Tritt) break;
		if (d[0] && d[0] != 2) { Melde (LogSchlecht, "Der Router lehnt ab: %u, %u", d[0], n > 2 ? d[2] : 0); s_nGescheitert++; Spaeter (3000); break; }
		if (n >= 9) memcpy (s_Router, d + 1, 6), s_Fund.nKanal = d[7], s_nStaerke = (int8_t) d[8];
		Lage (s_Heim[s_nZiel].bOffen ? Drin : Meldet);
		if (s_Lage == Drin) s_nGescheitert = 0, Melde (LogGut, "Im offenen WLAN, Kanal %u, %d dBm", s_Fund.nKanal, s_nStaerke);
		break;
	case 0x81:					// getrennt
		if (s_Lage != Tritt && s_Lage != Meldet && s_Lage != Drin) break;
		Melde (LogSchlecht, "WLAN getrennt, Grund %u (%u Luecken, %u doppelt)%s", n >= 2 ? Zwei (d) : 0, s_nVerspaetet, s_nDoppelt, s_Lage == Meldet && s_bPTK ? ". Stimmt das Passwort?" : "");
		Spaeter (s_Lage == Drin ? 200 : 3000);
		s_bPTK = 0, s_nVoll = 0;
		for (auto &S : s_Sitzung) if (S.bDa) Beende (S.nWer, -1);
		break;
	case 0x82:					// Suche fertig
		s_nSuche = 0;
		break;
	case 0x83:					// ein Router
		if (n >= 12 && d[0] == 1 && Zwei (d + 10) <= n - 12) { AktionRahmen (d + 12, Zwei (d + 10), (int8_t) d[2]); break; }
		if (n < 12 || d[0] != 4) break;
		{
			const unsigned l = Zwei (d + 10);
			const u8_ *f = d + 12, *q = f + 36;
			if (l < 36 || l > n - 12) break;
			TNetz N;
			memset (&N, 0, sizeof N);
			memcpy (N.BSSID, f + 16, 6);
			N.nKanal = d[1], N.nStark = (int8_t) d[2];
			const int A = Art (q, l - 36, f[34] & 0x10, &N);
			const u8_ *pName = 0;
			unsigned nName = 0;
			for (unsigned i = 0; i + 2 <= l - 36 && i + 2 + q[i + 1] <= l - 36; i += 2 + q[i + 1]) if (!q[i]) { pName = q + i + 2, nName = q[i + 1]; break; }
			if (!nName || nName > 32 || !pName[0]) break;
			if (s_pDazu) s_pDazu ((const char *) pName, nName, N.nStark, A, s_pDazuFuer);
			if (s_Lage != Sucht) break;
			for (unsigned i = 0; i < s_nHeim; i++)
			{
				const THeim &H = s_Heim[i];
				if (H.nName != nName || memcmp (H.Name, pName, nName)) continue;
				if (A != (H.bOffen ? Offen : WPA2)) { if (s_nGescheitert < 2) Melde (LogSchlecht, "Router gefunden, aber sein Schutz passt nicht (%d)", A); continue; }
				if (!s_bFund || N.nStark > s_Fund.nStark) s_bFund = 1, s_Fund = N, s_nZiel = i;
			}
		}
		break;
	case 0x84:					// ein Action-Rahmen ist hinaus
		if (n >= 9) for (auto &K : s_Aktion) if (K.nNummer && K.nNummer == Vier (d) && !K.bAlle) { K.A.nFertig = 1, AktionFertig (K, d[8] != 0); break; }
		break;
	case 0x85:					// die Zeit auf dem Kanal ist um
		if (s_nAktHoert) s_nAktBleibt = Ms () - 10000;
		break;
	case 0xFB:					// der Router hat den Kanal gewechselt
		if (n >= 2 && d[1] && s_Lage == Drin) s_Fund.nKanal = d[1];
		break;
	case 0xA0:
		if (n >= 7) Melde (LogGut, "Geraet ...%02x:%02x %s", d[5], d[6], d[0] ? "ist im Einrichtungs-WLAN" : "ist wieder weg");
		break;
	case 0xB3:
		if (n >= 4) { if (d[0] | d[1] | d[2] | d[3]) Zuteilen (d); else memset (s_Frei, 0, sizeof s_Frei); }
		break;
	case 0xF3:					// gebündelte Pakete
		if (n < 3 || d[2] >= 32) break;
		if (d[0] == 0 && s_Gegen[d[2]].bDa)	// die Gegenseite möchte bündeln
		{
			TSitzung *S = 0;
			Beende (d[2], d[1]);
			if (n >= 8 && d[1] < 8 && Zwei (d + 6) && Zwei (d + 6) <= FENSTER) for (auto &X : s_Sitzung) if (!X.bDa) { S = &X; break; }
			if (S) memset (S, 0, sizeof *S), S->bDa = 1, S->nWer = d[2], S->nTid = d[1], S->nAn = Zwei (d + 4) & 4095, S->nBreite = Zwei (d + 6);
			u8_ b[9] = {1, d[1]};
			memcpy (b + 2, s_Gegen[d[2]].MAC, 6);
			b[8] = S != 0;
			if (!Stelle (nWer, BA, b, 9) && S) S->bDa = 0;
		}
		if (d[0] == 2 || d[0] == 5) Beende (d[2], d[0] == 2 ? d[1] : -1);
		if (d[0] == 4 && n >= 6) if (TSitzung *S = Sitzung (d[2], d[1])) Ordne (*S, Zwei (d + 4) & 4095, 1, 0, 0, -1);	// diese Nummer hat der Chip selbst verbraucht
		if (d[0] == 6 && !d[1]) s_Gegen[d[2]].bGebuendelt = 0;	// unser Bündeln ist zu Ende, bei Bedarf fragen wir neu
		break;
	case 0xF5:
		if (n < 9 || d[2] >= 32) break;
		Beende (d[2], -1);
		if (s_nBuendel == d[2]) s_bBuendelGilt = 0;
		memset (&s_Gegen[d[2]], 0, sizeof s_Gegen[0]);
		s_Gegen[d[2]].bDa = d[1] != 0, s_Gegen[d[2]].nWer = d[0], s_Gegen[d[2]].bBuendel = n >= 10 && d[9];
		memcpy (s_Gegen[d[2]].MAC, d + 3, 6);
		break;
	case 0xF6:
		Haengt ();
		break;
	}
}
static void VomBlauen (const u8_ *p, unsigned n);
static void Paket (unsigned nKanal, const u8_ *p, unsigned n)
{
	if (nKanal == VON_BLAU) { VomBlauen (p, n); return; }
	if (nKanal == VON_BEFEHLE || nKanal == VON_DATEN)
	{
		const unsigned nArt = p[0] & 7;
		if (nArt == ArtEmpfang)
		{
			if (n < 28) return;
			Zuteilen (p + 24);
			const u32_ w = Vier (p);
			const unsigned nAb = w >> 8 & 255, l = w >> 16;
			if (l < 14 || l > 1600 || nAb + l > n) return;
			const u8_ *e = p + nAb;
			const unsigned nPlatz = Zwei (p + 10), nGeheim = p[23] & 15;
			const u32_ v = Vier (p + 12);
			TSitzung *S = v >> 13 & 1 && !(v >> 4 & 1) ? Sitzung (nPlatz >> 11, v >> 16 & 15) : 0;
			const int bPost = ZweiB (e + 12) == 0x888E;
			const int i = bPost || !memcmp (e + 6, s_MAC, 6) || (s_Lage != Drin && s_Lage != Zugang) || l > GROESSE ? -1 : Einlagern (e, l);
			if (S) Ordne (*S, v >> 20, nPlatz >> 5 & 1, nGeheim == 1 || nGeheim == 2, Vier (p + 16) | (unsigned long long) Zwei (p + 20) << 32, i);
			else Bereit (i);
			if (bPost) Post (e, l);
			return;
		}
		if (n < 12) return;
		const unsigned l = Zwei (p + 2);
		if (l < 12 || l > n) return;
		if (nArt == ArtEreignis) Ereignis (p, l);
		else if (nArt == ArtBefehl && s_bUnterwegs && s_Reihe[s_nVorn].nNr == p[1] && s_Reihe[s_nVorn].nZeichen == Vier (p + 4)) Fertig (1, p, l);
	}
}
static int s_bRest;				// der Chip hat noch mehr
static void Holen (void)
{
	s_bRest = 0;
	unsigned n = 2 * BLOCK;
	for (int nMal = 0; nMal < 32; nMal++)
	{
		if (!Schub (0, PAKET, 0, s_pEin, n))
		{
			static unsigned s_nFehler;
			Gestolpert ();
			if (s_nFehler++ < 20) Melde (LogSchlecht, "Holen von %u Bytes scheitert", n);
			return;
		}
		const unsigned nMehr = Vier (s_pEin + n - 4), nGueltig = Vier (s_pEin + n - 8);
		for (unsigned i = 0, nDrin = 0; nDrin < nGueltig && i + 4 <= n;)
		{
			const u32_ k = Vier (s_pEin + i);
			unsigned l = k >> 7 & 0xFFFF;
			if (k >> 23 & 1) break;
			nDrin += l;
			const unsigned nSumme = k >> 6 & 1 ? 2 : 0;	// Prüfsumme dahinter, gehört nicht zum Paket
			l += nSumme;
			if (l == nSumme || i + 4 + l > n) break;
			if (k >> 28 != 15) Paket (k >> 24 & 15, s_pEin + i + 4, l - nSumme);
			i += 4 + ((l + 3) & ~3u);
		}
		if (!nMehr) return;
		if (s_nBereit > LAGER / 2 && !s_bUnterwegs) { s_bRest = 1; return; }	// erst abholen lassen, der Chip hebt den Rest auf
		n = nMehr > PUFFER ? PUFFER : (nMehr + 8 * ((nMehr >> 10) + 1) + 64 + BLOCK - 1) / BLOCK * BLOCK;	// der Chip hängt Köpfe und Längen an
		if (n > PUFFER) n = PUFFER;
	}
}
static void Pumpe (void)
{
	static int s_bDrin;
	static unsigned s_nZuletzt;
	if (!s_bLaeuft || s_bDrin) return;
	s_bDrin = 1;
	for (int i = 0; i < 8; i++)
	{
		if (s_nBereit > LAGER / 2 && !s_bUnterwegs) break;
		const int bRuf = s_bRest || sd_meldung (1, 0) >> 16 & 1;
		const unsigned t = Ms ();
		if (!bRuf && t - s_nZuletzt < (s_bUnterwegs ? 100u : 1000u)) break;	// ab und zu auch ungerufen nachsehen
		s_nZuletzt = t;
		if (bRuf) sd_meldung (1, 1u << 16);
		const int k = Reg (0, 5, -1);
		if (!bRuf && (k < 0 || !(k & 2))) break;
		Holen ();
	}
	if (s_bUnterwegs && Ms () - s_nSeit > s_Reihe[s_nVorn].nFrist) Fertig (-1, 0, 0);
	Uhrwerk ();
	Nachsehen ();
	AktionTakt ();
	Abschicken ();
	if (s_Lage == Drin || s_Lage == Zugang) Buendeln ();
	s_bDrin = 0;
}
static void Wiederbeleben (void);
int uwe_lesen (void *p, unsigned n)
{
	if (s_bWLAN && !s_bLaeuft) Wiederbeleben ();
	Pumpe ();
	if (s_nKopf < 0) return 0;
	const int i = s_nKopf;
	const unsigned l = s_nLagerLang[i];
	if ((s_nKopf = s_nNach[i]) < 0) s_nEnde = -1;
	s_nNach[i] = -1, s_nBereit--;
	if (l <= n) memcpy (p, s_pLager + i * GROESSE, l);
	Weg (i);
	return l <= n ? l : 0;
}
int uwe_verbunden (void) { return s_bLaeuft && (s_Lage == Drin || s_Lage == Zugang); }

// ---------------------------------------------------------------- Bluetooth: ein Strom von HCI-Paketen (H4) über dieselbe Leitung. Vor dem ersten
// will der Chip seine Einstellungen haben, auch die aus Textdateien des Herstellers. Darüber liegt module/bluetooth.cpp
static int s_bBlauBereit;			// s_bBlauBereit: hat die Einstellungen, gilt bis der Strom weg ist
static u8_ s_Blau[8192];				// Zweierpotenz
static unsigned s_nBlauHin, s_nBlauAb;
static void VomBlauen (const u8_ *p, unsigned n)
{
	if (!s_bBlau || n > sizeof s_Blau - (s_nBlauHin - s_nBlauAb)) return;	// halbe Pakete nützen niemandem
	while (n--) s_Blau[s_nBlauHin++ % sizeof s_Blau] = *p++;
}
int uwe_blau_senden (const void *p, unsigned n)		// genau ein Paket
{
	if (!s_bBlau || !s_bLaeuft || !n || n > 1100) return 0;
	const unsigned m = (n & ~3u) + 4;			// der Chip will immer ein bis vier Nullen dahinter
	u8_ *z = Dazu (BLAU, m);
	memset (z + m - 4, 0, 4), memcpy (z, p, n);
	return Ab ();
}
unsigned uwe_blau_lesen (void *p, unsigned nMax)
{
	Pumpe ();
	unsigned n = 0;
	while (n < nMax && s_nBlauAb != s_nBlauHin) ((u8_ *) p)[n++] = s_Blau[s_nBlauAb++ % sizeof s_Blau];
	return n;
}
static int BlauBefehl (unsigned nBefehl, const u8_ *p, unsigned n, unsigned nFrist)
{
	u8_ b[4 + 255] = {1, (u8_) nBefehl, (u8_) (nBefehl >> 8), (u8_) n};
	if (n) memcpy (b + 4, p, n);
	s_nBlauAb = s_nBlauHin;
	if (!uwe_blau_senden (b, 4 + n)) return 0;
	unsigned k = 0;
	for (const unsigned ab = Ms (); Ms () - ab < nFrist; Pause (1))
		while (uwe_blau_lesen (b + k, 1))
		{
			if (!k && b[0] != 4) continue;
			if (++k < 3 || k < 3u + b[2]) continue;
			k = 0;
			if (b[1] == 0x0E && b[2] >= 4 && Zwei (b + 4) == nBefehl) return !b[6];
			if (b[1] == 0x0F && b[2] >= 4 && Zwei (b + 5) == nBefehl) return !b[3];
		}
	return 0;
}
struct TWert { const char *pName; u8_ nBreite, nZahl; };
static const TWert kGrund[] =				// 160 Bytes, dahinter 16 leere
{
	{"device_class", 4, 1}, {"feature_set", 1, 16}, {"device_addr", 1, 6}, {"comp_id", 2, 1}, {"g_sys_uart0_communication_supported", 1, 1}, {"cp2_log_mode", 1, 1}, {"LogLevel", 1, 1},
	{"g_central_or_perpheral", 1, 1}, {"Log_BitMask", 2, 1}, {"super_ssp_enable", 1, 1}, {"common_rfu_b3", 1, 1}, {"common_rfu_w", 4, 2}, {"le_rfu_w", 4, 2}, {"lmp_rfu_w", 4, 2}, {"lc_rfu_w", 4, 2},
	{"g_wbs_nv_117", 2, 1}, {"g_wbs_nv_118", 2, 1}, {"g_nbv_nv_117", 2, 1}, {"g_nbv_nv_118", 2, 1}, {"g_sys_sco_transmit_mode", 1, 1}, {"audio_rfu_b1", 1, 1}, {"audio_rfu_b2", 1, 1}, {"audio_rfu_b3", 1, 1}, {"audio_rfu_w", 4, 2},
	{"g_sys_sleep_in_standby_supported", 1, 1}, {"g_sys_sleep_master_supported", 1, 1}, {"g_sys_sleep_slave_supported", 1, 1}, {"power_rfu_b1", 1, 1}, {"power_rfu_w", 4, 2},
	{"win_ext", 4, 1}, {"edr_tx_edr_delay", 1, 1}, {"edr_rx_edr_delay", 1, 1}, {"tx_delay", 1, 1}, {"rx_delay", 1, 1}, {"bb_rfu_w", 4, 2},
	{"agc_mode", 1, 1}, {"diff_or_eq", 1, 1}, {"ramp_mode", 1, 1}, {"modem_rfu_b1", 1, 1}, {"modem_rfu_w", 4, 2}, {"BQB_BitMask_1", 4, 1}, {"BQB_BitMask_2", 4, 1}, {"bt_coex_threshold", 2, 8}, {"other_rfu_w", 4, 2}, {0, 0, 0},
};
static const TWert kFunk[] =				// 252 Bytes
{
	{"g_GainValue_A", 2, 6}, {"g_ClassicPowerValue_A", 2, 10}, {"g_LEPowerValue_A", 2, 16}, {"g_BRChannelpwrvalue_A", 2, 8}, {"g_EDRChannelpwrvalue_A", 2, 8}, {"g_LEChannelpwrvalue_A", 2, 8},
	{"g_GainValue_B", 2, 6}, {"g_ClassicPowerValue_B", 2, 10}, {"g_LEPowerValue_B", 2, 16}, {"g_BRChannelpwrvalue_B", 2, 8}, {"g_EDRChannelpwrvalue_B", 2, 8}, {"g_LEChannelpwrvalue_B", 2, 8},
	{"LE_fix_powerword", 2, 1}, {"Classic_pc_by_channel", 1, 1}, {"LE_pc_by_channel", 1, 1}, {"RF_switch_mode", 1, 1}, {"Data_Capture_Mode", 1, 1}, {"Analog_IQ_Debug_Mode", 1, 1}, {"RF_common_rfu_b3", 1, 1}, {"RF_common_rfu_w", 4, 5}, {0, 0, 0},
};
static const char *Finde (const char *p, const char *pName)	// das erste Zeichen hinter dem Gleichheitszeichen
{
	const unsigned l = strlen (pName);
	while (*p)
	{
		while (*p == ' ' || *p == '\t') p++;
		if (!strncmp (p, pName, l))
		{
			const char *q = p + l;
			while (*q == ' ' || *q == '\t') q++;
			if (*q == '=') return q + 1;
		}
		while (*p && *p != '\n') p++;
		if (*p) p++;
	}
	return 0;
}
static unsigned Werte (const char *pDatei, const TWert *W, u8_ *pZiel)	// Bytes, 0 = unvollständig
{
	static char s_Text[8192];
	const unsigned nText = Datei (pDatei, s_Text, 0, sizeof s_Text - 1);
	u8_ *z = pZiel;
	s_Text[nText] = 0;
	if (!nText) { Melde (LogSchlecht, "Es fehlt " ORT "%s", pDatei); return 0; }
	for (; W->pName; W++)
	{
		const char *p = Finde (s_Text, W->pName);
		for (unsigned i = 0; i < W->nZahl; i++)
		{
			while (p && (*p == ' ' || *p == '\t' || *p == ',')) p++;
			if (!p || *p < '0' || *p > '9') { Melde (LogSchlecht, "%s: %s stimmt nicht", pDatei, W->pName); return 0; }
			const unsigned long w = Zahl (p);
			for (unsigned k = 0; k < W->nBreite; k++) *z++ = w >> 8 * k;
		}
	}
	return z - pZiel;
}
static int Chip (const unsigned char *pMAC);
static void Schluss (void);
int uwe_blau (int bAn, const unsigned char *pMAC)
{
	if (!bAn)
	{
		if (s_bBlau && s_bLaeuft && !BlauBefehl (0x0C03, 0, 0, 500)) s_bBlauBereit = 0;	// sonst suchte er weiter
		s_bBlau = 0;
		if (s_bLaeuft && !s_bWLAN && s_nAktKanal < 0) Schluss ();		// am Netzwerkkabel braucht ihn sonst keiner
		return 1;
	}
	u8_ b[252];
	if (!s_bLaeuft && !Datei ("wcnmodem.bin", b, 0, 4)) return 0;	// holt aktualisieren.cpp noch, dann gleich noch einmal
	if (!Chip (pMAC)) return 0;
	s_bBlau = 1;
	if (s_bBlauBereit) return 1;
	static const u8_ kAn[3] = {0, 0, 1};
	int bGut = 0;
	memset (b, 0, sizeof b);
	if (Werte ("bt_configure_pskey.ini", kGrund, b) == 160)
	{
		for (int i = 0; i < 6; i++) b[20 + i] = pMAC[5 - i];
		b[25] = 0x0A;				// eigene Adresse, nicht die vom WLAN und nicht die überall gleiche aus der Datei
		bGut = BlauBefehl (0xFCA0, b, 176, 3000) && Werte ("bt_configure_rf.ini", kFunk, b) == 252 && BlauBefehl (0xFCA2, b, 252, 3000) && BlauBefehl (0xFCA1, kAn, 3, 3000);
	}
	if (!bGut)
	{
		Melde (LogSchlecht, "Bluetooth startet nicht");
		s_bBlau = 0;
		if (!s_bWLAN && s_nAktKanal < 0) Schluss ();
		return 0;
	}
	Melde (LogGut, "Bluetooth laeuft");
	return s_bBlauBereit = 1;
}

// ---------------------------------------------------------------- Anfang
static void Schluss (void)
{
	s_bLaeuft = s_bWLAN = 0;
	Leeren ();
	h3_funk (0), sd_wecker (1, 0);
	Strom (0);
}
static int Beginne (const unsigned char *pMAC)
{
	memcpy (s_MAC, pMAC, 6);
	if (!s_pEin) s_pEin = (u8_ *) lx_neu (PUFFER), s_pAus = (u8_ *) lx_neu (PUFFER), s_pVorrat = (u8_ *) lx_neu (VORRAT * GROESSE), s_pLager = (u8_ *) lx_neu (LAGER * GROESSE);
	if (!s_pEin || !s_pAus || !s_pVorrat || !s_pLager) return 0;
	int bDa = 0;
	do
	{
		Strom (1);
		bDa = Karte () && Laden () && Reg (0, 4, 3) >= 0;
		if (bDa || !s_bSchnell) break;
		Melde (LogSchlecht, "Mit 50 MHz geht es nicht, noch einmal mit 25");
		s_bLangsam = 1, s_bSchnell = 0;
	}
	while (1);
	if (!bDa) { Melde (LogSchlecht, "Der Funkchip bleibt aus"); Strom (0); return 0; }
	Leeren ();
	s_bLaeuft = 1, s_nStumm = 0;
	s_nWer = s_nOffen = s_nSuche = 0, s_nVoll = s_nBuendel = s_bRest = 0, LagerLeer (), AktionLeer (), Lage (Aus);
	sd_wecker (1, 1);
	static TAntwort s_A;
	u8_ v[260] = {1};
	for (int i = 0; i < 256; i++) if (i <= 41 || (i >= 56 && i <= 78) || i >= 0x80) v[4 + i] = 1;	// so gut kennt dieser Treiber die Befehle
	static const u8_ kKopf[6] = {1, 1, 0, 1, 0, 0};		// vor jedem Paket kommen drei leere Bytes
	if (!Frage (0, SYNC_VERSION, v, sizeof v) || !Einstellungen () || !Frage (0, GET_INFO, kKopf, 6, &s_A) || s_A.n < 16)
	{
		Melde (LogSchlecht, "Die Firmware nimmt keine Befehle an");
		Schluss ();
		return 0;
	}
	s_bZaehlt = s_A.n > 82 ? s_A.Daten[82] == 0 : 1;
	Melde (LogGut, "Firmware %x, Chip %x.%x", (unsigned) Vier (s_A.Daten + 8), (unsigned) Vier (s_A.Daten), (unsigned) Vier (s_A.Daten + 4));
	return 1;
}
static int Chip (const unsigned char *pMAC)		// WLAN und Bluetooth teilen ihn sich, der Erste schaltet ihn ein
{
	static int s_bDabei;
	while (s_bDabei) Pause (10);
	if (s_bLaeuft) return 1;
	s_bDabei = 1;
	s_bBlauBereit = 0;
	const int bGut = Beginne (pMAC);
	s_bDabei = 0;
	return bGut;
}
int uwe_beginne (const unsigned char *pMAC)
{
	static int s_bVersucht;
	if (s_bWLAN || s_bVersucht) return s_bWLAN && s_bLaeuft;
	s_bVersucht = 1;
	return s_bWLAN = Chip (pMAC);
}
static int Oeffne (int nArt)
{
	if (s_nOffen == nArt) return 1;
	const u8_ kAlt[1] = {(u8_) s_nOffen};
	if (s_nOffen) Frage (s_nWer, CLOSE, kAlt, 1);
	s_nOffen = 0, Lage (Aus);
	s_bAktGemeldet = s_nAktHoert = 0;
	memset (s_Gegen, 0, sizeof s_Gegen);
	s_bBuendelGilt = 0;
	for (auto &S : s_Sitzung) if (S.bDa) Beende (S.nWer, -1);
	static TAntwort s_A;
	u8_ b[8] = {(u8_) nArt, 0};
	memcpy (b + 2, s_MAC, 6);
	if (!Frage (0, OPEN, b, 8, &s_A)) return 0;
	s_nWer = s_A.nKanal, s_nOffen = nArt;
	h3_funk (1);
	return 1;
}
static char s_Land[3], s_Offen[33];			// damit lief das WLAN, für einen neuen Anlauf
extern "C" {
int lx_wlan_start (const char *pLand)
{
	if (pLand != s_Land) strncpy (s_Land, pLand, 2);
	u8_ b[8 + 32] = {0};
	const int bUSA = !strncmp (pLand, "US", 2) || !strncmp (pLand, "CA", 2);
	Setze4 (b, 1);						// eine Regel: nur 2,4 GHz
	memcpy (b + 4, pLand, 2);
	Setze4 (b + 8, 2400000), Setze4 (b + 12, bUSA ? 2473000 : 2483500), Setze4 (b + 16, 40000);
	Setze4 (b + 24, 2000);					// 20 dBm
	return s_bLaeuft && Frage (0, SET_REGDOM, b, sizeof b) && Oeffne (1);
}
void lx_wlan_suchen (void (*dazu) (const char *, unsigned, int, int, void *), void *p, void (*pause) (unsigned))
{
	if (!s_bLaeuft || !Oeffne (1)) return;
	s_pDazu = dazu, s_pDazuFuer = p;
	for (int nMal = 0; nMal < 2; nMal++)
	{
		const unsigned ab = Ms ();
		if (!Suche (0, 0, 0)) break;
		while (s_nSuche && Ms () - ab < 9000) pause (20), Pumpe ();
		if (s_nSuche) Melde (LogSchlecht, "Die Suche wird nicht fertig");
		s_nSuche = 0;
	}
	s_pDazu = 0;
}
static int Hex (char c) { return c >= '0' && c <= '9' ? c - '0' : (c | 32) >= 'a' && (c | 32) <= 'f' ? (c | 32) - 'a' + 10 : -1; }
static int VonHex (const char *p, u8_ *pZiel, unsigned nMax)
{
	unsigned n = 0;
	while (n < nMax && Hex (p[0]) >= 0 && Hex (p[1]) >= 0) pZiel[n++] = Hex (p[0]) << 4 | Hex (p[1]), p += 2;
	return Hex (*p) < 0 ? n : 0;
}
int lx_wlan_heim (const char *t)
{
	s_nHeim = 0, s_Offen[0] = 0;
	THeim *H = 0;
	while (*t)					// Zeilen wie bei wpa_supplicant
	{
		while (*t == ' ' || *t == '\t') t++;
		const char *e = t;
		while (*e && *e != '\n') e++;
		while (e > t && (e[-1] == '\r' || e[-1] == ' ' || e[-1] == '\t')) e--;
		if (!strncmp (t, "network=", 8)) { H = s_nHeim < 4 ? &s_Heim[s_nHeim] : 0; if (H) memset (H, 0, sizeof *H); }
		else if (*t == '}') { if (H && H->nName && (H->bOffen || H->bPMK || H->Wort[0])) s_nHeim++; H = 0; }
		else if (H && !strncmp (t, "ssid=", 5))
		{
			t += 5;
			if (*t == '"' && e - t >= 2 && e[-1] == '"' && e - t - 2 <= 32) H->nName = e - t - 2, memcpy (H->Name, t + 1, H->nName);
			else H->nName = VonHex (t, H->Name, 32);
		}
		else if (H && !strncmp (t, "psk=", 4))
		{
			t += 4;
			if (*t == '"' && e - t >= 10 && e[-1] == '"' && e - t - 2 <= 63) memcpy (H->Wort, t + 1, e - t - 2), H->Wort[e - t - 2] = 0;
			else H->bPMK = VonHex (t, H->PMK, 32) == 32;
		}
		else if (H && !strncmp (t, "key_mgmt=NONE", 13)) H->bOffen = 1;
		while (*t && *t != '\n') t++;
		if (*t) t++;
	}
	if (!s_nHeim) { Melde (LogSchlecht, "In wlan.conf steht kein vollstaendiges WLAN"); return 0; }
	for (unsigned i = 0; i < s_nHeim; i++)
	{
		THeim &N = s_Heim[i];
		if (!N.bOffen && !N.bPMK) uwe_pmk (N.Wort, N.Name, N.nName, N.PMK), N.bPMK = 1;
		memset (N.Wort, 0, sizeof N.Wort);
	}
	if (!Oeffne (1)) return 0;
	s_nGescheitert = 0;
	Spaeter (0);
	return 1;
}
int lx_wlan_offen (const char *pName, int nKanal)		// Einrichtungs-WLAN: so meldet es sich zehnmal in der Sekunde
{
	const unsigned nName = strlen (pName);
	if (!s_bLaeuft || nName > 32 || !Oeffne (2)) return 0;
	if (pName != s_Offen) strcpy (s_Offen, pName);
	s_nOffenKanal = nKanal;
	u8_ b[2 + 160] = {0};
	u8_ *p = b + 2;
	p[0] = 0x80;
	memset (p + 4, 0xFF, 6), memcpy (p + 10, s_MAC, 6), memcpy (p + 16, s_MAC, 6);
	p[32] = 100, p[34] = 0x01, p[35] = 0x04;		// 100 Takte, offenes Netz, kurze Schlitze
	p += 36;
	*p++ = 0, *p++ = nName + 1, memcpy (p, pName, nName), p += nName, *p++ = 0;	// das Byte danach: nicht verborgen
	static const u8_ kTempo[] = {1, 8, 0x82, 0x84, 0x8B, 0x96, 12, 18, 24, 36}, kRest[] = {42, 1, 0, 50, 4, 48, 72, 96, 108};
	memcpy (p, kTempo, sizeof kTempo), p += sizeof kTempo;
	*p++ = 3, *p++ = 1, *p++ = nKanal;
	memcpy (p, kRest, sizeof kRest), p += sizeof kRest;
	Setze2 (b, p - b - 2);
	if (!Frage (s_nWer, START_AP, b, p - b)) return 0;
	Lage (Zugang);
	Melde (LogGut, "WLAN %s ist offen, Kanal %d", pName, nKanal);
	return 1;
}
int lx_wlan_verbunden (void) { Pumpe (); return s_bLaeuft && s_Lage == Drin; }
int lx_wlan_empfang (void)
{
	static TAntwort s_A;
	static int s_bGefragt;
	if (!s_bLaeuft || s_Lage != Drin) return 0;
	if (s_bGefragt && s_A.nFertig)
	{
		s_bGefragt = 0;
		if (s_A.nFertig > 0 && !s_A.nStatus && s_A.n >= 6 && s_A.Daten[5]) s_nStaerke = (int8_t) s_A.Daten[5];
	}
	if (!s_bGefragt) s_bGefragt = 1, Stelle (s_nWer, GET_STATION, 0, 0, &s_A);	// die Antwort gilt beim nächsten Mal
	return s_nStaerke;
}
}
// Der Chip hing: Strom weg, von vorn, und wieder dahin, wo das WLAN war. Läuft in der Aufgabe des Netzes, die sonst nur auf Pakete wartet
static void Wiederbeleben (void)
{
	static int s_bDabei;
	static unsigned s_nVersuche, s_nZuletzt;
	const unsigned t = Ms ();
	if (s_nVersuche && t - s_nZuletzt > 600000) s_nVersuche = 0;
	if (s_bDabei || !s_Land[0] || (s_nVersuche && t - s_nZuletzt < (s_nVersuche < 5 ? 5000u << s_nVersuche : 160000u))) return;
	const int bWLAN = s_bWLAN;
	s_bDabei = 1, s_nVersuche++, s_nZuletzt = t;
	u8_ MAC[6];
	memcpy (MAC, s_MAC, 6);
	Melde (LogGut, "Starte den Funkchip neu, Versuch %u", s_nVersuche);
	h3_funk (0), sd_wecker (1, 0);
	if (Chip (MAC) && lx_wlan_start (s_Land))
	{
		if (s_Offen[0]) lx_wlan_offen (s_Offen, s_nOffenKanal);
		else if (s_nHeim) s_nGescheitert = 0, Spaeter (0);
	}
	s_bWLAN = bWLAN;				// auch wenn es nicht ging: später noch einmal
	s_nZuletzt = Ms ();
	s_bDabei = 0;
}
void uwe_router (unsigned char *pMAC) { memcpy (pMAC, s_Router, 6); }
int uwe_gast (const char *pName, void (*pause) (unsigned))	// in ein offenes WLAN
{
	char t[80] = "network={\nkey_mgmt=NONE\nssid=";
	unsigned n = strlen (t);
	if (strlen (pName) > 20) return 0;
	for (; *pName; pName++) t[n++] = "0123456789abcdef"[(u8_) *pName >> 4], t[n++] = "0123456789abcdef"[*pName & 15];
	strcpy (t + n, "\n}\n");
	if (!lx_wlan_heim (t)) return 0;
	for (int i = 0; i < 150 && !lx_wlan_verbunden (); i++) pause (100);
	return lx_wlan_verbunden ();
}
void uwe_adresse (unsigned char *pMAC) { memcpy (pMAC, s_MAC, 6); }
int uwe_aktion (int nKanal, const unsigned char *pMAC)
{
	if (nKanal < 0)
	{
		const int bWar = s_nAktKanal >= 0;
		s_nAktKanal = -1;
		for (; s_nAktKopf >= 0; s_nAktDa--) { const int i = s_nAktKopf; s_nAktKopf = s_nNach[i], s_nNach[i] = -1, Weg (i); }
		s_nAktEnde = -1;
		if (bWar && s_bLaeuft && !s_bWLAN && !s_bBlau) Schluss ();
		return 1;
	}
	u8_ b[4];
	if (nKanal > 13 || (!s_bLaeuft && !Datei ("wcnmodem.bin", b, 0, 4))) return 0;
	if (!Chip (pMAC)) return 0;
	if (nKanal != s_nAktKanal) s_nAktHoert = 0;
	s_nAktKanal = nKanal, s_nAktStumm = 0;
	if (!s_bWLAN && !s_nOffen && !lx_wlan_start ("DE")) { uwe_aktion (-1, 0); return 0; }	// am Netzwerkkabel
	return 1;
}
int uwe_aktion_kanal (void) { return AktionKanal (); }
unsigned uwe_aktion_senden (const void *p, unsigned n)
{
	const u8_ *f = (const u8_ *) p;
	const int k = AktionKanal ();
	if (!k || s_nAktStumm >= 3 || n < 28 || n > 1500) return 0;
	TAktion *K = 0;
	for (auto &X : s_Aktion) if (!X.nNummer) { K = &X; break; }
	u8_ *b = K ? (u8_ *) lx_neu (16 + n) : 0;
	if (!b) return 0;
	memset (b, 0, 16);
	if (!++s_nAktNummer) s_nAktNummer = 1;
	K->bAlle = f[4] & 1, K->bAngenommen = 0;
	b[0] = k, b[1] = K->bAlle;
	Setze4 (b + 6, s_nAktNummer), Setze2 (b + 14, n);
	memcpy (b + 16, f, n), memcpy (b + 16 + 10, s_MAC, 6);	// Absender sind immer wir
	const unsigned nNummer = Stelle (s_nWer, TX_MGMT, b, 16 + n, &K->A, 1000) ? s_nAktNummer : 0;
	lx_frei (b);
	return K->nNummer = nNummer;
}
int uwe_aktion_fertig (unsigned *pNummer)
{
	if (!s_nAktVoll) return -1;
	const auto &F = s_AktFertig[s_nAktVorn];
	*pNummer = F.nNummer;
	s_nAktVorn = (s_nAktVorn + 1) % 16, s_nAktVoll--;
	return F.bGut;
}
unsigned uwe_aktion_lesen (void *p, unsigned nMax, int *pStaerke)
{
	if (s_nAktKanal < 0) return 0;
	if (!s_bLaeuft) Wiederbeleben ();
	Pumpe ();
	const int i = s_nAktKopf;
	if (i < 0) return 0;
	const unsigned l = s_nLagerLang[i];
	if ((s_nAktKopf = s_nNach[i]) < 0) s_nAktEnde = -1;
	s_nNach[i] = -1, s_nAktDa--;
	if (pStaerke) *pStaerke = s_nLagerStark[i];
	if (l <= nMax) memcpy (p, s_pLager + i * GROESSE, l);
	Weg (i);
	return l <= nMax ? l : 0;
}
