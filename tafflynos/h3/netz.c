// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
// Netzwerkbuchse des Allwinner H3 und H616. Der Banana Pi M2 Zero führt sie nur auf Lötpunkte, andere Platinen und der Emulator haben eine Buchse.
// Beim H3 steckt der Leitungsbaustein im Chip (100 MBit), am Orange Pi Zero 2 sitzt ein RTL8211F daneben (1000 MBit)
#include "h3.h"
#include "../linux/system.h"
#include <string.h>

#define E(o) R32 (EMAC + (o))
enum { CTL0 = 0, CTL1 = 4, INT_STA = 8, INT_EN = 0xC, TX0 = 0x10, TX1 = 0x14, TX_LISTE = 0x20, RX0 = 0x24, RX1 = 0x28, RX_LISTE = 0x34, RX_JETZT = 0xC4, FILTER = 0x38, MII_CMD = 0x48, MII = 0x4C, MAC_H = 0x50, MAC_L = 0x54 };
enum { ANZAHL = 128, GROESSE = 2048 };
struct stelle { volatile uint32_t stand, laenge, puffer, naechste; };
static struct stelle *s_rein, *s_raus;
static unsigned s_r, s_t;
static int s_laeuft;

static int phy (int reg, int wert)	// wert < 0: lesen
{
	if (wert >= 0) E (MII) = wert;
	E (MII_CMD) = 3u << 20 | 1 << 12 | reg << 4 | (wert >= 0 ? 2 : 0) | 1;
	const unsigned long long ab = lx_us ();
	while (E (MII_CMD) & 1) if (lx_us () - ab > 10000) return -1;
	return wert >= 0 ? 0 : (int) (E (MII) & 0xFFFF);
}
#ifdef H616
static void seite (int s, int reg, int weg, int dazu)	// der RTL8211F hat mehr Register, als Nummern da sind
{
	phy (31, s);
	const int w = phy (reg, -1);
	if (w >= 0) phy (reg, (w & ~weg) | dazu);
	phy (31, 0);
}
static int leitung (void)
{
	for (int i = 0; i < 17; i++)
	{
		if (i == 6) continue;
		h3_stift (PIO, 8, i, 2, 0);
		setze (PIO + 0x24 * 8 + 0x14 + i / 16 * 4, 0, 3u << i % 16 * 2);	// volle Kraft
	}
	setze (CCU + 0x97C, 1 << 16, 1);
	h3_warte (20);
	setze (CCU + 0x97C, 0, 1 << 16);
	R32 (SYSCON + 0x30) = 7 << 10 | 31 << 5 | 1 << 2 | 2;	// RGMII, gesendet wird 0,7 ns später, empfangen 3,1 ns. So steht es in Linux für diese Platine
	int k = -1;
	for (int i = 0; i < 50 && ((k = phy (2, -1)) < 0 || k == 0xFFFF || !k); i++) h3_warte (10000);
	if (k < 0 || k == 0xFFFF || !k) return 0;
	phy (0, 0x8000);
	for (int i = 0; i < 100 && phy (0, -1) & 0x8000; i++) h3_warte (5000);
	if (k == 0x001c)
	{
		seite (0xa43, 0x18, 1 << 1 | 1 << 2 | 1 << 12, 0);	// nicht einschlafen: ohne seinen Takt lässt sich der Netzwerkteil im H616 nicht zurücksetzen
		seite (0xd08, 0x11, 1 << 8, 0);			// die Verzögerung macht schon der H616
		seite (0xd08, 0x15, 1 << 3, 0);
	}
	phy (4, 0x1E1), phy (9, 0x200);
	phy (0, 0x1200);					// 10, 100 oder 1000 MBit, die Gegenstelle entscheidet mit
	return 1;
}
#endif
int netz_beginne (unsigned char mac[6])
{
#ifdef H616
	if (!leitung ()) { h3_melde ("Netzwerkbuchse: der Leitungsbaustein antwortet nicht"); return 0; }
#else
	setze (CCU + 0x60, 0, 1 << 17);
	setze (CCU + 0x70, 0, 1);
	setze (CCU + 0x2C0, 0, 1 << 17);
	setze (CCU + 0x2C8, 0, 1 << 2);
	R32 (0x01c00030) = 1u << 20 | 1 << 18 | 1 << 15;	// der eingebaute Leitungsbaustein, Adresse 1, 24 MHz
	h3_warte (10000);
#endif
	E (CTL1) = 1;
	const unsigned long long ab = lx_us ();
	while (E (CTL1) & 1) if (lx_us () - ab > 100000) return 0;
	E (CTL1) = 8u << 24;
#ifndef H616
	if (phy (2, -1) == 0xFFFF || phy (2, -1) < 0) return 0;
	phy (0, 0x8000), h3_warte (5000), phy (0, 0x1200);	// 10 oder 100 MBit, die Gegenstelle entscheidet mit
#endif
	E (MAC_H) = mac[4] | mac[5] << 8;
	E (MAC_L) = mac[0] | mac[1] << 8 | mac[2] << 16 | (uint32_t) mac[3] << 24;
	s_rein = (struct stelle *) h3_ungepuffert, s_raus = s_rein + ANZAHL;
	char *p = h3_ungepuffert + 4096;
	for (unsigned i = 0; i < ANZAHL; i++, p += 2 * GROESSE)
	{
		s_rein[i] = (struct stelle) {1u << 31, 1 << 24 | 2044, (uint32_t) (uintptr_t) p, (uint32_t) (uintptr_t) &s_rein[(i + 1) % ANZAHL]};
		s_raus[i] = (struct stelle) {0, 1 << 24, (uint32_t) (uintptr_t) (p + GROESSE), (uint32_t) (uintptr_t) &s_raus[(i + 1) % ANZAHL]};
	}
	riegel ();
	E (RX_LISTE) = (uint32_t) (uintptr_t) s_rein;
	E (TX_LISTE) = (uint32_t) (uintptr_t) s_raus;
	E (FILTER) = 1 << 16;					// auch alles für Gruppen
	E (RX1) = 1 << 1 | 1 << 30;
	E (TX1) = 1 << 1 | 1 << 30;
	E (CTL0) = 3 << 2 | 1;
	E (RX0) = 1u << 31 | 1 << 27;
	E (TX0) = 1u << 31;
	E (INT_EN) = 1 << 8;
	E (RX1) |= 1u << 31;
	return s_laeuft = 1;
}
int netz_verbunden (void)
{
	if (!s_laeuft) return 0;
	phy (1, -1);						// merkt sich Abbrüche, erst der zweite Wert ist der von jetzt
	const int an = phy (1, -1);
	if (an < 0 || !(an & 4)) return 0;
	const int kann = phy (4, -1) & phy (5, -1);
#ifdef H616
	const int giga = phy (10, -1);
	const uint32_t art = giga > 0 && giga & 0x800 ? 1 : kann & 0x100 ? 3 << 2 | 1 : kann & 0x80 ? 3 << 2 : kann & 0x40 ? 2 << 2 | 1 : kann & 0x20 ? 2 << 2 : 3 << 2 | 1;
#else
	const uint32_t art = kann & 0x100 ? 3 << 2 | 1 : kann & 0x80 ? 3 << 2 : kann & 0x40 ? 2 << 2 | 1 : kann & 0x20 ? 2 << 2 : 3 << 2 | 1;
#endif
	if ((E (CTL0) & 0xF) != art) E (CTL0) = art;
	return 1;
}
int netz_senden (const void *p, unsigned n)
{
	struct stelle *s = &s_raus[s_t];
	if (!s_laeuft || n > GROESSE - 4) return 0;
	for (unsigned i = 0; s->stand >> 31; i++) { if (i > 2000) return 0; h3_warte (1); }
	char *z = (char *) (uintptr_t) s->puffer;
	memcpy (z, p, n);
	if (n < 60) memset (z + n, 0, 60 - n), n = 60;
	s->laenge = 1 << 24 | 1 << 30 | 1 << 29 | n;
	riegel ();
	s->stand = 1u << 31;
	riegel ();
	s_t = (s_t + 1) % ANZAHL;
	E (TX1) |= 1u << 31;
	return 1;
}
int netz_lesen (void *p, unsigned n)
{
	if (!s_laeuft) return 0;
	E (INT_STA) = E (INT_STA);
	// Waren alle Plätze voll, vergisst die nachgebaute Buchse in QEMU, wo sie war, und hört nie wieder etwas. Die echte merkt es sich
	if (!E (RX_JETZT)) E (RX_LISTE) = (uint32_t) (uintptr_t) &s_rein[s_r];
	for (;;)
	{
		struct stelle *s = &s_rein[s_r];
		const uint32_t stand = s->stand;
		if (stand >> 31) return 0;
		riegel ();
		unsigned l = stand >> 16 & 0x3FFF;
		l = l > 4 ? l - 4 : 0;				// ohne Prüfsumme
		const int gut = l >= 14 && l <= n && !(stand & 0x400068DB);
		if (gut) memcpy (p, (const char *) (uintptr_t) s->puffer, l);
		s->stand = 1u << 31;
		riegel ();
		E (RX1) |= 1u << 31;
		s_r = (s_r + 1) % ANZAHL;
		if (gut) return l;
	}
}
