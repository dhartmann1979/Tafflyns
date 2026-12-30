// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
#include "takt.h"
#include "einstellung.h"
#include "kabelleitung.h"
#include "monitor.h"
#include "zustand.h"
#include <circle/bcmpropertytags.h>
#include <circle/gpiopin.h>
#include <circle/machineinfo.h>
#include <circle/netdevice.h>
#include <circle/pwmoutput.h>
#include <circle/logger.h>
#include <circle/sched/scheduler.h>
#include <circle/util.h>

namespace takt
{
static unsigned s_nKleinster, s_nGroesster, s_nJetzt, s_nDeckel;	// MHz
static boolean s_bHeiss;

static unsigned Frage (u32 nMarke, u32 nUhr)
{
	CBcmPropertyTags Tags;
	TPropertyTagClockRate T;
	T.nClockId = nUhr, T.nRate = 0;
	return Tags.GetTag (nMarke, &T, sizeof T, 4) ? T.nRate : 0;
}
static boolean Stelle (unsigned nMHz)
{
	if (nMHz == s_nJetzt) return TRUE;
	CBcmPropertyTags Tags;
	TPropertyTagSetClockRate T;
	T.nClockId = CLOCK_ID_ARM, T.nRate = nMHz * 1000000, T.nSkipSettingTurbo = SKIP_SETTING_TURBO;
	if (!Tags.GetTag (PROPTAG_SET_CLOCK_RATE, &T, sizeof T, 12)) return FALSE;
#ifdef TAFFLYN_LINUX
	s_nJetzt = Frage (PROPTAG_GET_CLOCK_RATE_MEASURED, CLOCK_ID_ARM) / 1000000;	// Allwinner kennt feste Stufen: Die nächste Last gilt für den echten Takt
	if (s_nJetzt) return TRUE;
#endif
	s_nJetzt = nMHz;
	kabelleitung::Takt ();		// sein Tempo hängt am Pi bis 4 an einem Takt, den die Firmware mit verstellt
	return TRUE;
}
static void Grenzen (unsigned *pVon, unsigned *pBis)
{
	*pVon = einstellung::TaktVon (), *pBis = einstellung::TaktBis ();
	if (!*pBis || *pBis > s_nGroesster) *pBis = s_nGroesster;
	if (*pVon < s_nKleinster) *pVon = s_nKleinster;
	if (*pBis < *pVon) *pBis = *pVon > s_nGroesster ? s_nGroesster : *pVon;
	if (*pVon > *pBis) *pVon = *pBis;
}
static void Los (void);
void Starten (void)
{
	s_nKleinster = Frage (PROPTAG_GET_MIN_CLOCK_RATE, CLOCK_ID_ARM) / 1000000;
	s_nGroesster = Frage (PROPTAG_GET_MAX_CLOCK_RATE, CLOCK_ID_ARM) / 1000000;
#ifdef TAFFLYN_EMULATOR
	s_nKleinster = 600, s_nGroesster = 1500;
#endif
	if (s_nGroesster < s_nKleinster) s_nGroesster = s_nKleinster;
	CLogger::Get ()->Write ("takt", LogNotice, "Prozessor kann %u bis %u MHz", s_nKleinster, s_nGroesster);
	if (s_nGroesster > s_nKleinster && s_nKleinster) Los ();
}
// Der Lüfter am eigenen Anschluss des Pi 5 (GPIO 45, umgekehrt), Stufen und Werte wie im Gerätebaum von Raspberry Pi
#if RASPPI >= 5 && !defined TAFFLYN_LINUX && !defined TAFFLYN_EMULATOR
static void Luefter (unsigned nGrad)
{
	static const struct { unsigned nAb, nWert; } S[] = {{0, 0}, {500, 75}, {600, 125}, {675, 175}, {750, 250}};
	static const unsigned BEREICH = 2078;			// 50 MHz durch 2078 = 24 kHz, hört niemand
	static CPWMOutput *s_p;
	static unsigned s_n;
	if (!s_p)
	{
		s_p = new CPWMOutput (GPIOClockSourceXOscillator, 1, BEREICH, TRUE, TRUE, 1);
		if (!s_p->Start ()) return;
		new CGPIOPin (45, GPIOModeAlternateFunction0);
	}
	unsigned n = s_n;
	while (n < 4 && nGrad >= S[n + 1].nAb) n++;
	while (n && nGrad + 50 < S[n].nAb) n--;			// erst fünf Grad darunter wieder leiser
	if (n != s_n) s_p->Write (PWM_CHANNEL4, BEREICH * S[s_n = n].nWert / 255);
}
#else
static inline void Luefter (unsigned) {}
#endif

// Wärme und Strom geben den Deckel vor. Er wandert in kleinen Schritten dorthin, wo der Pi gerade noch nicht zu warm wird:
// So bleibt bei langer Arbeit so viel Leistung wie möglich, statt zwischen ganz schnell und ganz langsam zu springen.
// Erst ab 80 Grad bremst die Firmware des Pi selbst, so weit kommt es nicht
void Deckeln (unsigned nGrad, boolean bWenigStrom)
{
	Luefter (nGrad);
	if (s_nGroesster <= s_nKleinster || !s_nKleinster) return;
	unsigned nVon, nBis;
	Grenzen (&nVon, &nBis);
	unsigned d = s_nDeckel ? s_nDeckel : nBis;
	const auto Runter = [&] (unsigned n) { d = d > s_nKleinster + n ? d - n : s_nKleinster; };
	if (nGrad >= 790) Runter (300);
	else if (nGrad >= 755) Runter (100);
	else if (bWenigStrom) { if (d > 1000) Runter (100); }	// das Netzteil ist zu schwach: lieber langsamer als ein Absturz
	else if (nGrad < 730) d += 100;
	s_bHeiss = nGrad >= 730 && d < nBis;
	s_nDeckel = d > nBis ? nBis : d;
}

// Alle 40 ms: Wie viel war zu tun, und welcher Takt reicht dafür? Hinauf geht es sofort, hinunter erst nach kurzer Ruhe
class CTaktgeber : public CTask
{
public:
	CTaktgeber (void) { SetName ("takt"); }
	void Run (void) override
	{
		u64 nArbeit = 0, nZeit = 0;
		CMonitor::Arbeit (&nArbeit, &nZeit);
		unsigned nRuhig = 0, nHoechst = 0;
		while (1)
		{
			CScheduler::Get ()->MsSleep (40);
			u64 a, z;
			CMonitor::Arbeit (&a, &z);
			const unsigned nLast = z > nZeit ? (a - nArbeit) * 1000 / (z - nZeit) : 0;
			nArbeit = a, nZeit = z;
			unsigned nVon, nBis;
			Grenzen (&nVon, &nBis);
			if (s_nDeckel && nBis > s_nDeckel) nBis = s_nDeckel;
			if (nVon > nBis) nVon = nBis;
			if (!s_nJetzt) { Stelle (nBis); continue; }
			// Ziel sind 60 % Auslastung, dann bleibt Luft für das Nächste. Ab 75 % weiß niemand, wie viel noch kommt: ganz hinauf
			unsigned nZiel = nLast >= 750 ? nBis : (s_nJetzt * nLast / 600 + 99) / 100 * 100;
			if (nZiel < nVon) nZiel = nVon;
			if (nZiel > nBis) nZiel = nBis;
			if (nZiel >= s_nJetzt || s_nJetzt > nBis) { Stelle (nZiel > nBis ? nBis : nZiel), nRuhig = nHoechst = 0; continue; }
			// Weniger zu tun: 400 ms abwarten und dann auf das, was in dieser Zeit höchstens gebraucht wurde
			if (nZiel > nHoechst) nHoechst = nZiel;
			if (++nRuhig < 10) continue;
			Stelle (nHoechst), nRuhig = nHoechst = 0;
		}
	}
};
static void Los (void) { new CTaktgeber; }
const char *Setzen (unsigned nVon, unsigned nBis)
{
	if (s_nGroesster <= s_nKleinster) return "Dieser Raspberry Pi hat nur einen festen Takt.";
	if (nVon > nBis || nVon < s_nKleinster || nBis > s_nGroesster) return "So weit geht dieser Raspberry Pi nicht.";
	return einstellung::SetzeTakt (nVon == s_nKleinster ? 0 : nVon, nBis == s_nGroesster ? 0 : nBis);
}
void Json (CString *pZiel)
{
	unsigned nVon = 0, nBis = 0;
	Grenzen (&nVon, &nBis);
	const CMachineInfo *M = CMachineInfo::Get ();
	CString T, Mac;
	if (CNetDevice *pN = CNetDevice::GetNetDevice (g_Zustand.bKabel ? NetDeviceTypeEthernet : NetDeviceTypeWLAN)) pN->GetMACAddress ()->Format (&Mac);
	CBcmPropertyTags Tags;
	TPropertyTagSimple F;
	F.nValue = 0;
	Tags.GetTag (PROPTAG_GET_FIRMWARE_REVISION, &F, sizeof F);
	T.Format ("{\"modell\":\"%s\",\"chip\":\"%s\",\"bit\":%u,\"ram\":%u,\"platine\":\"%x\",\"mac\":\"%s\",\"firmware\":%u,\"kann\":[%u,%u],\"takt\":[%u,%u],\"jetzt\":%u,\"deckel\":%u,\"warm\":%s}",
		  M->GetMachineName (), M->GetSoCName (), (unsigned) AARCH, M->GetRAMSize (), M->GetRevisionRaw (), (const char *) Mac, F.nValue, s_nKleinster, s_nGroesster, nVon, nBis, s_nJetzt, s_nDeckel ? s_nDeckel : nBis, s_bHeiss ? "true" : "false");
	pZiel->Append (T);
}
}
