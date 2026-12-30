// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
// Die Geräte von Circle, wenn darunter ein Linux-Kern läuft. Alles darüber (Aufgaben, Netzwerk, FAT) ist das unveränderte Circle
#include "system.h"
#ifdef TAFFLYN_H616
#include "../h3/uwe.h"
#endif
#include <circle/types.h>
#ifdef TAFFLYN_NATIV
extern "C" void h3_geweckt (void);
extern "C" void h3_spur (const u32 *);
#endif
#include <SDCard/emmc.h>
#include <circle/actled.h>
#include <circle/bcmpropertytags.h>
#include <circle/bcmrandom.h>
#include <circle/bcmwatchdog.h>
#include <circle/cputhrottle.h>
#include <circle/devicenameservice.h>
#include <circle/exceptionhandler.h>
#include <circle/interrupt.h>
#include <circle/linuxnetz.h>
#include <circle/logger.h>
#include <circle/machineinfo.h>
#include <circle/memory.h>
#include <circle/sched/scheduler.h>
#include <circle/serial.h>
#include <circle/startup.h>
#include <circle/timer.h>
#include <circle/time.h>
#include <circle/util.h>
#include <fatfs/ff.h>
#include <wlan/bcm4343.h>
#include <wlan/hostap/wpa_supplicant/wpasupplicant.h>

// ---------------------------------------------------------------- Speicher
CMemorySystem *CMemorySystem::Get (void) { static CMemorySystem s_M; return &s_M; }
void *CMemorySystem::HeapAllocate (size_t nSize, int) { return lx_neu (nSize); }
void *CMemorySystem::HeapReAllocate (void *p, size_t nSize) { return lx_groesser (p, nSize); }
void CMemorySystem::HeapFree (void *p) { lx_frei (p); }
size_t CMemorySystem::GetHeapFreeSpace (int) const { return (size_t) lx_speicher (1) * 1024; }
size_t CMemorySystem::GetMemSize (void) const { return (size_t) lx_speicher (0) * 1024; }

// ---------------------------------------------------------------- Ende
extern "C" {
char circle_version_string[10] = "51.1.1";
void halt (void) { lx_ende (1); }
void error_halt (unsigned) { lx_ende (1); }
void reboot (void) { lx_ende (0); }
void set_qemu_exit_status (int) {}
void assertion_failed (const char *pExpr, const char *pFile, unsigned nLine)
{
	CString T;
	T.Format ("\nTafflynOS haelt an: %s, %s:%u\n", pExpr, pFile, nLine);
	lx_schreiben ((const char *) T, T.GetLength ());
#ifdef TAFFLYN_NATIV
	h3_spur ((const u32 *) __builtin_frame_address (0));
#endif
	lx_ende (0);
}
#ifndef TAFFLYN_EIGEN
struct TStackInfo __GetCurrentStackNoWeak (void) { return {0, 0}; }
#endif
#ifndef TAFFLYN_NATIV
int char2int (char c) { return (signed char) c; }
#endif
}

CInterruptSystem *CInterruptSystem::s_pThis = 0;
CInterruptSystem::CInterruptSystem (void) { s_pThis = this; }
CInterruptSystem::~CInterruptSystem (void) {}
boolean CInterruptSystem::Initialize (void) { return TRUE; }
CInterruptSystem *CInterruptSystem::Get (void) { return s_pThis; }
CExceptionHandler *CExceptionHandler::s_pThis = 0;
CExceptionHandler::CExceptionHandler (void) { s_pThis = this; }
CExceptionHandler::~CExceptionHandler (void) {}
#if AARCH == 32
void CExceptionHandler::Throw (unsigned) { lx_ende (0); }
#endif
void CExceptionHandler::Throw (unsigned, TAbortFrame *) { lx_ende (0); }

boolean CSerialDevice::Initialize (unsigned) { return TRUE; }
int CSerialDevice::Write (const void *p, size_t n) { lx_schreiben (p, n); return n; }

static CActLED *s_pLED;
CActLED::CActLED (boolean) { s_pLED = this; }
CActLED *CActLED::Get (void) { return s_pLED; }
void CActLED::On (void) { lx_led (1); }
void CActLED::Off (void) { lx_led (0); }
void CActLED::Blink (unsigned n, unsigned nAn, unsigned nAus) { while (n--) On (), CTimer::SimpleMsDelay (nAn), Off (), CTimer::SimpleMsDelay (nAus); }

boolean CBcmRandomNumberGenerator::s_bInitialized = FALSE;
CSpinLock CBcmRandomNumberGenerator::s_SpinLock;
CBcmRandomNumberGenerator::CBcmRandomNumberGenerator (void) {}
CBcmRandomNumberGenerator::~CBcmRandomNumberGenerator (void) {}
u32 CBcmRandomNumberGenerator::GetNumber (void) { u32 n; lx_zufall (&n, sizeof n); return n; }

static CCPUThrottle *s_pTakt;
CCPUThrottle::CCPUThrottle (TCPUSpeed) { s_pTakt = this; }
CCPUThrottle *CCPUThrottle::Get (void) { return s_pTakt; }
unsigned CCPUThrottle::GetTemperature (void) const { return lx_grad () / 1000; }

CBcmWatchdog::CBcmWatchdog (void) {}
CBcmWatchdog::~CBcmWatchdog (void) {}
void CBcmWatchdog::Start (unsigned) { lx_wachhund (16); }	// mehr als 16 s kann der Wächter von Allwinner nicht
void CBcmWatchdog::Restart (unsigned nPartition) { lx_ende (nPartition == PartitionHalt); }

// ---------------------------------------------------------------- Fragen an die Firmware des Pi. Hier antwortet der Kern
CBcmMailBox::CBcmMailBox (unsigned n, boolean b) : m_nChannel (n), m_bEarlyUse (b) {}
CBcmMailBox::~CBcmMailBox (void) {}
CBcmPropertyTags::CBcmPropertyTags (boolean) : m_MailBox (0) {}
CBcmPropertyTags::~CBcmPropertyTags (void) {}
boolean CBcmPropertyTags::GetTag (u32 nTag, void *p, unsigned, unsigned)
{
	TPropertyTagSimple *pE = (TPropertyTagSimple *) p;	// ein Wert
	TPropertyTagClockRate *pZ = (TPropertyTagClockRate *) p;	// zwei Werte
	switch (nTag)
	{
	case PROPTAG_GET_TEMPERATURE:		pZ->nRate = lx_grad (); return TRUE;
	case PROPTAG_GET_CLOCK_RATE:
	case PROPTAG_GET_CLOCK_RATE_MEASURED:	pZ->nRate = lx_takt (0); return TRUE;
	case PROPTAG_GET_MIN_CLOCK_RATE:	pZ->nRate = lx_takt (1); return TRUE;
	case PROPTAG_GET_MAX_CLOCK_RATE:	pZ->nRate = lx_takt (2); return TRUE;
	case PROPTAG_SET_CLOCK_RATE:		return lx_takt_setzen (((TPropertyTagSetClockRate *) p)->nRate);
	case 0x00038064:			// „nur den nächsten Start zur Probe“: Danach sieht das Startprogramm (boot.cmd)
	{
		FIL D;
		return pE->nValue && f_open (&D, "SD:/einmal.txt", FA_WRITE | FA_CREATE_ALWAYS) == FR_OK && f_close (&D) == FR_OK;
	}
	}
	return FALSE;
}

CMachineInfo *CMachineInfo::s_pThis = 0;
CMachineInfo::CMachineInfo (void) { s_pThis = this; }
CMachineInfo::~CMachineInfo (void) {}
CMachineInfo *CMachineInfo::Get (void) { static CMachineInfo s_M; return &s_M; }
const char *CMachineInfo::GetMachineName (void) const
{
	static char t[64];
	if (!t[0] && !lx_modell (t, sizeof t)) strcpy (t, "Linux-Rechner");
	return t;
}
const char *CMachineInfo::GetSoCName (void) const { return lx_chip (); }
TMachineModel CMachineInfo::GetMachineModel (void) const { return MachineModelUnknown; }
unsigned CMachineInfo::GetRAMSize (void) const { const unsigned long n = lx_speicher (0) / 1024; unsigned g = 256; while (g < n) g *= 2; return g; }
u32 CMachineInfo::GetRevisionRaw (void) const { return 0; }

// ---------------------------------------------------------------- SD-Karte
CEMMCDevice::CEMMCDevice (CInterruptSystem *, CTimer *, CActLED *) : m_nOrt (0) {}
boolean CEMMCDevice::Initialize (void) { if (!lx_karte ()) return FALSE; CDeviceNameService::Get ()->AddDevice ("emmc1", this, TRUE); return TRUE; }
int CEMMCDevice::Read (void *p, size_t n) { if (!lx_karte_lesen (m_nOrt, p, n)) return -1; m_nOrt += n; return n; }
int CEMMCDevice::Write (const void *p, size_t n) { if (!lx_karte_schreiben (m_nOrt, p, n)) return -1; m_nOrt += n; return n; }
u64 CEMMCDevice::Seek (u64 n) { return m_nOrt = n; }
u64 CEMMCDevice::GetSize (void) const { return lx_karte_groesse (); }

// ---------------------------------------------------------------- Netz
boolean CLinuxNetz::Initialize (void)
{
	u8 MAC[6];
	if (m_nNr >= 0) return TRUE;
	if ((m_nNr = lx_netz (m_Typ == NetDeviceTypeWLAN, MAC)) < 0) return FALSE;
	m_MAC.Set (MAC);
	AddNetDevice ();
	return TRUE;
}
boolean CLinuxNetz::SendFrame (const void *p, unsigned n) { return lx_netz_senden (m_nNr, p, n); }
boolean CLinuxNetz::ReceiveFrame (void *p, unsigned *pLaenge) { return (*pLaenge = lx_netz_lesen (m_nNr, p, FRAME_BUFFER_SIZE)) > 0; }
boolean CLinuxNetz::IsLinkUp (void) { return m_nNr >= 0 && lx_netz_verbunden (m_nNr); }

#ifdef TAFFLYN_LXFUNK	// sonst treibt Circle den Funkchip selbst
boolean CBcm4343Device::Initialize (void) { return CLinuxNetz::Initialize (); }
boolean CBcm4343Device::Control (const char *pFormat, ...)
{
	va_list V;
	va_start (V, pFormat);
	CString T;
	T.FormatV (pFormat, V);
	va_end (V);
	return !strncmp (T, "country ", 8) && lx_wlan_start ((const char *) T + 8);
}
boolean CBcm4343Device::CreateOpenNet (const char *pName, int nKanal, bool) { return lx_wlan_offen (pName, nKanal); }
#ifdef TAFFLYN_H616
boolean CBcm4343Device::JoinOpenNet (const char *pName) { return uwe_gast (pName, [] (unsigned n) { CScheduler::Get ()->MsSleep (n); }); }
const CMACAddress *CBcm4343Device::GetBSSID (void)
{
	static CMACAddress A;
	u8 MAC[6];
	uwe_router (MAC);
	A.Set (MAC);
	return &A;
}
#endif
boolean CWPASupplicant::Initialize (void)
{
	static char t[4096];
	FIL D;
	UINT n = 0;
	if (f_open (&D, m_ConfigFile, FA_READ) != FR_OK) return FALSE;
	f_read (&D, t, sizeof t - 1, &n);
	f_close (&D);
	t[n] = 0;
	return lx_wlan_heim (t);
}
boolean CWPASupplicant::IsConnected (void) { return lx_wlan_verbunden (); }
int TafflynEmpfang (void) { return lx_wlan_empfang (); }
#endif

// ---------------------------------------------------------------- Zeit. Wecker laufen zwischen den Aufgaben ab, nicht mittendrin
CTimer *CTimer::s_pThis = 0;
static struct TWecker { TKernelTimerHandler *p; void *a, *b; unsigned nWann, nNr; } s_Wecker[1024];	// jede Verbindung hat bis zu fünf
static unsigned s_nWecker, s_nNr;	// so viele Plätze sind höchstens belegt
static u64 s_nUhr;		// Sekunden seit 1970 beim Start, 0 = nicht gestellt
static int s_nZone;		// Minuten
static TUpdateTimeHandler *s_pStellen;

CTimer::CTimer (CInterruptSystem *) { s_pThis = this; }
CTimer::~CTimer (void) {}
boolean CTimer::Initialize (void) { return TRUE; }
CTimer *CTimer::Get (void) { return s_pThis; }
unsigned CTimer::GetClockTicks (void) { return (unsigned) lx_us (); }
u64 CTimer::GetClockTicks64 (void) { return lx_us (); }
unsigned CTimer::GetTicks (void) const { return (unsigned) (lx_us () / (1000000 / HZ)); }
unsigned CTimer::GetUptime (void) const { return (unsigned) (lx_us () / 1000000); }
boolean CTimer::SetTimeZone (int n) { s_nZone = n; return TRUE; }
int CTimer::GetTimeZone (void) const { return s_nZone; }
boolean CTimer::SetTime (unsigned n, boolean bLocal)
{
	if (bLocal) n -= s_nZone * 60;
	if (s_pStellen && !(*s_pStellen) (n, GetUniversalTime ())) return FALSE;
	s_nUhr = n - GetUptime ();
	return TRUE;
}
unsigned CTimer::GetUniversalTime (void) const { return (unsigned) (s_nUhr + GetUptime ()); }
unsigned CTimer::GetTime (void) const { return GetUniversalTime () + (s_nUhr ? s_nZone * 60 : 0); }
boolean CTimer::GetUptime (unsigned *pS, unsigned *pUs) { const u64 t = lx_us (); *pS = t / 1000000, *pUs = t % 1000000; return TRUE; }
boolean CTimer::GetUniversalTime (unsigned *pS, unsigned *pUs) { GetUptime (pS, pUs); *pS += (unsigned) s_nUhr; return TRUE; }
boolean CTimer::GetLocalTime (unsigned *pS, unsigned *pUs) { GetUniversalTime (pS, pUs); if (s_nUhr) *pS += s_nZone * 60; return TRUE; }
CString *CTimer::GetTimeString (void)
{
	unsigned s, us;
	GetLocalTime (&s, &us);
	CString *p = new CString;
	CTime T;
	T.Set (s);
	if (s_nUhr) p->Format ("%02u.%02u. %02u:%02u:%02u.%02u", T.GetMonthDay (), T.GetMonth (), T.GetHours (), T.GetMinutes (), T.GetSeconds (), us / 10000);
	else p->Format ("%02u:%02u:%02u.%02u", s / 3600, s / 60 % 60, s % 60, us / 10000);
	return p;
}
void CTimer::SimpleMsDelay (unsigned n) { lx_schlaf (n * 1000); }
void CTimer::SimpleusDelay (unsigned n) { lx_schlaf (n); }
void DelayLoop (unsigned) {}
void CTimer::RegisterUpdateTimeHandler (TUpdateTimeHandler *p) { s_pStellen = p; }
void CTimer::RegisterPeriodicHandler (TPeriodicTimerHandler *) {}
TKernelTimerHandle CTimer::StartKernelTimer (unsigned nDelay, TKernelTimerHandler *p, void *a, void *b)
{
	unsigned i = 0;
	while (i < s_nWecker && s_Wecker[i].p) i++;
	assert (i < 1024);
	if (i == s_nWecker) s_nWecker++;
	s_nNr = (s_nNr + 1) & 0xFFFFF;
	s_Wecker[i] = {p, a, b, GetTicks () + nDelay, s_nNr};
	return (TKernelTimerHandle) ((s_nNr << 10 | i) + 1);
}
void CTimer::CancelKernelTimer (TKernelTimerHandle h)
{
	const unsigned n = (unsigned) h - 1;
	TWecker &W = s_Wecker[n & 1023];
	if (h && W.nNr == n >> 10) W.p = 0;			// sonst ist er längst abgelaufen und der Platz gehört einem anderen
}
static const unsigned s_nTage[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
int CTimer::IsLeapYear (unsigned n) { return (n % 4 == 0 && n % 100) || n % 400 == 0; }
unsigned CTimer::GetDaysOfMonth (unsigned nMonat, unsigned nJahr) { return s_nTage[nMonat] + (nMonat == 1 && IsLeapYear (nJahr) ? 1 : 0); }

// ---------------------------------------------------------------- Ruhe. Der Verteiler von Circle ruft dies, sooft niemand rechnen will.
// Bis zum nächsten Paket oder bis jemand geweckt werden will, schläft der Prozessor
void TafflynRuhe (unsigned nHoechstens)				// Mikrosekunden
{
	const unsigned t = CTimer::Get ()->GetTicks ();
	for (unsigned i = 0; i < s_nWecker; i++)
	{
		const TWecker W = s_Wecker[i];
		if (!W.p || (int) (W.nWann - t) > 0) continue;
		s_Wecker[i].p = 0;
		(*W.p) ((TKernelTimerHandle) ((W.nNr << 10 | i) + 1), W.a, W.b);
	}
	while (s_nWecker && !s_Wecker[s_nWecker - 1].p) s_nWecker--;
	if (nHoechstens) lx_warten (nHoechstens);
#ifndef TAFFLYN_LXFUNK
	h3_geweckt ();
#endif
}
