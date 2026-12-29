// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
// Die SD-Anschlüsse des Allwinner H3 und H616. Einer liest die Speicherkarte, am anderen hängt der Funkchip
#include "h3.h"
#include "../linux/system.h"
#include <string.h>

enum { GCTRL = 0x00, CLKCR = 0x04, TMOUT = 0x08, WIDTH = 0x0C, BLKSZ = 0x10, BYTES = 0x14, CMD = 0x18, ARG = 0x1C, RESP = 0x20, IMASK = 0x30, RINT = 0x38, STATUS = 0x3C, NEUART = 0x5C, ABTAST = 0x144, FIFO = 0x200 };
enum { FERTIG = 1 << 2, DATENENDE = 1 << 3, STOPPENDE = 1 << 14, FUNK = 1 << 16, FEHLER = 0xBFC2 };
static uint32_t basis (int n) { return SDMMC + n * 0x1000u; }
#ifdef H616
#define MODUL(n) (CCU + 0x830 + 4 * (n))
#else
#define MODUL(n) (CCU + 0x88 + 4 * (n))
#endif
#define REG(o) R32 (basis (n) + (o))
static int bis (volatile uint32_t *p, uint32_t maske, uint32_t soll, unsigned us)
{
	const unsigned long long ab = lx_us ();
	while ((*p & maske) != soll) if (lx_us () - ab > us) return 0;
	return 1;
}
static int neutakt (int n)
{
	REG (CMD) = 1u << 31 | 1 << 21 | SdWarte;
	const int gut = bis (&REG (CMD), 1u << 31, 0, 200000);
	REG (RINT) = REG (RINT) & ~FUNK;
	return gut;
}
void sd_beginne (int n)
{
#ifdef H616
	setze (CCU + 0x84C, 1u << (16 + n), 1u << n);
	h3_warte (20);
	setze (CCU + 0x84C, 0, 1u << (16 + n));
#else
	setze (CCU + 0x60, 0, 1u << (8 + n));
	setze (CCU + 0x2C0, 1u << (8 + n), 0);
	h3_warte (20);
	setze (CCU + 0x2C0, 0, 1u << (8 + n));
#endif
	for (int i = 0; i < 6; i++) h3_stift (PIO, n ? 6 : 5, i, 2, 1);	// PG oder PF
	R32 (MODUL (n)) = 1u << 31;					// 24 MHz
	REG (GCTRL) = 7;
	bis (&REG (GCTRL), 7, 0, 100000);
	REG (TMOUT) = 0xFFFFFF40;
	REG (IMASK) = 0;
	REG (RINT) = ~0u;
	REG (GCTRL) = 1u << 31;						// Daten holt der Prozessor selbst
	REG (WIDTH) = 0;
}
int sd_takt (int n, unsigned hz)
{
#ifdef H616
	// Der H616 stimmt sich selbst ab, dafür nur die neue Art zu zählen einschalten. Beim Umstellen sieht er auf Leitung 0 nicht hin (Bit 31)
	REG (CLKCR) = (REG (CLKCR) & ~(1u << 16)) | 1u << 31;
	if (!neutakt (n)) return 0;
	unsigned quelle = hz <= 400000 ? 12000000 : 600000000, teiler = (quelle + hz - 1) / hz, halb = 0;	// hinter jeder Quelle steckt noch ein fester Teiler durch 2
	while (teiler > 16) teiler = (teiler + 1) / 2, halb++;
	R32 (MODUL (n)) = 1u << 31 | (quelle > 24000000 ? 1u << 24 : 0) | halb << 8 | (teiler - 1);
	REG (NEUART) |= 1u << 31;
	REG (ABTAST) = 1 << 7;
	REG (CLKCR) = (REG (CLKCR) & ~0xFFu) | 1u << 16 | 1u << 31;
	const int gut = neutakt (n);
	REG (CLKCR) &= ~(1u << 31);
	return gut;
#else
	REG (CLKCR) &= ~(1u << 16);
	if (!neutakt (n)) return 0;
	unsigned quelle = hz <= 24000000 ? 24000000 : 600000000, teiler = (quelle + hz - 1) / hz, halb = 0;
	while (teiler > 16) teiler = (teiler + 1) / 2, halb++;
	const unsigned aus = hz <= 25000000 ? 0 : 3, ein = hz <= 400000 ? 0 : hz <= 25000000 ? 5 : 4;	// Verzögerungen der Leitungen, Werte aus dem Handbuch von Allwinner
	R32 (MODUL (n)) = 1u << 31 | (quelle > 24000000 ? 1u << 24 : 0) | ein << 20 | halb << 16 | aus << 8 | (teiler - 1);
	REG (CLKCR) = (REG (CLKCR) & ~0xFFu) | 1u << 16;
	return neutakt (n);
#endif
}
void sd_breite (int n, int vier) { REG (WIDTH) = vier ? 1 : 0; }

static void fegen (int n) { setze (basis (n) + GCTRL, 0, 2); bis (&REG (GCTRL), 2, 0, 10000); }
static int los (int n, unsigned nr, uint32_t arg, uint32_t art, uint32_t antwort[4])
{
	REG (RINT) = REG (RINT) & ~FUNK;
	REG (ARG) = arg;
	REG (CMD) = 1u << 31 | art | nr;
	const unsigned long long ab = lx_us ();
	uint32_t i;
	while (!((i = REG (RINT)) & (FERTIG | FEHLER))) if (lx_us () - ab > 300000) break;
	if (!(i & FERTIG) || i & FEHLER)
	{
		REG (GCTRL) |= 7;
		bis (&REG (GCTRL), 7, 0, 10000);
		neutakt (n);
		REG (GCTRL) |= 1u << 31;
		return 0;
	}
	if (antwort) for (int k = 0; k < (art & SdLang ? 4 : 1); k++) antwort[k] = REG (RESP + 4 * k);
	return 1;
}
int sd_befehl (int n, unsigned nr, uint32_t arg, uint32_t art, uint32_t antwort[4])
{
	const int gut = los (n, nr, arg, art, antwort);
	REG (RINT) = REG (RINT) & ~FUNK;
	return gut;
}
int sd_daten (int n, unsigned nr, uint32_t arg, uint32_t art, uint32_t antwort[4], unsigned block, unsigned anzahl)
{
	fegen (n);
	REG (BLKSZ) = block;
	REG (BYTES) = block * anzahl;
	return los (n, nr, arg, art | SdDaten | SdWarte, antwort);
}
int sd_schiebe (int n, int schreiben, void *p, unsigned bytes)
{
	uint8_t *b = p;
	const int krumm = (uintptr_t) p & 3;
	unsigned worte = (bytes + 3) / 4;
	unsigned long long ab = lx_us ();
	while (worte)
	{
		const uint32_t s = REG (STATUS);
		if (s & (schreiben ? 8 : 4))					// voll oder leer
		{
			if (REG (RINT) & FEHLER || lx_us () - ab > 2000000) goto fehler;
			continue;
		}
		unsigned k = 1;
		if (!schreiben) { k = s >> 17 & 0x3FFF; if (!k) k = 1; if (k > worte) k = worte; }
		worte -= k;
		for (; k; k--, b += 4)
		{
			uint32_t w;
			if (schreiben) { if (krumm) memcpy (&w, b, 4); else w = *(uint32_t *) b; REG (FIFO) = w; }
			else { w = REG (FIFO); if (krumm) memcpy (b, &w, 4); else *(uint32_t *) b = w; }
		}
		ab = lx_us ();
	}
	const uint32_t ende = R32 (basis (n) + CMD) & SdStopp ? STOPPENDE : DATENENDE;
	ab = lx_us ();
	while (!(REG (RINT) & ende)) if (REG (RINT) & FEHLER || lx_us () - ab > 2000000) goto fehler;
	REG (RINT) = REG (RINT) & ~FUNK;
	return 1;
fehler:
	h3_melde ("SD %d: %s scheitert, Meldung %x", n, schreiben ? "Schreiben" : "Lesen", (unsigned) REG (RINT));
	REG (GCTRL) |= 7;
	bis (&REG (GCTRL), 7, 0, 10000);
	neutakt (n);
	REG (GCTRL) |= 1u << 31;
	REG (RINT) = REG (RINT) & ~FUNK;
	return 0;
}
int sd_belegt (int n, unsigned ms) { return bis (&REG (STATUS), 1 << 9, 0, ms * 1000); }
uint32_t sd_meldung (int n, uint32_t weg) { const uint32_t i = REG (RINT); if (weg) REG (RINT) = weg; return i; }
void sd_wecker (int n, int an) { REG (IMASK) = an ? FUNK : 0; setze (basis (n) + GCTRL, 0x10, an ? 0x10 : 0); }

// ---------------------------------------------------------------- Speicherkarte
static int s_langsam;			// nach Lesefehlern lieber mit halbem Takt
static int s_da, s_gross;		// gross: SDHC, zählt Blöcke statt Bytes
static uint32_t s_rca;
static unsigned long long s_groesse;
enum { R1 = SdAntwort | SdPruef, R3 = SdAntwort };

static int karte (void)
{
	uint32_t r[4];
	sd_beginne (0);
	if (!sd_takt (0, 400000)) return 0;
	h3_warte (2000);
	sd_befehl (0, 0, 0, SdAnfang, 0);
	const int neu = sd_befehl (0, 8, 0x1AA, R1, r) && (r[0] & 0xFFF) == 0x1AA;
	const unsigned long long ab = lx_us ();
	do
	{
		if (lx_us () - ab > 1500000 || !sd_befehl (0, 55, 0, R1, r) || !sd_befehl (0, 41, 0x00FF8000 | (neu ? 1u << 30 : 0), R3, r)) return 0;
		if (!(r[0] >> 31)) h3_warte (5000);
	}
	while (!(r[0] >> 31));
	s_gross = r[0] >> 30 & 1;
	uint32_t csd[4];
	if (!sd_befehl (0, 2, 0, SdAntwort | SdLang | SdPruef, r) || !sd_befehl (0, 3, 0, R1, r)) return 0;
	s_rca = r[0] & 0xFFFF0000;
	if (!sd_befehl (0, 9, s_rca, SdAntwort | SdLang | SdPruef, csd)) return 0;
	if (csd[3] >> 30 == 1) s_groesse = (((csd[2] & 0x3F) << 16 | csd[1] >> 16) + 1) * 524288ull;
	else
	{
		const uint32_t c = (csd[2] & 0x3FF) << 2 | csd[1] >> 30, m = csd[1] >> 15 & 7, l = csd[2] >> 16 & 15;
		s_groesse = (unsigned long long) (c + 1) << (m + 2 + l);
	}
	if (!sd_befehl (0, 7, s_rca, R1, r) || !sd_belegt (0, 500)) return 0;
	if (!sd_befehl (0, 55, s_rca, R1, r) || !sd_befehl (0, 6, 2, R1, r)) return 0;
	sd_breite (0, 1);
	if (!sd_befehl (0, 16, 512, R1, r)) return 0;
	// Schneller Gang: erst fragen, dann schalten
	static uint8_t stand[64] __attribute__ ((aligned (4)));
	int schnell = sd_daten (0, 6, 0x80FFFFF1, R1, r, 64, 1) && sd_schiebe (0, 0, stand, 64) && (stand[16] & 15) == 1;
	return sd_takt (0, schnell && !s_langsam ? 50000000 : 25000000);
}
int lx_karte (void)
{
	for (int i = 0; !s_da && i < 3; i++) s_da = karte ();
	return s_da;
}
unsigned long long lx_karte_groesse (void) { return s_groesse; }
static int blocks (int schreiben, uint32_t block, uint8_t *p, unsigned anzahl)
{
	uint32_t r[4];
	const uint32_t art = R1 | (schreiben ? SdSchreiben : 0) | (anzahl > 1 ? SdStopp : 0);
	const unsigned nr = (schreiben ? 24 : 17) + (anzahl > 1);
	for (int mal = 0; mal < 3; mal++)
	{
		if (sd_belegt (0, 1000) && sd_daten (0, nr, s_gross ? block : block * 512, art, r, 512, anzahl) && sd_schiebe (0, schreiben, p, anzahl * 512)
		    && (!schreiben || sd_belegt (0, 2000))) return 1;
		sd_befehl (0, 12, 0, R1, r);
		sd_belegt (0, 500);
		if (mal == 1) s_langsam = 1, s_da = 0, lx_karte ();
	}
	return 0;
}
// Circle liest und schreibt immer ganze Blöcke
static int alle (int schreiben, unsigned long long ort, void *p, unsigned n)
{
	if (!s_da || ort % 512 || n % 512) return 0;
	uint8_t *b = p;
	for (uint32_t block = ort / 512; n;)
	{
		const unsigned k = n > 262144 ? 512 : n / 512;	// ein Befehl für viel: Jeder neue kostet die Karte Zeit
		if (!blocks (schreiben, block, b, k)) return 0;
		block += k, b += k * 512, n -= k * 512;
	}
	h3_rauschen (0);
	return 1;
}
int lx_karte_lesen (unsigned long long ort, void *p, unsigned n) { return alle (0, ort, p, n); }
int lx_karte_schreiben (unsigned long long ort, const void *p, unsigned n) { return alle (1, ort, (void *) p, n); }
