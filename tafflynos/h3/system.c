// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
// TafflynOS allein auf dem Allwinner H3, ohne Betriebssystem darunter: Speicher, Uhr, Schlaf, Wächter, Takt, Wärme, Zufall.
// Dieselbe Grenze wie bei der Fassung auf dem Linux-Kern (../linux/system.h). Ein Kern rechnet, die drei anderen bleiben aus
#include "h3.h"
#include "../linux/system.h"
#include <bearssl.h>
#include <stdarg.h>
#include <string.h>

int vsnprintf (char *, size_t, const char *, va_list);
extern char _end[];
extern void (*__init_start[]) (void), (*__init_end[]) (void);
int main (void);
void h3_haufen (char *p, size_t n);			// haufen.cpp

// ---------------------------------------------------------------- Beschreibung der Platine, die U-Boot mitgibt (FDT)
static uint32_t gross (const void *p) { const uint8_t *b = p; return (uint32_t) b[0] << 24 | b[1] << 16 | b[2] << 8 | b[3]; }
static char s_modell[64];
static uint32_t s_ram;
char *h3_ungepuffert;
static void platine (const char *f)
{
	if (!f || gross (f) != 0xD00DFEED) return;
	const char *p = f + gross (f + 8), *namen = f + gross (f + 12);
	int tiefe = 0, speicher = 0;
	for (;;)
	{
		const uint32_t art = gross (p);
		p += 4;
		if (art == 1)
		{
			if (++tiefe == 2) speicher = !strncmp (p, "memory", 6) && (!p[6] || p[6] == '@');
			p += (strlen (p) + 4) & ~3u;
		}
		else if (art == 2) { if (tiefe-- == 2) speicher = 0; }
		else if (art == 3)
		{
			const uint32_t n = gross (p);
			const char *name = namen + gross (p + 4), *wert = p + 8;
			if (tiefe == 1 && !strcmp (name, "model")) { const uint32_t k = n < sizeof s_modell ? n : sizeof s_modell - 1; memcpy (s_modell, wert, k), s_modell[k] = 0; }
			if (speicher && !strcmp (name, "reg") && n >= 8 && gross (wert) == 0x40000000) s_ram = gross (wert + 4);
			p = wert + ((n + 3) & ~3u);
		}
		else if (art != 4) return;
	}
}

// ---------------------------------------------------------------- Speicherverwaltung: 1:1, in Stücken von 1 MB
static uint32_t s_tafel[4096] __attribute__ ((aligned (16384)));
uint32_t *h3_speicher (const char *f)			// läuft noch ohne Zwischenspeicher
{
	platine (f);
	if (s_ram < 128u << 20 || s_ram > 0x80000000u) s_ram = 512u << 20;	// so viel hat der Banana Pi M2 Zero
	const uint32_t ram = s_ram >> 20;
	for (uint32_t i = 0; i < 4096; i++)
	{
		s_tafel[i] = 0;					// alles andere, auch die Adresse 0, führt zum Absturzbericht
		if (i >= 0x010 && i < 0x020) s_tafel[i] = i << 20 | 0xC16;	// Geräte
		if (i >= 0x400 && i < 0x400 + ram) s_tafel[i] = i << 20 | 0x11C0E;
	}
	const uint32_t letzte = 0x400 + ram - 1;
	s_tafel[letzte] = letzte << 20 | 0x11C12;		// ohne Zwischenspeicher, für die Netzwerkbuchse
	h3_ungepuffert = (char *) (uintptr_t) (letzte << 20);
	return s_tafel;
}
unsigned long lx_ram (void) { return s_ram / 1024; }

// ---------------------------------------------------------------- Konsole und Absturz
static void zeichen (char c)
{
	for (unsigned i = 0; !(R32 (0x01c28014) & 0x20) && i < 100000; i++);
	R32 (0x01c28000) = c;
}
void lx_schreiben (const void *p, unsigned n) { for (const char *c = p; n--; c++) { if (*c == '\n') zeichen ('\r'); zeichen (*c); } }
void h3_melde (const char *text, ...)
{
	char t[200];
	va_list v;
	va_start (v, text);
	const int n = vsnprintf (t, sizeof t - 2, text, v);
	va_end (v);
	lx_schreiben ("h3: ", 4), lx_schreiben (t, n < (int) sizeof t - 2 ? n : (int) sizeof t - 3), lx_schreiben ("\n", 1);
}
// Woher kam er? Alles auf dem Stapel, was wie eine Stelle im Programm aussieht
void h3_spur (const uint32_t *sp)
{
	extern char __init_start_text[], __ende_text[];
	unsigned n = 0;
	lx_schreiben ("h3: Spur", 8);
	for (unsigned i = 0; i < 400 && n < 16; i++)
	{
		const uint32_t w = sp[i];
		char t[12];
		if (w <= (uint32_t) (uintptr_t) __init_start_text || w >= (uint32_t) (uintptr_t) __ende_text || (w & 3) || (R32 (w - 4) >> 24 & 15) != 11) continue;	// davor steht ein Aufruf
		for (int k = 0; k < 8; k++) t[k + 1] = "0123456789abcdef"[w >> (28 - 4 * k) & 15];
		t[0] = ' ', n++;
		lx_schreiben (t, 9);
	}
	lx_schreiben ("\n", 1);
}
void h3_absturz (int art, const uint32_t *r, uint32_t sp, uint32_t lr)
{
	uint32_t ort, grund;
	if (art == 1) { __asm volatile ("mrc p15, 0, %0, c6, c0, 2" : "=r" (ort)); __asm volatile ("mrc p15, 0, %0, c5, c0, 1" : "=r" (grund)); }
	else { __asm volatile ("mrc p15, 0, %0, c6, c0, 0" : "=r" (ort)); __asm volatile ("mrc p15, 0, %0, c5, c0, 0" : "=r" (grund)); }
	h3_melde ("TafflynOS ist abgestuerzt: Art %d, Adresse %x, Grund %x, PC %x, LR %x, SP %x", art, (unsigned) ort, (unsigned) grund, (unsigned) r[13], (unsigned) lr, (unsigned) sp);
	if (sp > 0x42000000 && sp < (uint32_t) (uintptr_t) h3_ungepuffert - 2000) h3_spur ((const uint32_t *) (uintptr_t) sp);
	lx_ende (0);
}

// ---------------------------------------------------------------- Uhr: läuft mit 24 MHz, auch wenn der Prozessor schläft oder langsamer rechnet
static inline uint64_t zaehler (void) { uint32_t l, h; __asm volatile ("isb\n mrrc p15, 0, %0, %1, c14" : "=r" (l), "=r" (h)); return (uint64_t) h << 32 | l; }
static uint64_t s_start;				// der Zähler läuft über einen Neustart hinweg weiter
unsigned long long lx_us (void) { return (zaehler () - s_start) / 24; }
void h3_warte (unsigned us) { const uint64_t bis = zaehler () + (uint64_t) us * 24; while (zaehler () < bis); }

// ---------------------------------------------------------------- Unterbrechungen wecken nur. Die Arbeit machen die Aufgaben danach
static int s_netz, s_funk;
static volatile uint64_t s_gemeldet;
volatile int h3_funk_wach;
static void leitung (int nr, int an) { R32 ((an ? GICD + 0x100 : GICD + 0x180) + nr / 32 * 4) = 1u << nr % 32; }
__attribute__ ((target ("general-regs-only"))) void h3_unterbrechung (void)
{
	const uint32_t a = R32 (GICC + 0x0C), nr = a & 1023;
	if (nr >= 1020) return;
	if (nr == IrqZeitgeber)
	{
		R32 (ZEITGEBER + 4) = 1;			// alle fünf Sekunden: Wächter füttern, solange sich die Hauptschleife meldet
		if (s_gemeldet && zaehler () - s_gemeldet < 240ull * 24000000) R32 (ZEITGEBER + 0xB0) = 0xA57 << 1 | 1;
	}
	else R32 (GICD + 0x180 + nr / 32 * 4) = 1u << nr % 32;	// bis zum nächsten Schlaf still
	riegel ();
	R32 (GICC + 0x10) = a;
}
static void gic (void)
{
	R32 (GICD) = 0;
	for (int i = 0; i < 5; i++) R32 (GICD + 0x180 + 4 * i) = ~0u;
	for (int i = 0; i < 160; i += 4) R32 (GICD + 0x400 + i) = 0xA0A0A0A0;
	for (int i = 32; i < 160; i += 4) R32 (GICD + 0x800 + i) = 0x01010101;
	R32 (GICD) = 1;
	R32 (GICC + 4) = 0xF0;
	R32 (GICC) = 1;
}
// Schläft, bis die Zeit um ist, ein Paket kommt oder der Funkchip sich meldet
void lx_warten (unsigned us)
{
	if (us < 20) { if (us) h3_warte (us); return; }
	if (s_funk && sd_meldung (1, 0) & 1 << 16) { h3_funk_wach = 1; return; }
	__asm volatile ("cpsid i");
	leitung (IrqUhr, 1);
	if (s_netz) leitung (IrqNetz, 1);
	if (s_funk) leitung (IrqFunk, 1);
	__asm volatile ("mcr p15, 0, %0, c14, c2, 0" : : "r" (us * 24));
	__asm volatile ("mcr p15, 0, %0, c14, c2, 1\n isb" : : "r" (1));
	riegel ();
	__asm volatile ("wfi");
	__asm volatile ("mcr p15, 0, %0, c14, c2, 1\n isb" : : "r" (0));
	__asm volatile ("cpsie i\n isb");
	if (s_funk && sd_meldung (1, 0) & 1 << 16) h3_funk_wach = 1;
}
void lx_schlaf (unsigned us) { const unsigned long long bis = lx_us () + us; for (long long n; (n = (long long) (bis - lx_us ())) > 0;) lx_warten (n > 1000000 ? 1000000 : (unsigned) n); }

void lx_wachhund (unsigned s)
{
	(void) s;
	if (!s_gemeldet)
	{
		R32 (ZEITGEBER + 0x10) = 0;
		R32 (ZEITGEBER + 0x14) = 24000000 / 128 * 5;	// Zeitgeber 0, alle 5 s
		R32 (ZEITGEBER + 0x10) = 7 << 4 | 1 << 2 | 2;
		R32 (ZEITGEBER + 0x10) |= 1;
		R32 (ZEITGEBER) |= 1;
		leitung (IrqZeitgeber, 1);
		R32 (ZEITGEBER + 0xB4) = 1;
		R32 (ZEITGEBER + 0xB8) = 0xB << 4 | 1;		// 16 s
		R32 (ZEITGEBER + 0xB0) = 0xA57 << 1 | 1;
	}
	s_gemeldet = zaehler ();
}
void lx_ende (int aus)
{
	__asm volatile ("cpsid i");
	if (aus)
	{
		lx_led (0);
		R32 (ZEITGEBER + 0xB8) = 0;
		h3_stift_setze (R_PIO, 0, 8, 0), h3_stift (R_PIO, 0, 8, 1, 0);	// PL8 schaltet dem Rechenkern den Strom ab
	}
	else R32 (ZEITGEBER + 0xB4) = 1, R32 (ZEITGEBER + 0xB8) = 1;	// der Wächter startet nach einer halben Sekunde neu
	while (1) __asm volatile ("wfi");
}

// ---------------------------------------------------------------- Anschlüsse, Leuchte
void h3_stift (uint32_t basis, int port, int nr, int art, int zug)
{
	const uint32_t p = basis + 0x24 * port;
	setze (p + nr / 8 * 4, 7u << nr % 8 * 4, (uint32_t) art << nr % 8 * 4);
	setze (p + 0x1C + nr / 16 * 4, 3u << nr % 16 * 2, (uint32_t) zug << nr % 16 * 2);
}
void h3_stift_setze (uint32_t basis, int port, int nr, int an) { setze (basis + 0x24 * port + 0x10, 1u << nr, an ? 1u << nr : 0); }
void lx_led (int an)
{
	static int da;
	h3_stift_setze (R_PIO, 0, 10, !an);			// PL10, leuchtet bei 0
	if (!da) h3_stift (R_PIO, 0, 10, 1, 0), da = 1;
}

// ---------------------------------------------------------------- Wärme
static uint32_t sid (int n) { return R32 (0x01c14200 + 4 * n); }
#define THS 0x01c25000u
static void waerme (void)
{
	setze (CCU + 0x68, 0, 1 << 8);
	setze (CCU + 0x2D0, 0, 1 << 8);
	R32 (CCU + 0x74) = 1u << 31 | 0;			// 24 MHz
	const uint32_t eich = sid (13) & 0xFFF;		// im Werk gemessen
	if (eich) setze (THS + 0x74, 0xFFF, eich);
	R32 (THS + 0x70) = 1 << 2 | 1;
	R32 (THS + 0x44) = 365u << 12;
	R32 (THS) = 479;
	R32 (THS + 0x40) = 479u << 16 | 1;
}
int lx_grad (void)
{
	const int w = R32 (THS + 0x80) & 0xFFF;
	h3_rauschen (w);
	return w ? 217000 - w * 1211 / 10 : 0;
}

// ---------------------------------------------------------------- Takt des Prozessors. Bis 816 MHz reichen 1,1 V, darüber braucht er 1,3 V (PL1)
static unsigned s_mhz;
static unsigned takt_lesen (void)
{
	const uint32_t p = R32 (CCU);
	if ((R32 (CCU + 0x50) >> 16 & 3) < 2) return 24;
	return 24 * ((p >> 8 & 31) + 1) * ((p >> 4 & 3) + 1) / ((p & 3) + 1) >> (p >> 16 & 3);
}
unsigned lx_takt (int was) { return (was == 1 ? 480 : was == 2 ? 1008 : s_mhz) * 1000000u; }
int lx_takt_setzen (unsigned hz)
{
	unsigned mhz = hz / 1000000;
	mhz = mhz >= 1008 ? 1008 : mhz > 816 ? 816 : mhz < 480 ? 480 : mhz / 48 * 48;	// krumme Werte dazwischen brächten nichts
	if (mhz == s_mhz) return 1;
	if (mhz > 816) h3_stift_setze (R_PIO, 0, 1, 1), h3_stift (R_PIO, 0, 1, 1, 0), h3_warte (400);
	setze (CCU + 0x50, 3 << 16, 1 << 16);			// solange die PLL sich einstellt, mit 24 MHz weiter
	riegel ();
	h3_warte (2);
	R32 (CCU) = 1u << 31 | (mhz / 48 - 1) << 8 | 1 << 4;	// 24 MHz * N * 2
	for (unsigned i = 0; !(R32 (CCU) >> 28 & 1) && i < 200; i++) h3_warte (5);
	h3_warte (20);
	setze (CCU + 0x50, 3 << 16 | 3, 2 << 16 | 2);
	riegel ();
	h3_warte (2);
	if (mhz <= 816) h3_stift_setze (R_PIO, 0, 1, 0), h3_stift (R_PIO, 0, 1, 1, 0);
	s_mhz = mhz;
	return 1;
}

// ---------------------------------------------------------------- Zufall. Der H3 hat keinen verlässlichen eingebauten, darum aus dem Rauschen zweier
// Schwinger, die nichts voneinander wissen (Quarz und der ungenaue im Chip), der Wärmemessung und dem Zeitpunkt von Paketen und Karte
static uint8_t s_topf[32];
static uint32_t s_misch[16];
static unsigned s_nMisch;
static inline uint32_t takte (void) { uint32_t t; __asm volatile ("mrc p15, 0, %0, c9, c13, 0" : "=r" (t)); return t; }
static void einruehren (const void *p, unsigned n)
{
	br_sha256_context c;
	br_sha256_init (&c), br_sha256_update (&c, s_topf, 32), br_sha256_update (&c, p, n), br_sha256_out (&c, s_topf);
}
void h3_rauschen (uint32_t x)
{
	s_misch[s_nMisch % 16] = (s_misch[s_nMisch % 16] << 5 | s_misch[s_nMisch % 16] >> 27) ^ x ^ takte () * 2654435761u;
	if (++s_nMisch % 16 == 0) einruehren (s_misch, sizeof s_misch);
}
static void zufall (void)
{
	__asm volatile ("mcr p15, 0, %0, c9, c12, 0" : : "r" (5));
	__asm volatile ("mcr p15, 0, %0, c9, c12, 1" : : "r" (1u << 31));
	for (int i = 0; i < 4; i++) h3_rauschen (sid (i));
	// Zeitgeber 1 hängt am ungenauen Schwinger, die Takte zählt der Quarz
	R32 (ZEITGEBER + 0x24) = 0xFFFFFFFF;
	R32 (ZEITGEBER + 0x20) = 2;
	R32 (ZEITGEBER + 0x20) |= 1;
	uint32_t vorher = 0, war = takte (), anders = 0;
	unsigned n = 0;
	const unsigned long long ab = lx_us ();
	for (uint32_t t = R32 (ZEITGEBER + 0x28); n < 1024 && lx_us () - ab < 400000;)
	{
		const uint32_t j = R32 (ZEITGEBER + 0x28);
		if (j == t) continue;
		t = j;
		const uint32_t jetzt = takte (), d = jetzt - war;
		war = jetzt;
		if (d != vorher) anders++;
		vorher = d;
		h3_rauschen (d), n++;
	}
	R32 (ZEITGEBER + 0x20) = 0;
	if (n < 1024 || anders < n / 4) h3_melde ("Zufall ist schwach: %u von %u Messungen anders", (unsigned) anders, n);
	for (int i = 0; i < 64; i++) h3_rauschen (R32 (THS + 0x80)), h3_warte (50);
	einruehren (s_misch, sizeof s_misch);
}
void lx_zufall (void *p, unsigned n)
{
	static uint64_t mal;
	h3_rauschen ((uint32_t) zaehler ());
	for (uint8_t *z = p; n;)
	{
		uint8_t aus[32];
		br_sha256_context c;
		mal++;
		br_sha256_init (&c), br_sha256_update (&c, s_topf, 32), br_sha256_update (&c, &mal, 8), br_sha256_update (&c, "aus", 3), br_sha256_out (&c, aus);
		const unsigned k = n < 32 ? n : 32;
		memcpy (z, aus, k), z += k, n -= k;
	}
	einruehren ("weiter", 6);				// aus dem Topf danach lässt sich nichts Früheres ausrechnen
}

// ---------------------------------------------------------------- Netz und das Übrige
int lx_modell (char *p, unsigned n) { const unsigned l = strlen (s_modell); if (!l) return 0; strncpy (p, s_modell, n - 1), p[n - 1] = 0; return l; }
const char *lx_chip (void) { return "Allwinner H3"; }
int lx_netz (int wlan, unsigned char mac[6])
{
	if (wlan || strstr (s_modell, "M2-Zero")) return -1;	// der Banana Pi M2 Zero hat keine Buchse, dort vergeht mit Suchen nur Zeit
	const uint32_t a = sid (1) ^ sid (2), b = sid (3);
	mac[0] = 0x02, mac[1] = a >> 24, mac[2] = b >> 24, mac[3] = b >> 16, mac[4] = b >> 8, mac[5] = b;
	if (!netz_beginne (mac)) return -1;
	s_netz = 1;
	return 0;
}
int lx_netz_verbunden (int nr) { return !nr && netz_verbunden (); }
int lx_netz_senden (int nr, const void *p, unsigned n) { return !nr && netz_senden (p, n); }
int lx_netz_lesen (int nr, void *p, unsigned n)
{
	const int l = nr ? 0 : netz_lesen (p, n);
	if (l) h3_rauschen (l);
	return l;
}
void h3_funk (int an) { s_funk = an; sd_wecker (1, an); }

void h3_anfang (void)
{
	h3_haufen (_end, (size_t) (h3_ungepuffert - _end));
	setze (0x01f01428, 0, 1);				// Takt für Anschluss PL
	s_start = zaehler ();
	gic ();
	__asm volatile ("cpsie i");
	s_mhz = takt_lesen ();
	waerme ();
	zufall ();
	for (void (**p) (void) = __init_start; p < __init_end; p++) (*p) ();
	main ();
	lx_ende (0);
}
