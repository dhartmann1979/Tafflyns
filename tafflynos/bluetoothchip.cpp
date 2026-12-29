// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
// Anschlüsse nach den Gerätebäumen von Raspberry Pi (rpi-6.12.y) und Linux (sun8i-h2-plus-bananapi-m2-zero.dts)
#include "bluetoothchip.h"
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
#elif !defined TAFFLYN_LINUX && !defined TAFFLYN_EMULATOR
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
static void Pause (unsigned n) { CScheduler::Get ()->MsSleep (n); }

#if defined TAFFLYN_PI && RASPPI <= 4
// ---------------------------------------------------------------- PL011. Beim Pi 3 und 4 ohne Flusskontrolle, darum mit Unterbrechung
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
static void Unterbrechung (void *)
{
	PeripheralEntry ();
	s_Schloss.Acquire ();
	const u32 n = read32 (REG (MIS));
	write32 (REG (ICR), n);
	while (!(read32 (REG (FR)) & RXLEER))
	{
		const u32 d = read32 (REG (DR));
		if (!(d & ENTGLEIST & ~0x800) && s_nEinHin - s_nEinAb < EIN) s_Ein[s_nEinHin++ % EIN] = d;
	}
	Nachschieben ();
	s_Schloss.Release ();
	PeripheralExit ();
}
static boolean Zero (void) { const TMachineModel m = CMachineInfo::Get ()->GetMachineModel (); return m == MachineModelZeroW || m == MachineModelZero2W; }
boolean Da (void)
{
	switch (CMachineInfo::Get ()->GetMachineModel ())
	{
	case MachineModelZeroW: case MachineModelZero2W: case MachineModel3B: case MachineModel3APlus: case MachineModel3BPlus: case MachineModel4B: case MachineModel400: return TRUE;
	default: return FALSE;
	}
}
static void Tempo (unsigned nBaud)
{
	const unsigned nTakt = CMachineInfo::Get ()->GetClockRate (CLOCK_ID_UART), n = (nTakt * 4 + nBaud / 2) / nBaud;	// in Vierundsechzigsteln
	PeripheralEntry ();
	for (unsigned i = 0; i < 100000 && read32 (REG (FR)) & 1 << 3; i++) {}	// sendet noch
	s_Schloss.Acquire ();
	write32 (REG (CR), 0);
	write32 (REG (IMSC), 0);
	write32 (REG (ICR), 0x7FF);
	write32 (REG (IBRD), n >> 6);
	write32 (REG (FBRD), n & 63);
	write32 (REG (IFLS), 1 << 3);				// melden ab einem Viertel, dann bleibt Luft
	write32 (REG (LCRH), 3 << 5 | 1 << 4);			// 8N1
	write32 (REG (CR), 1 << 9 | 1 << 8 | 1 | (Zero () ? 1 << 15 | 1 << 14 : 0));
	write32 (REG (IMSC), IRX | IRT);
	s_Schloss.Release ();
	PeripheralExit ();
}
static void ChipAn (boolean bAn)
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
	G.nGPIO = EXP_GPIO_BASE, G.nState = bAn;
	if (!T.GetTag (PROPTAG_SET_SET_GPIO_STATE, &G, sizeof G, 8)) CLogger::Get ()->Write (Von, LogWarning, "Der Schalter antwortet nicht");
}
static boolean Strom (bool bAn)
{
	static boolean s_bBereit;
	if (!s_bBereit)
	{
		if (!bAn) return TRUE;
		s_bBereit = TRUE;
		CLogger::Get ()->Write (Von, LogNotice, "Die Leitung gehoert jetzt Bluetooth, das Protokoll steht nur noch auf der Seite");
		CLogger::Get ()->SetNewTarget (new CNullDevice);
		new CGPIOPin (14, GPIOModeInput), new CGPIOPin (15, GPIOModeInputPullUp);
		static const u8 Stift[] = {30, 31, 32, 33};	// CTS, RTS, TXD, RXD
		for (unsigned i = Zero () ? 0 : 2; i < 4; i++) (new CGPIOPin (Stift[i], GPIOModeAlternateFunction3))->SetPullMode (i == 0 || i == 3 ? GPIOPullModeUp : GPIOPullModeOff);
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
	Pause (50);
	Tempo (115200);
	s_nEinAb = s_nEinHin, s_nAusAb = s_nAusHin;
	ChipAn (TRUE);
	Pause (200);
	return TRUE;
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
	const unsigned nHin = s_nEinHin;
	DataMemBarrier ();
	while (n < nMax && s_nEinAb + n != nHin) p[n] = s_Ein[(s_nEinAb + n) % EIN], n++;
	DataMemBarrier ();
	s_nEinAb = s_nEinAb + n;
	return n;
}
static unsigned Schnell (void) { return 921600; }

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
static void Tempo (unsigned nBaud)
{
	const unsigned n = (TAKT / 16 + nBaud / 2) / nBaud;
	for (unsigned i = 0; i < 100000 && !(Rd (LSR) & 0x40); i++) {}
	Wr (IER, 0), Wr (MCR, 0), Wr (FCR, 7);			// Beschäftigt nimmt der von Allwinner das Tempo nicht an, darum erst alles leeren
	for (unsigned i = 0; i < 3 && Rd (LCR) != 0x83; i++) Wr (LCR, 0x83), CTimer::SimpleusDelay (100);
	Wr (0, n & 255), Wr (1, n >> 8);
	Wr (LCR, 3);
	Wr (FCR, 1);
	Wr (MCR, 0x22);						// RTS und CTS macht die Hardware
}
static boolean Strom (bool bAn)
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
	Pause (50);
	Tempo (115200);
	ChipAn (TRUE);
	Pause (200);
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
static unsigned Schnell (void) { return SCHNELL; }

#elif defined TAFFLYN_H616
boolean Da (void) { return TRUE; }
static void Tempo (unsigned) {}
static boolean Strom (bool bAn) { return lx_blau (bAn); }
static bool Schreibe (const uint8_t *p, unsigned n) { return uwe_blau_senden (p, n); }
static unsigned Lies (uint8_t *p, unsigned nMax) { return uwe_blau_lesen (p, nMax); }
static unsigned Schnell (void) { return 0; }

#else
boolean Da (void) { return FALSE; }
static void Tempo (unsigned) {}
static boolean Strom (bool) { return FALSE; }
static bool Schreibe (const uint8_t *, unsigned) { return false; }
static unsigned Lies (uint8_t *, unsigned) { return 0; }
static unsigned Schnell (void) { return 0; }
#endif

// ---------------------------------------------------------------- Nachtrag für den Chip
#define ORT SD "/firmware/"
static CString *s_pOhne;				// so hieße die Datei, die beim Einschalten fehlte
static unsigned Nachtrag (const char *pChip, const uint8_t *&d)
{
	static u8 *s_p;
	static const unsigned MAX = 0x18000;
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
		{"BCM43430A1", "c096ad4a5c3f06ed7d69eba246bf89ada9acba64a5b6f51b1e9c12f99bb1e1a7"},	// Zero W, 3B, Zero 2 W, Banana Pi
		{"BCM43430B0", "338c2c6631131f516bfc7e64ef0872bd0402e1f98ef9d0c900eef0c814d90a25"},	// Zero 2 W, je nach Baujahr
		{"BCM4345C0", "51c45e77ddad91a19e96dc8fb75295b2087c279940df2634b23baf71b6dea42c"},	// 3A+, 3B+, 4, 5
		{"BCM4345C5", "fb9f4ec2df5301bd35f416384e103c012c5983024c49aa72fbbaf90177512caa"},	// manche 4
	};
#if (defined TAFFLYN_NATIV && !defined TAFFLYN_H616) || RASPPI == 1
	*pn = 1;
#elif RASPPI <= 3
	*pn = 3;
#else
	*pn = 2;
#endif
#ifdef TAFFLYN_H616
	*pn = 0;				// seine Dateien nennt aktualisieren.cpp
#endif
	if (!Da ()) *pn = 0;
	return D + (RASPPI >= 4 ? 2 : 0);
}

Bluetoothumwelt Umwelt (void)
{
	return {[] () -> uint32_t { return CTimer::GetClockTicks64 () / 1000; }, Pause, [] (uint8_t *p, unsigned n) { ZufallsBytes (p, n); },
		[] (bool b) -> bool { return Da () && Strom (b); }, Schreibe, Lies, Schnell, Tempo, Nachtrag};
}
}
