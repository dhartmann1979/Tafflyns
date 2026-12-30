// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
// Register nach „BCM2835 ARM Peripherals“ samt Errata und den Gerätebäumen von Linux. NICHT am Gerät geprüft
#include "kabelleitung.h"
#include <circle/logger.h>
#include <circle/sched/scheduler.h>
#include <circle/timer.h>
#include <circle/util.h>
#if defined TAFFLYN_NATIV
	#include "h3/h3.h"
#elif !defined TAFFLYN_LINUX && (!defined TAFFLYN_EMULATOR || defined TAFFLYN_KABELPROBE)
	#define TAFFLYN_PI
	#include <circle/bcm2835.h>
	#include <circle/bcm2835int.h>
	#include <circle/bcmpropertytags.h>
	#include <circle/gpiopin.h>
	#include <circle/interrupt.h>
	#include <circle/memio.h>
	#include <circle/serial.h>
	#include <circle/spinlock.h>
	#include <circle/synchronize.h>
#endif

namespace kabelleitung
{
static boolean s_bOffen;
boolean Offen (void) { return s_bOffen; }
static boolean s_bOhneProtokoll;		// dann dürfen die Stifte nie wieder an den großen Anschluss, sonst hört Bluetooth dort mit
boolean OhneProtokoll (void) { s_bOhneProtokoll = TRUE; return !s_bOffen; }
static void Pause (unsigned n) { CScheduler::Get ()->MsSleep (n); }

#ifdef TAFFLYN_PI
static const unsigned EIN = 16384;		// Zweierpotenz, 180 ms bei 921600 Baud
static u8 s_Ein[EIN];
static volatile unsigned s_nHin, s_nAb;
static inline void Dazu (u8 b) { if (s_nHin - s_nAb < EIN) s_Ein[s_nHin % EIN] = b, s_nHin = s_nHin + 1; }

static CGPIOPin *s_pReset, *s_pBoot;
static void Ziehe (CGPIOPin *p, boolean bUnten)
{
	if (bUnten) p->SetMode (GPIOModeOutput), p->Write (LOW);
	else p->SetMode (GPIOModeInput);
}
void Halte (boolean bReset, boolean bBoot)
{
	if (!s_pReset) s_pReset = new CGPIOPin (23, GPIOModeInput), s_pBoot = new CGPIOPin (24, GPIOModeInput);
	Ziehe (s_pBoot, bBoot), Ziehe (s_pReset, bReset);
}
boolean Angesteckt (void)
{
#ifdef TAFFLYN_KABELPROBE
	return TRUE;				// QEMU kennt keine Pegel
#endif
	static CGPIOPin *s_p;
	if (!s_p) s_p = new CGPIOPin (15, GPIOModeInputPullDown);
	else s_p->SetMode (GPIOModeInputPullDown);
	Pause (5);
	unsigned n = 0;				// Senden darf sie dabei, dann fehlen einzelne
	for (unsigned i = 0; i < 40; i++) n += s_p->Read () == HIGH, CTimer::SimpleusDelay (50);
	if (n > 10) return TRUE;
#if RASPPI <= 4
	if (!s_bOhneProtokoll) s_p->SetMode (GPIOModeAlternateFunction0);		// zurück an das Protokoll
	s_p->SetPullMode (GPIOPullModeUp);
#endif
	return FALSE;
}

#if RASPPI <= 4
#if RASPPI == 4
#define ARM_IRQ_AUX GIC_SPI (93)		// Circle nennt ihn für den Pi 4 nicht, bcm2711.dtsi schon (uart1)
#endif
enum { AN = 0x04, IO = 0x40, IER = 0x44, IIR = 0x48, LCR = 0x4C, MCR = 0x50, LSR = 0x54, CNTL = 0x60, BAUD = 0x68 };
#define REG(n) (ARM_AUX_BASE + (n))
static const unsigned AUS = 4096;
static u8 s_Aus[AUS];
static volatile unsigned s_nAusHin, s_nAusAb;
static CSpinLock s_Schloss (IRQ_LEVEL);
static CGPIOPin *s_pTX, *s_pRX;
static unsigned s_nBaud, s_nTeiler;

boolean Da (void) { return TRUE; }
unsigned Hoechstens (void) { return 921600; }	// 8 Byte Fach ohne Flusskontrolle, das sind 87 µs für die Unterbrechung
static void Schieben (void)
{
	while (s_nAusAb != s_nAusHin && read32 (REG (LSR)) & 1 << 5) write32 (REG (IO), s_Aus[s_nAusAb % AUS]), s_nAusAb = s_nAusAb + 1;
	write32 (REG (IER), 0xC | 1 | (s_nAusAb != s_nAusHin ? 2 : 0));	// 0xC steht nicht im Heft, ohne kommt keine Unterbrechung (Errata)
}
static void Unterbrechung (void *)
{
	PeripheralEntry ();
	s_Schloss.Acquire ();
	while (read32 (REG (LSR)) & 1) Dazu (read32 (REG (IO)));
	Schieben ();
	s_Schloss.Release ();
	PeripheralExit ();
}
static unsigned Kern (void)
{
	CBcmPropertyTags T;
	TPropertyTagClockRate C;
	C.nClockId = CLOCK_ID_CORE, C.nRate = 0;
	return T.GetTag (PROPTAG_GET_CLOCK_RATE, &C, sizeof C, 4) && C.nRate ? C.nRate : 250000000;
}
static void Stelle (void)
{
	const unsigned n = (Kern () / 8 + s_nBaud / 2) / s_nBaud;
	if (n == s_nTeiler) return;
	s_nTeiler = n;
	PeripheralEntry ();
	write32 (REG (BAUD), n - 1);
	PeripheralExit ();
}
void Takt (void) { if (s_bOffen) Stelle (); }
void Tempo (unsigned nBaud) { Leer (), s_nBaud = nBaud, Stelle (); }
boolean Oeffnen (void)
{
	if (s_bOffen) return TRUE;
	s_nBaud = 115200, s_nTeiler = 0;
	PeripheralEntry ();
	write32 (REG (AN), read32 (REG (AN)) | 1);
	write32 (REG (IER), 0), write32 (REG (CNTL), 0);
	write32 (REG (LCR), 3), write32 (REG (MCR), 0);	// 8 Bit, auch das steht falsch im Heft
	write32 (REG (IIR), 0xC6);			// Fächer leeren
	PeripheralExit ();
	Stelle ();
	if (!s_pTX) s_pTX = new CGPIOPin (14, GPIOModeInput), s_pRX = new CGPIOPin (15, GPIOModeInput), CInterruptSystem::Get ()->ConnectIRQ (ARM_IRQ_AUX, Unterbrechung, 0);
	s_pTX->SetMode (GPIOModeAlternateFunction5), s_pTX->SetPullMode (GPIOPullModeOff);
	s_pRX->SetMode (GPIOModeAlternateFunction5), s_pRX->SetPullMode (GPIOPullModeUp);
	s_nAb = s_nHin, s_nAusAb = s_nAusHin;
	PeripheralEntry ();
	write32 (REG (CNTL), 3), write32 (REG (IER), 0xD);
	PeripheralExit ();
	return s_bOffen = TRUE;
}
void Schliessen (void)
{
	if (!s_bOffen) return;
	s_bOffen = FALSE;
	PeripheralEntry ();
	write32 (REG (IER), 0), write32 (REG (CNTL), 0);
	PeripheralExit ();
	const TGPIOMode Art = s_bOhneProtokoll ? GPIOModeInput : GPIOModeAlternateFunction0;	// das Protokoll darf wieder
	s_pTX->SetMode (Art), s_pRX->SetMode (Art);
}
void Schreibe (const u8 *p, unsigned n)
{
	while (n && s_bOffen)
	{
		PeripheralEntry ();
		s_Schloss.Acquire ();
		for (; n && s_nAusHin - s_nAusAb < AUS; n--) s_Aus[s_nAusHin % AUS] = *p++, s_nAusHin = s_nAusHin + 1;
		Schieben ();
		s_Schloss.Release ();
		PeripheralExit ();
		if (n) Pause (2);
	}
}
void Leer (void)
{
	for (unsigned i = 0; i < 500 && s_nAusHin != s_nAusAb; i++) Pause (1);
	PeripheralEntry ();
	for (unsigned i = 0; i < 2000 && !(read32 (REG (LSR)) & 1 << 6); i++) CTimer::SimpleusDelay (1);
	PeripheralExit ();
	s_nAb = s_nHin;
}
#else
// Pi 5: Den Treiber hat Circle, sein Puffer ist uns nur zu klein
static CSerialDevice *s_p;
static unsigned s_nBaud;
boolean Da (void) { return TRUE; }
unsigned Hoechstens (void) { return 1500000; }
void Takt (void) {}
static boolean Neu (void)
{
	delete s_p;
	s_p = new CSerialDevice (CInterruptSystem::Get (), FALSE, 0);
	if (!s_p->Initialize (s_nBaud)) { delete s_p; s_p = 0; return FALSE; }
	s_p->SetOptions (0);			// sonst wird aus jedem Zeilenende zwei Byte
	s_p->RegisterCharReceivedHandler ([] (u8 b, int nStand, void *) { if (nStand >= 0) Dazu (b); }, 0);
	return TRUE;
}
void Tempo (unsigned nBaud) { if (nBaud == s_nBaud && s_p) return; Leer (), s_nBaud = nBaud; if (!Neu ()) s_bOffen = FALSE; }
boolean Oeffnen (void) { if (s_bOffen) return TRUE; s_nBaud = 115200, s_nAb = s_nHin; return s_bOffen = Neu (); }
void Schliessen (void) { delete s_p; s_p = 0; s_bOffen = FALSE; }
void Schreibe (const u8 *p, unsigned n)
{
	while (n && s_p)
	{
		const int k = s_p->Write (p, n);
		if (k > 0) p += k, n -= k;
		if (n) Pause (2);
	}
}
void Leer (void)
{
	for (unsigned i = 0; s_p && i < 500 && s_p->IsTransmitting (); i++) Pause (1);
	s_nAb = s_nHin;
}
#endif
unsigned Lies (u8 *p, unsigned nMax)
{
	unsigned n = 0;
	const unsigned nHin = s_nHin;
	DataMemBarrier ();
	while (n < nMax && s_nAb + n != nHin) p[n] = s_Ein[(s_nAb + n) % EIN], n++;
	DataMemBarrier ();
	s_nAb = s_nAb + n;
	return n;
}

#elif defined TAFFLYN_NATIV
// Die Unterbrechung füllt und leert die Puffer in h3/system.c
boolean Da (void) { return TRUE; }
unsigned Hoechstens (void) { return 1500000; }	// 24 MHz durch 16, das geht genau auf
void Takt (void) {}
#ifdef TAFFLYN_H616
enum { TX = 2, RX = 3, ANSCHLUSS = 7, ART = 2, RESET = 15, BOOT = 14 };		// PH2, PH3, PC15, PC14
static void Ziehe (int nr, boolean bUnten) { h3_stift_setze (PIO, 2, nr, 0), h3_stift (PIO, 2, nr, bUnten ? 1 : 0, 0); }
void Halte (boolean bReset, boolean bBoot) { Ziehe (BOOT, bBoot), Ziehe (RESET, bReset); }
#else
enum { TX = 13, RX = 14, ANSCHLUSS = 0, ART = 3 };				// PA13, PA14, dazu PA15 RESET und PC4 BOOT
static void Ziehe (int port, int nr, boolean bUnten) { h3_stift_setze (PIO, port, nr, 0), h3_stift (PIO, port, nr, bUnten ? 1 : 0, 0); }
void Halte (boolean bReset, boolean bBoot) { Ziehe (2, 4, bBoot), Ziehe (0, 15, bReset); }
#endif
boolean Angesteckt (void)
{
	h3_stift (PIO, ANSCHLUSS, RX, 0, 2);
	Pause (5);
	unsigned n = 0;
	for (unsigned i = 0; i < 40; i++) n += R32 (PIO + 0x24 * ANSCHLUSS + 0x10) >> RX & 1, h3_warte (50);
	h3_stift (PIO, ANSCHLUSS, RX, 0, 0);
	return n > 10;
}
boolean Oeffnen (void)
{
	if (s_bOffen) return TRUE;
	h3_kabel_an ();
	h3_kabel_tempo (115200);
	h3_stift (PIO, ANSCHLUSS, TX, ART, 0), h3_stift (PIO, ANSCHLUSS, RX, ART, 1);
	return s_bOffen = TRUE;
}
void Schliessen (void)
{
	if (!s_bOffen) return;
	s_bOffen = FALSE;
	h3_stift (PIO, ANSCHLUSS, TX, 0, 0), h3_stift (PIO, ANSCHLUSS, RX, 0, 0);
	h3_kabel_aus ();
}
void Tempo (unsigned nBaud) { Leer (), h3_kabel_tempo (nBaud); }
unsigned Lies (u8 *p, unsigned nMax) { return h3_kabel_lesen (p, nMax); }
void Schreibe (const u8 *p, unsigned n)
{
	while (n && s_bOffen)
	{
		const unsigned k = h3_kabel_senden (p, n);
		p += k, n -= k;
		if (n) Pause (2);
	}
}
void Leer (void)
{
	for (unsigned i = 0; i < 500 && h3_kabel_sendet (); i++) Pause (1);
	u8 t[64];
	while (h3_kabel_lesen (t, sizeof t)) {}
}

#else
boolean Da (void) { return FALSE; }
boolean Angesteckt (void) { return FALSE; }
boolean Oeffnen (void) { return FALSE; }
void Schliessen (void) {}
void Tempo (unsigned) {}
unsigned Hoechstens (void) { return 115200; }
unsigned Lies (u8 *, unsigned) { return 0; }
void Schreibe (const u8 *, unsigned) { Pause (0); }
void Leer (void) {}
void Halte (boolean, boolean) {}
void Takt (void) {}
#endif
}
