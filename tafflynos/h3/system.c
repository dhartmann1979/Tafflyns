// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
// TafflynOS allein auf dem Allwinner H3 oder H616, ohne Betriebssystem darunter: Speicher, Uhr, Schlaf, Wächter, Takt, Wärme, Zufall.
// Dieselbe Grenze wie bei der Fassung auf dem Linux-Kern (../linux/system.h). Ein Kern rechnet, die drei anderen bleiben aus
#include "h3.h"
#include "uwe.h"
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
			if (speicher && !strcmp (name, "reg"))		// Ort und Größe, beim H616 je zwei Worte
			{
				if (n >= 16 && !gross (wert) && gross (wert + 4) == 0x40000000) s_ram = gross (wert + 8) ? 0x80000000 : gross (wert + 12);
				else if (n >= 8 && gross (wert) == 0x40000000) s_ram = gross (wert + 4);
			}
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
#ifdef H616
		if (i >= 0x030 && i < 0x080) s_tafel[i] = i << 20 | 0xC16;	// Geräte
#else
		if (i >= 0x010 && i < 0x020) s_tafel[i] = i << 20 | 0xC16;
#endif
		if (i >= 0x400 && i < 0x400 + ram) s_tafel[i] = i << 20 | 0x11C0E;
#ifdef H616
		if (i == 0x400) s_tafel[i] = 0;				// dort liegt das Programm, das ausschaltet (Trusted Firmware)
#endif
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
	for (unsigned i = 0; !(R32 (UART + 0x14) & 0x20) && i < 100000; i++);
	R32 (UART) = c;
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
// Das Kabel zur Funkbrücke ist die Ausnahme: Sein Fach fasst 64 Byte, bei 1500000 Baud 0,4 ms. So lange schreibt schon die SD-Karte
#ifdef H616
#define KABEL (UART + 0x1400)
#else
#define KABEL (UART + 0xC00)
#endif
enum { KEIN = 16384, KAUS = 4096 };			// Zweierpotenzen
static uint8_t s_kein[KEIN], s_kaus[KAUS];
static volatile unsigned s_kein_hin, s_kein_ab, s_kaus_hin, s_kaus_ab;
__attribute__ ((target ("general-regs-only"))) static void kabel (void)
{
	(void) R32 (KABEL + 0x08);
	(void) R32 (KABEL + 0x7C);			// „beschäftigt“ meldet er sonst immer wieder
	uint32_t l;
	while ((l = R32 (KABEL + 0x14)) & 1)
	{
		const uint8_t b = (uint8_t) R32 (KABEL);
		if (s_kein_hin - s_kein_ab < KEIN) s_kein[s_kein_hin % KEIN] = b, s_kein_hin++;
	}
	if (l & 0x20) for (int i = 0; i < 64 && s_kaus_ab != s_kaus_hin; i++) R32 (KABEL) = s_kaus[s_kaus_ab % KAUS], s_kaus_ab++;
	R32 (KABEL + 4) = 1 | (s_kaus_ab != s_kaus_hin ? 2 : 0);
}
__attribute__ ((target ("general-regs-only"))) void h3_unterbrechung (void)
{
	const uint32_t a = R32 (GICC + 0x0C), nr = a & 1023;
	if (nr >= 1020) return;
#ifdef H616
	if (nr == IrqTakt)
	{
		__asm volatile ("mcr p15, 0, %0, c14, c3, 0\n isb" : : "r" (24000000 * 5));
#else
	if (nr == IrqZeitgeber)
	{
		R32 (ZEITGEBER + 4) = 1;
#endif
		// alle fünf Sekunden: Wächter füttern, solange sich die Hauptschleife meldet
		if (s_gemeldet && zaehler () - s_gemeldet < 240ull * 24000000) R32 (ZEITGEBER + 0xB0) = 0xA57 << 1 | 1;
	}
	else if (nr == IrqKabel) kabel ();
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
void h3_kabel_tempo (unsigned baud)
{
	const unsigned n = (24000000 / 16 + baud / 2) / baud;
	__asm volatile ("cpsid i");
	R32 (KABEL + 4) = 0, R32 (KABEL + 0x10) = 0, R32 (KABEL + 8) = 7;	// beschäftigt nimmt er das Tempo nicht an, darum erst alles leeren
	for (int i = 0; i < 5 && R32 (KABEL + 0x0C) != 0x83; i++) R32 (KABEL + 0x0C) = 0x83, h3_warte (100);
	R32 (KABEL) = n & 255, R32 (KABEL + 4) = n >> 8;
	R32 (KABEL + 0x0C) = 3;				// 8N1
	R32 (KABEL + 8) = 1 | 2 << 6;			// melden ab halb vollem Fach oder nach kurzer Ruhe
	R32 (KABEL + 4) = 1;
	__asm volatile ("cpsie i");
}
void h3_kabel_an (void)
{
#ifdef H616
	setze (CCU + 0x90C, 0, 1 << 21), setze (CCU + 0x90C, 0, 1 << 5);
#else
	setze (CCU + 0x2D8, 0, 1 << 19), setze (CCU + 0x6C, 0, 1 << 19);
#endif
	s_kein_ab = s_kein_hin, s_kaus_ab = s_kaus_hin;
	leitung (IrqKabel, 1);
}
void h3_kabel_aus (void) { leitung (IrqKabel, 0); R32 (KABEL + 4) = 0; }
unsigned h3_kabel_lesen (uint8_t *p, unsigned max)
{
	unsigned n = 0;
	const unsigned hin = s_kein_hin;
	for (; n < max && s_kein_ab != hin; n++) p[n] = s_kein[s_kein_ab % KEIN], s_kein_ab++;
	return n;
}
unsigned h3_kabel_senden (const uint8_t *p, unsigned n)
{
	unsigned k = 0;
	for (; k < n && s_kaus_hin - s_kaus_ab < KAUS; k++) s_kaus[s_kaus_hin % KAUS] = p[k], s_kaus_hin++;
	__asm volatile ("cpsid i");
	if (s_kaus_ab != s_kaus_hin) R32 (KABEL + 4) = 3;	// den Rest macht die Unterbrechung
	__asm volatile ("cpsie i");
	return k;
}
int h3_kabel_sendet (void) { return s_kaus_ab != s_kaus_hin || !(R32 (KABEL + 0x14) & 0x40); }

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
#ifdef H616
		__asm volatile ("mcr p15, 0, %0, c14, c3, 0" : : "r" (24000000 * 5));	// alle 5 s
		__asm volatile ("mcr p15, 0, %0, c14, c3, 1\n isb" : : "r" (1));
		leitung (IrqTakt, 1);
#else
		R32 (ZEITGEBER + 0x10) = 0;
		R32 (ZEITGEBER + 0x14) = 24000000 / 128 * 5;	// Zeitgeber 0, alle 5 s
		R32 (ZEITGEBER + 0x10) = 7 << 4 | 1 << 2 | 2;
		R32 (ZEITGEBER + 0x10) |= 1;
		R32 (ZEITGEBER) |= 1;
		leitung (IrqZeitgeber, 1);
#endif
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
		h3_aus ();
	}
	else
	{
		// Der Wächter startet nach einer halben Sekunde neu. Vorher aus, sonst zählt er vielleicht mit der alten Frist weiter
		R32 (ZEITGEBER + 0xB8) = 0;
		R32 (ZEITGEBER + 0xB4) = 1;
		R32 (ZEITGEBER + 0xB8) = 1;
		R32 (ZEITGEBER + 0xB0) = 0xA57 << 1 | 1;
	}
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
#ifdef H616
	h3_stift_setze (PIO, 2, 13, an);			// PC13, die grüne
	if (!da) h3_stift (PIO, 2, 13, 1, 0), da = 1;
#else
	h3_stift_setze (R_PIO, 0, 10, !an);			// PL10, leuchtet bei 0
	if (!da) h3_stift (R_PIO, 0, 10, 1, 0), da = 1;
#endif
}

// ---------------------------------------------------------------- Zufall. Einen verlässlichen eingebauten gibt es nicht, darum aus dem Rauschen zweier
// Schwinger, die nichts voneinander wissen (Quarz und der ungenaue im Chip), der Wärmemessung und dem Zeitpunkt von Paketen und Karte
static uint32_t sid (int n) { return R32 (SID + 4 * n); }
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
	for (int i = 0; i < 64; i++) h3_rauschen (lx_grad ()), h3_warte (50);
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
static void eigene (unsigned char mac[6])			// aus der Nummer im Chip, bleibt immer gleich
{
	const uint32_t a = sid (1) ^ sid (2), b = sid (3);
	mac[0] = 0x02, mac[1] = a >> 24, mac[2] = b >> 24, mac[3] = b >> 16, mac[4] = b >> 8, mac[5] = b;
}
#ifdef H616
int lx_blau (int an)
{
	unsigned char mac[6];
	eigene (mac), mac[0] = 0x06;
	return uwe_blau (an, mac);
}
int lx_aktion (int kanal)
{
	unsigned char mac[6];
	eigene (mac), mac[0] = 0x06;
	return uwe_aktion (kanal, mac);
}
#endif
int lx_netz (int wlan, unsigned char mac[6])
{
#ifndef H616
	if (wlan || strstr (s_modell, "M2-Zero")) return -1;	// der Banana Pi M2 Zero hat keine Buchse, dort vergeht mit Suchen nur Zeit
#endif
	eigene (mac);
#ifdef H616
	if (wlan) { mac[0] = 0x06; return uwe_beginne (mac) ? 1 : -1; }
#endif
	if (!netz_beginne (mac)) return -1;
	s_netz = 1;
	return 0;
}
#ifndef H616
#define uwe_verbunden() 0
#define uwe_senden(p, n) 0
#define uwe_lesen(p, n) 0
#endif
int lx_netz_verbunden (int nr) { return nr ? uwe_verbunden () : netz_verbunden (); }
int lx_netz_senden (int nr, const void *p, unsigned n) { return nr ? uwe_senden (p, n) : netz_senden (p, n); }
int lx_netz_lesen (int nr, void *p, unsigned n)
{
	const int l = nr ? uwe_lesen (p, n) : netz_lesen (p, n);
	if (l) h3_rauschen (l);
	return l;
}
void h3_funk (int an) { s_funk = an; sd_wecker (1, an); }

void h3_anfang (void)
{
	h3_haufen (_end, (size_t) (h3_ungepuffert - _end));
	s_start = zaehler ();
	gic ();
	__asm volatile ("cpsie i");
	h3_takt_beginne ();
	h3_waerme ();
	zufall ();
	for (void (**p) (void) = __init_start; p < __init_end; p++) (*p) ();
	main ();
	lx_ende (0);
}
