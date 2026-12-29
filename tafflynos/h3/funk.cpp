// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
// Verbindet den WLAN-Treiber von Circle (addon/wlan, aus Plan 9) mit dem Allwinner H3. Ersetzt dort emmc.c und p9arch.cpp.
// Der Funkchip AP6212 ist ein BCM43438 oder BCM43430 wie im Raspberry Pi 3 und Zero W, er hängt am zweiten SD-Anschluss (PG0 bis PG5)
#include "h3.h"
#include "../linux/system.h"
#include <circle/logger.h>
#include <circle/sched/scheduler.h>
#include <circle/sched/synchronizationevent.h>
#include <circle/timer.h>
#include <wlan/p9compat.h>

extern "C" {
void h3_funk (int an);

void gpiosel (unsigned, enum gpio_mode_t) {}
void gpiopulloff (unsigned) {}
void gpiopullup (unsigned) {}
unsigned getclkrate (unsigned) { return 24000000; }
void delay (unsigned n) { h3_warte (n * 1000); }
void microdelay (unsigned n) { h3_warte (n); }
void coherence (void) { riegel (); }
void p9arch_init (void) {}

static unsigned s_nBlock, s_nAnzahl;

static int Beginne (void)
{
	// Strom weg und wieder an: PL7. Der Chip braucht dazu den langsamen Takt von 32 kHz
	R32 (0x01f00000) = 0x16AA0001;			// vom Quarz, nicht vom ungenauen Schwinger im Chip
	setze (0x01f00060, 0, 1);
	h3_stift_setze (R_PIO, 0, 7, 0), h3_stift (R_PIO, 0, 7, 1, 0);
	h3_warte (20000);
	h3_stift_setze (R_PIO, 0, 7, 1);
	h3_warte (200000);
	sd_beginne (1);
	return 0;
}
static void An (void) { sd_takt (1, 400000); }
static int Name (char *p, int n) { return snprint (p, n, "Allwinner H3 SDIO"); }

static int Befehl (u32int nr, u32int arg, u32int *antwort)
{
	uint32_t r[4] = {};
	uint32_t art = SdAntwort | SdPruef;
	boolean gut;
	if (nr == 0) { sd_breite (1, 0), sd_takt (1, 400000); art = SdAnfang; }
	else if (nr == 5 || nr == 41) art = SdAntwort;
	else if (nr == 2 || nr == 9) art |= SdLang;
	if (nr == 53) gut = sd_daten (1, nr, arg, art | (arg >> 31 ? SdSchreiben : 0), r, s_nBlock, s_nAnzahl ? s_nAnzahl : 1);
	else gut = sd_befehl (1, nr, arg, art, r);
	if (!gut && nr)			// auf Befehl 0 antwortet niemand
	{
		static unsigned s_n;
		if (s_n++ < 12) CLogger::Get ()->Write ("sdio", LogWarning, "Befehl %u (%x) scheitert", (unsigned) nr, (unsigned) arg);
		error (Eio);
	}
	antwort[0] = r[0];
	if (nr == 7) { sd_belegt (1, 500); h3_warte (1000); sd_takt (1, 25000000); h3_warte (1000); }
	if (nr == 52 && (arg & ~0xFFu) == (1u << 31 | 7 << 9)) sd_breite (1, (arg & 3) == 2);	// Breite in Register 7 des Chips
	return 0;
}
void sdiofast (int bAn) { h3_warte (1000), sd_takt (1, bAn ? 50000000 : 25000000), h3_warte (1000); }	// ether4330.c prüft und schaltet zurück
static void Vorbereiten (int, void *, int nBlock, int nAnzahl) { s_nBlock = nBlock, s_nAnzahl = nAnzahl; }
static void Schieben (int bSchreiben, uchar *p, int n)
{
	if (sd_schiebe (1, bSchreiben, p, n) && (!bSchreiben || sd_belegt (1, 500))) return;
	CLogger::Get ()->Write ("sdio", LogWarning, "%s von %d Bytes scheitert", bSchreiben ? "Schreiben" : "Lesen", n);
	error (Eio);
}
}
SDio sdio = {"h3sdio", Beginne, An, Name, Befehl, Vorbereiten, Schieben};
extern "C" {

static CSynchronizationEvent s_Ruf;
void h3_geweckt (void) { if (h3_funk_wach) h3_funk_wach = 0, s_Ruf.Set (); }	// aus der Ruhe heraus, siehe geraet.cpp

// Meldet sich der Funkchip, weckt das auch den schlafenden Prozessor (lx_warten)
int sdiocardintr (int bWarten)
{
	static boolean s_bAn;
	if (!s_bAn) s_bAn = TRUE, h3_funk (1);
	while (!(sd_meldung (1, 0) & 1u << 16))
	{
		if (!bWarten) return 0;
		s_Ruf.Clear ();
		s_Ruf.WaitWithTimeout (50000);
	}
	sd_meldung (1, 1u << 16);
	return 1;
}
}
