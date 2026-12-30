// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
// Anschlüsse nach den Gerätebäumen von Raspberry Pi (rpi-6.12.y) und Linux (sun8i-h2-plus-bananapi-m2-zero.dts)
#include "bluetoothchip.h"
#include "kabelleitung.h"
#include "kernel.h"
#include "zustand.h"
#include <circle/logger.h>
#include <circle/machineinfo.h>
#include <circle/sched/scheduler.h>
#include <circle/timer.h>
#include <circle/util.h>
#include <fatfs/ff.h>
#ifdef TAFFLYN_H616
	#include "h3/uwe.h"
#elif defined TAFFLYN_NATIV
	#include "h3/h3.h"
#elif !defined TAFFLYN_LINUX && (!defined TAFFLYN_EMULATOR || defined TAFFLYN_BTPROBE)	// webprobe/bluetooth.py
	#define TAFFLYN_PI
	#include <circle/bcm2835.h>
	#include <circle/bcm2835int.h>
	#include <circle/bcmpropertytags.h>
	#include <circle/gpioclock.h>
	#include <circle/gpiopin.h>
	#include <circle/interrupt.h>
	#include <circle/memio.h>
	#include <circle/nulldevice.h>
	#include <circle/spinlock.h>
	#include <circle/synchronize.h>
	#if RASPPI >= 5
		#include <circle/bcm2712.h>
	#endif
#endif

namespace bluetoothchip
{
static const char Von[] = "bluetooth";
static CString s_Befund;				// der letzte Fehlschlag, für die Seite
static void Pause (unsigned n) { CScheduler::Get ()->MsSleep (n); }

#if defined TAFFLYN_PI && RASPPI <= 4
// ---------------------------------------------------------------- PL011
// Raspberry Pi OS nutzt Flusskontrolle nur an den Zeros (30 bis 33), sonst nur 32 und 33 bei 921600 Baud (Gerätebaum, pi-bluetooth/btuart).
// WICHTIG: Beim Einschalten muss unser RTS (am Chip CTS) oben sein. Ist es unten, rät der Chip das Tempo selbst („autobaud“) und kennt dann nur
// wenige Befehle: Zurücksetzen quittiert er, danach bleibt er stumm. So sah es am Pi 4 bis 0.5.70 aus. Linux: drive_rts_on_open in hci_bcm.c
#define REG(n) (ARM_UART0_BASE + (n))
enum { DR = 0x00, FR = 0x18, IBRD = 0x24, FBRD = 0x28, LCRH = 0x2C, CR = 0x30, IFLS = 0x34, IMSC = 0x38, MIS = 0x40, ICR = 0x44 };
enum { ENTGLEIST = 0xF00, RXLEER = 1 << 4, TXVOLL = 1 << 5, IRX = 1 << 4, ITX = 1 << 5, IRT = 1 << 6 };
static const unsigned EIN = 8192, AUS = 2048;	// Zweierpotenzen
static u8 s_Ein[EIN], s_Aus[AUS];
static volatile unsigned s_nEinHin, s_nEinAb, s_nAusHin, s_nAusAb;
static CSpinLock s_Schloss (IRQ_LEVEL);

static void Nachschieben (void)
{
	while (s_nAusAb != s_nAusHin && !(read32 (REG (FR)) & TXVOLL)) write32 (REG (DR), s_Aus[s_nAusAb++ % AUS]);
	write32 (REG (IMSC), IRX | IRT | (s_nAusAb != s_nAusHin ? ITX : 0));
}
static volatile unsigned s_nRufe;
static void Leeren (void)
{
	PeripheralEntry ();
	s_Schloss.Acquire ();
	write32 (REG (ICR), read32 (REG (MIS)));
	while (!(read32 (REG (FR)) & RXLEER))
	{
		const u32 d = read32 (REG (DR));
		if (!(d & ENTGLEIST & ~0x800) && s_nEinHin - s_nEinAb < EIN) s_Ein[s_nEinHin++ % EIN] = d;
	}
	Nachschieben ();
	s_Schloss.Release ();
	PeripheralExit ();
}
static void Unterbrechung (void *) { s_nRufe++, Leeren (); }
static boolean Zero (void) { const TMachineModel m = CMachineInfo::Get ()->GetMachineModel (); return m == MachineModelZeroW || m == MachineModelZero2W; }
boolean Da (void)
{
	switch (CMachineInfo::Get ()->GetMachineModel ())
	{
	case MachineModelZeroW: case MachineModelZero2W: case MachineModel3B: case MachineModel3APlus: case MachineModel3BPlus: case MachineModel4B: case MachineModel400: return TRUE;
	default: return FALSE;
	}
}
static boolean s_bFluss;		// CTS und RTS macht die Hardware, sonst halten wir RTS dauernd auf „darf senden“
static boolean s_bRuhe;			// RTS bleibt oben, solange der Chip angeht
static CGPIOPin *s_pStift[4];		// 30 CTS, 31 RTS, 32 TXD, 33 RXD
static void Steuern (void) { write32 (REG (CR), 1 << 9 | 1 << 8 | 1 | (s_bRuhe ? 0 : 1 << 11 | (s_bFluss ? 1 << 15 | 1 << 14 : 0))); }
static void Tempo (unsigned nBaud)
{
	const unsigned nTakt = CMachineInfo::Get ()->GetClockRate (CLOCK_ID_UART), n = (nTakt * 4 + nBaud / 2) / nBaud;	// in Vierundsechzigsteln
	PeripheralEntry ();
	for (unsigned i = 0; i < 100000 && read32 (REG (FR)) & 1 << 3; i++) {}	// sendet noch
	s_Schloss.Acquire ();
	write32 (REG (CR), 0);
	write32 (REG (IMSC), 0);
	write32 (REG (ICR), 0x7FF);
	write32 (REG (LCRH), 0);				// leert die Fächer
	write32 (REG (IBRD), n >> 6);
	write32 (REG (FBRD), n & 63);
	write32 (REG (IFLS), 1 << 3);				// melden ab einem Viertel, dann bleibt Luft
	write32 (REG (LCRH), 3 << 5 | 1 << 4);			// 8N1
	Steuern ();
	write32 (REG (IMSC), IRX | IRT);
	s_Schloss.Release ();
	PeripheralExit ();
}
static boolean s_bStumm;		// Die Firmware des Pi kennt den Schalter nicht
static void ChipAn (boolean bAn, boolean bRichten = FALSE)
{
	const TMachineModel m = CMachineInfo::Get ()->GetMachineModel ();
	if (Zero ())
	{
		static CGPIOPin *s_p;
		if (!s_p) s_p = new CGPIOPin (m == MachineModelZeroW ? 45 : 42, GPIOModeOutput);
		s_p->Write (bAn ? HIGH : LOW);
		return;
	}
	CBcmPropertyTags T;					// hängt an der Firmware des Pi
	TPropertyTagGPIOState G;
	if (bRichten)					// wie Linux: erst als Ausgang einrichten. Sonst hat das die Firmware schon getan
	{
		struct { TPropertyTag Tag; u32 nGPIO, nAusgang, nUmgekehrt, nZug, nNachOben, nState; } PACKED C = {{}, EXP_GPIO_BASE, 1, 0, 0, 0, bAn};
		T.GetTag (0x00038043, &C, sizeof C, 24);
	}
	G.nGPIO = EXP_GPIO_BASE, G.nState = bAn;
	s_bStumm = !T.GetTag (PROPTAG_SET_SET_GPIO_STATE, &G, sizeof G, 8);
}
// GPIO 32 aufwärts, verschoben: Bit 1 = RXD (33), Bit 4 = CTS (30)
static u32 Pegel (void)
{
	PeripheralEntry ();
	const u32 n = (read32 (ARM_GPIO_GPLEV0 + 4) & 3) | (read32 (ARM_GPIO_GPLEV0) >> 30 & 1) << 4;
	PeripheralExit ();
	return n;
}
static CString s_Leitung;
static const char *Takt (void)
{
	static CString T;
	T.Format (", %u MHz", CMachineInfo::Get ()->GetClockRate (CLOCK_ID_UART) / 1000000);
#if RASPPI <= 3
	PeripheralEntry ();
	T.Append (read32 (ARM_CM_BASE + 0x80) & 1 << 7 ? ", 32 kHz an" : ", 32 kHz aus");
	PeripheralExit ();
#endif
	return T;
}
// Was die Leitung wirklich schafft: 16 Zeichen zu 10 Bit, während der Chip aus ist
static unsigned Gemessen (void)
{
	PeripheralEntry ();
	const u64 nAb = CTimer::GetClockTicks64 ();
	for (unsigned i = 0; i < 16; i++) write32 (REG (DR), 0);
	u64 n;
	do n = CTimer::GetClockTicks64 () - nAb; while (read32 (REG (FR)) & 1 << 3 && n < 20000);
	PeripheralExit ();
	return n ? 160000000 / n : 0;
}
static boolean Strom (bool bAn, unsigned nArt)
{
	static boolean s_bBereit;
	if (!s_bBereit)
	{
		if (!bAn) return TRUE;
		s_bBereit = TRUE;
		CLogger::Get ()->Write (Von, LogNotice, "Die Leitung gehoert jetzt Bluetooth, das Protokoll steht nur noch auf der Seite");
		CLogger::Get ()->SetNewTarget (new CNullDevice);
		if (kabelleitung::OhneProtokoll ()) new CGPIOPin (14, GPIOModeInput), new CGPIOPin (15, GPIOModeInputPullUp);	// sonst gehören sie der Funkbrücke
		for (unsigned i = 0; i < 4; i++) (s_pStift[i] = new CGPIOPin (30 + i, GPIOModeAlternateFunction3))->SetPullMode (i == 0 || i == 3 ? GPIOPullModeUp : GPIOPullModeOff);
#if RASPPI <= 3
		// Der Chip schläft und horcht nach einem Takt von 32 kHz. Meist läuft er schon, das WLAN braucht ihn auch
		new CGPIOPin (43, GPIOModeAlternateFunction0);
		PeripheralEntry ();
		const boolean bTakt = read32 (ARM_CM_BASE + 0x80) & 1 << 4;
		PeripheralExit ();
		if (!bTakt) (new CGPIOClock (GPIOClock2, GPIOClockSourceOscillator))->Start (585, 3840, 1);	// 19,2 MHz durch 585,9375
#endif
		CInterruptSystem::Get ()->ConnectIRQ (ARM_IRQ_UART, Unterbrechung, 0);
	}
	ChipAn (FALSE);
	if (!bAn) return TRUE;
	const boolean bFrei = nArt == 2;			// wie Raspberry Pi OS am 3 und 4: nur TXD und RXD
	s_bFluss = !bFrei && Zero () != (nArt == 1);
	s_bRuhe = TRUE;
	Pause (50);
	s_nEinAb = s_nEinHin, s_nAusAb = s_nAusHin, s_nRufe = 0;
	Tempo (115200);
	s_pStift[1]->SetMode (bFrei ? GPIOModeInput : GPIOModeAlternateFunction3);
	s_pStift[1]->SetPullMode (GPIOPullModeUp);
	const unsigned nEcht = Gemessen ();
	s_pStift[3]->SetPullMode (GPIOPullModeDown), s_pStift[0]->SetPullMode (GPIOPullModeDown);
	Pause (10);
	const u32 nVor = Pegel ();
	ChipAn (TRUE, nArt & 1);
	Pause (nArt ? 500 : 200);
	const u32 nNach = Pegel ();				// Gegen den Zug nach unten: Oben hält RXD nur ein Chip, der läuft
	s_pStift[3]->SetPullMode (GPIOPullModeUp), s_pStift[0]->SetPullMode (GPIOPullModeUp);
	s_bRuhe = FALSE;
	PeripheralEntry ();
	Steuern ();
	PeripheralExit ();
	if (bFrei) s_pStift[1]->SetPullMode (GPIOPullModeDown);
	Pause (5);
	s_nEinAb = s_nEinHin;
	s_Leitung.Format ("%s Fluss, %u Baud, RXD %u%u, CTS %u%u", s_bFluss ? "mit" : "ohne", nEcht, nVor >> 1 & 1, nNach >> 1 & 1, nVor >> 4 & 1, nNach >> 4 & 1);
	if (s_bStumm) s_Leitung.Append (", Schalter stumm");
	return TRUE;
}
// Wie es um die Leitung steht, wenn ein Befehl ohne Antwort blieb: Rest = nicht gesendet, FR = Zustand der Leitung (PL011), U = Unterbrechungen
static void Nachtragen (void)
{
	CString T;
	PeripheralEntry ();
	const u32 nFR = read32 (REG (FR));
	PeripheralExit ();
	T.Format (", jetzt CTS %u, Rest %u, FR %02X, U %u", Pegel () >> 4 & 1, s_nAusHin - s_nAusAb, nFR, s_nRufe);
	s_Leitung.Append (T);
}
static bool Schreibe (const uint8_t *p, unsigned n)
{
	for (unsigned nAb = CTimer::GetClockTicks64 () / 1000; AUS - (s_nAusHin - s_nAusAb) < n; Pause (1)) if ((unsigned) (CTimer::GetClockTicks64 () / 1000) - nAb > 1000) return false;
	PeripheralEntry ();
	s_Schloss.Acquire ();
	while (n--) s_Aus[s_nAusHin++ % AUS] = *p++;
	Nachschieben ();
	s_Schloss.Release ();
	PeripheralExit ();
	return true;
}
static unsigned Lies (uint8_t *p, unsigned nMax)
{
	unsigned n = 0;
	Leeren ();						// auch ohne Unterbrechung, falls eine ausbleibt
	const unsigned nHin = s_nEinHin;
	DataMemBarrier ();
	while (n < nMax && s_nEinAb + n != nHin) p[n] = s_Ein[(s_nEinAb + n) % EIN], n++;
	DataMemBarrier ();
	s_nEinAb = s_nEinAb + n;
	return n;
}
static unsigned Schnell (void) { return CMachineInfo::Get ()->GetClockRate (CLOCK_ID_UART) >= 16 * 921600 ? 921600 : 115200; }

#elif defined TAFFLYN_PI || (defined TAFFLYN_NATIV && !defined TAFFLYN_H616)
// ---------------------------------------------------------------- 16550 mit Flusskontrolle in der Hardware: Der Chip wartet, bis wir abholen
#if defined TAFFLYN_NATIV && !defined TAFFLYN_H616
static u32 Rd (unsigned n) { return R32 (0x01c28400 + 4 * n); }
static void Wr (unsigned n, u32 w) { R32 (0x01c28400 + 4 * n) = w; }
static const unsigned TAKT = 24000000, FACH = 32, SCHNELL = 1500000;
boolean Da (void) { return TRUE; }			// nur der Banana Pi M2 Zero läuft so
static void Anschluss (void)
{
	setze (CCU + 0x6C, 0, 1 << 17), setze (CCU + 0x2D8, 0, 1 << 17);	// UART1: Takt an, aus dem Zurücksetzen
	for (int i = 6; i <= 9; i++) h3_stift (PIO, 6, i, 2, i == 7 || i == 9);	// PG6 TX, PG7 RX, PG8 RTS, PG9 CTS
	setze (0x01f00060, 0, 1);					// 32 kHz, wie in funk.cpp
	h3_stift_setze (PIO, 6, 13, 1), h3_stift (PIO, 6, 13, 1, 0);	// PG13: Chip soll wach bleiben
	h3_stift (PIO, 6, 11, 0, 0);
}
static void ChipAn (boolean bAn) { h3_stift_setze (PIO, 6, 12, bAn), h3_stift (PIO, 6, 12, 1, 0); }
#else
static u32 Rd (unsigned n) { return read32 (ARM_IO_BASE + 0x150C000 + 4 * n); }
static void Wr (unsigned n, u32 w) { write32 (ARM_IO_BASE + 0x150C000 + 4 * n, w); }
static const unsigned TAKT = 96000000, FACH = 16, SCHNELL = 3000000;
boolean Da (void) { const TMachineModel m = CMachineInfo::Get ()->GetMachineModel (); return m == MachineModel5 || m == MachineModel500; }
static void Aendere (uintptr a, u32 nMaske, u32 nWert) { write32 (a, (read32 (a) & ~nMaske) | nWert); }
static void Anschluss (void)
{
	// GPIO 24 RTS, 25 CTS, 26 TXD, 27 RXD, 29 Schalter. Der jüngere Chip D0 zählt seine Register anders (pinctrl-bcm2712.c)
	const boolean bD0 = CMachineInfo::Get ()->GetSoCStepping () >= SoCSteppingD0;
	const uintptr nArt = ARM_PINCTRL1_BASE + (bD0 ? 2 : 3) * 4, nZug = ARM_PINCTRL1_BASE + (bD0 ? 5 : 9) * 4;
	const unsigned z = bD0 ? 12 : 2;
	Aendere (nArt, 0xF0FFFF, bD0 ? 0x4444 : 0x4443);
	Aendere (nZug, 0xFF << z, (2 << 2 | 2 << 6) << z);		// CTS und RXD nach oben
	Aendere (ARM_GPIO1_IODIR0, 1 << 29, 0);
}
static void ChipAn (boolean bAn) { Aendere (ARM_GPIO1_DATA0, 1 << 29, bAn ? 1 << 29 : 0); }
#endif
enum { IER = 1, FCR = 2, LCR = 3, MCR = 4, LSR = 5 };
static boolean s_bFluss, s_bRuhe;		// Ruhe: RTS oben, solange der Chip angeht, siehe oben beim PL011
static CString s_Leitung;
static const char *Takt (void) { return ""; }
static void Tempo (unsigned nBaud)
{
	const unsigned n = (TAKT / 16 + nBaud / 2) / nBaud;
	for (unsigned i = 0; i < 100000 && !(Rd (LSR) & 0x40); i++) {}
	Wr (IER, 0), Wr (MCR, 0), Wr (FCR, 7);			// Beschäftigt nimmt der von Allwinner das Tempo nicht an, darum erst alles leeren
	for (unsigned i = 0; i < 3 && Rd (LCR) != 0x83; i++) Wr (LCR, 0x83), CTimer::SimpleusDelay (100);
	Wr (0, n & 255), Wr (1, n >> 8);
	Wr (LCR, 3);
	Wr (FCR, 1);
	Wr (MCR, s_bRuhe ? 0 : s_bFluss ? 0x22 : 2);		// RTS und CTS macht die Hardware
}
static boolean Strom (bool bAn, unsigned nArt)
{
	static boolean s_bBereit;
	if (!s_bBereit)
	{
		if (!bAn) return TRUE;
		s_bBereit = TRUE;
		Anschluss ();
	}
	ChipAn (FALSE);
	if (!bAn) return TRUE;
	s_bFluss = !(nArt == 1 || nArt == 2);
	s_bRuhe = TRUE;
	Pause (50);
	Tempo (115200);
	ChipAn (TRUE);
	Pause (nArt ? 500 : 200);
	s_bRuhe = FALSE;
	Wr (MCR, s_bFluss ? 0x22 : 2);
	s_Leitung = s_bFluss ? "mit Fluss" : "ohne Fluss";
	return TRUE;
}
static bool Schreibe (const uint8_t *p, unsigned n)
{
	for (unsigned nAb = CTimer::GetClockTicks64 () / 1000; n;)
	{
		if (Rd (LSR) & 0x20) { for (unsigned k = n < FACH ? n : FACH; k--; n--) Wr (0, *p++); continue; }
		if ((unsigned) (CTimer::GetClockTicks64 () / 1000) - nAb > 1000) return false;
	}
	return true;
}
static unsigned Lies (uint8_t *p, unsigned nMax)
{
	unsigned n = 0;
	while (n < nMax && Rd (LSR) & 1) p[n++] = Rd (0);
	return n;
}
static void Nachtragen (void) {}
static unsigned Schnell (void) { return SCHNELL; }

#elif defined TAFFLYN_H616
boolean Da (void) { return TRUE; }
static void Tempo (unsigned) {}
static const char *s_Leitung = "SDIO";
static const char *Takt (void) { return ""; }
static boolean Strom (bool bAn, unsigned) { return lx_blau (bAn); }
static bool Schreibe (const uint8_t *p, unsigned n) { return uwe_blau_senden (p, n); }
static unsigned Lies (uint8_t *p, unsigned nMax) { return uwe_blau_lesen (p, nMax); }
static void Nachtragen (void) {}
static unsigned Schnell (void) { return 0; }

#else
boolean Da (void) { return FALSE; }
static void Tempo (unsigned) {}
static const char *s_Leitung = "";
static const char *Takt (void) { return ""; }
static boolean Strom (bool, unsigned) { return FALSE; }
static bool Schreibe (const uint8_t *, unsigned) { return false; }
static unsigned Lies (uint8_t *, unsigned) { return 0; }
static void Nachtragen (void) {}
static unsigned Schnell (void) { return 0; }
#endif

// ---------------------------------------------------------------- Nachtrag für den Chip
#define ORT SD "/firmware/"
static CString *s_pOhne;				// so hieße die Datei, die beim Einschalten fehlte
static unsigned Nachtrag (const char *pChip, const uint8_t *&d)
{
	static u8 *s_p;
	static const unsigned MAX = 0x18000;
#if defined TAFFLYN_PI && RASPPI == 3
	if (Zero () && !strcmp (pChip, "BCM43430A1")) pChip = "SYN43430A1";	// SYN43436S: meldet sich gleich, braucht aber seinen eigenen, so auch in Raspberry Pi OS
#endif
	CString F (ORT);
	F.Append (pChip), F.Append (".hcd");
	if (!s_p) s_p = new u8[MAX];			// bleibt: So große Blöcke gibt Circle nicht zurück
	const unsigned n = s_p ? DateiLesen (F, s_p, MAX) : 0;
	delete s_pOhne;
	s_pOhne = n ? 0 : new CString (F);
	CLogger::Get ()->Write (Von, n ? LogNotice : LogWarning, n ? "Funkchip %s, Nachtrag %u Byte" : "Funkchip %s, sein Nachtrag fehlt noch", pChip, n);
	return d = s_p, n;
}
boolean NachtragNeu (void)
{
	FILINFO I;
	return s_pOhne && f_stat (*s_pOhne, &I) == FR_OK;
}
const TDatei *Dateien (unsigned *pn)
{
	static const TDatei D[] = {			// RPi-Distro/bluez-firmware, Stand in aktualisieren.cpp und bauen.py
		{"BCM43430A1", "c096ad4a5c3f06ed7d69eba246bf89ada9acba64a5b6f51b1e9c12f99bb1e1a7"},	// Zero W, 3B, Banana Pi
		{"SYN43430A1", "55071227c94d86369d04f9aff3bbfd4197a78a53dc350295123e1a8b048bba8f"},	// Zero 2 W, je nach Baujahr
		{"BCM43430B0", "338c2c6631131f516bfc7e64ef0872bd0402e1f98ef9d0c900eef0c814d90a25"},	// Zero 2 W, je nach Baujahr
		{"BCM4345C0", "51c45e77ddad91a19e96dc8fb75295b2087c279940df2634b23baf71b6dea42c"},	// 3A+, 3B+, 4, 5
		{"BCM4345C5", "fb9f4ec2df5301bd35f416384e103c012c5983024c49aa72fbbaf90177512caa"},	// manche 4
	};
#if (defined TAFFLYN_NATIV && !defined TAFFLYN_H616) || RASPPI == 1
	*pn = 1;
#elif RASPPI <= 3
	*pn = 4;
#else
	*pn = 2;
#endif
#ifdef TAFFLYN_H616
	*pn = 0;				// seine Dateien nennt aktualisieren.cpp
#endif
	if (!Da ()) *pn = 0;
	return D + (RASPPI >= 4 ? 3 : 0);
}

static void Merke (const char *p)
{
	if (!*p) { s_Befund = ""; CLogger::Get ()->Write (Von, LogNotice, "Bluetooth laeuft (%s)", (const char *) s_Leitung); return; }
	Nachtragen ();
	CString T;
	T.Format ("%s, %s", p, (const char *) s_Leitung);
	CLogger::Get ()->Write (Von, LogWarning, "%s", (const char *) T);
	if (*p == '1') s_Befund = CMachineInfo::Get ()->GetMachineName (), s_Befund.Append (Takt ());
	s_Befund.Append (" | "), s_Befund.Append (T);
}
const char *Befund (void) { return s_Befund; }

Bluetoothumwelt Umwelt (void)
{
	return {[] () -> uint32_t { return CTimer::GetClockTicks64 () / 1000; }, Pause, [] (uint8_t *p, unsigned n) { ZufallsBytes (p, n); },
		[] (bool b, unsigned a) -> bool { return Da () && Strom (b, a); }, Schreibe, Lies, Schnell, Tempo, Nachtrag, Merke};
}
}
