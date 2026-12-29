// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
#include "monitor.h"
#include "bruecke.h"
#include "kernel.h"
#include "zustand.h"
#include "takt.h"
#include <circle/bcmpropertytags.h>
#include <circle/machineinfo.h>
#include <circle/memory.h>
#include <circle/sched/scheduler.h>
#include <circle/timer.h>
#include <circle/interrupt.h>
#include <circle/usertimer.h>
#include <circle/util.h>

// Diese drei stehen in circle.patch
extern void (*g_pTafflynTakt) (CTask *pTask, boolean bBeginnt);
extern volatile unsigned g_nTafflynRein, g_nTafflynRaus;
#ifndef TAFFLYN_EMULATOR
int TafflynEmpfang (void);
#endif

CMonitor *CMonitor::s_pIch = 0;
// Was beim Start frei war, noch bevor jemand etwas belegt. Auf dem Pi 4 sind das höchstens 3 GB: Das letzte Gigabyte erreichen die
// Geräte des Pi nicht, Circle lässt es liegen. Früher stand es hier als belegt
static const u32 s_nSpeicher = CMemorySystem::Get ()->GetHeapFreeSpace (HEAP_ANY) / 1024;

unsigned CMonitor::Speicher (void) const { return m_nWerte && s_nSpeicher ? 100 - (u64) m_pWert[(m_nWerte - 1) % Platz].nFrei * 100 / s_nSpeicher : 0; }

// ---------------------------------------------------------------- Wer rechnet wie lange?
// Alle Aufgaben teilen sich einen Kern und geben ihn freiwillig ab. Gemessen wird jedes Mal dazwischen, darum hier nur das Nötigste
struct TAnteil { CTask *p; u64 nZeit; char Name[20]; };
static TAnteil s_Anteil[64];
static u64 s_nSeit, s_nPause, s_nArbeit;
static unsigned s_nBytes;
static boolean s_bRuhe;
static u64 s_nVerkehr;		// zuletzt kam oder ging etwas über das Netz
static boolean s_bAndere;	// seit dem letzten Mal „net“ war noch jemand dran

#if AARCH == 64 && !defined TAFFLYN_LINUX
static inline u64 Uhr (void) { u64 t; asm volatile ("mrs %0, cntpct_el0" : "=r" (t)); return t; }
static u64 Frequenz (void) { u64 f; asm volatile ("mrs %0, cntfrq_el0" : "=r" (f)); return f; }
// Die Uhr des Prozessors weckt ihn regelmäßig (Event Stream): jedes Mal, wenn Bit n seines Zählers auf 1 springt
// Kommt gerade etwas an, alle 70 bis 140 Mikrosekunden, in Ruhe nur alle 280 bis 560: Jedes Wecken kostet Strom
static void Weckruf (boolean bRuhe)
{
	unsigned n = bRuhe ? 2 : 0;
	while (Frequenz () >> (n + 1) > (bRuhe ? 3500u : 14000u)) n++;
	u64 c;
	asm volatile ("mrs %0, cntkctl_el1" : "=r" (c));
	c = (c & ~(u64) 0xFC) | n << 4 | 1 << 2;
	asm volatile ("msr cntkctl_el1, %0\n isb" : : "r" (c));
}
static inline void Doesen (void) { asm volatile ("wfe"); }
#else
static inline u64 Uhr (void) { return CTimer::GetClockTicks64 (); }
static u64 Frequenz (void) { return CLOCKHZ; }
#if RASPPI == 1
// Der Prozessor des Pi Zero W kennt keine solchen Weckrufe. Er schläft bis zur nächsten Unterbrechung, dafür sorgt ein eigener Wecker
static CUserTimer *s_pWecker = 0;
static void Geweckt (CUserTimer *, void *) {}
static void Weckruf (boolean)
{
	if (s_pWecker) return;
	CUserTimer *p = new CUserTimer (CInterruptSystem::Get (), Geweckt, 0);
	if (p->Initialize ()) s_pWecker = p; else delete p;
}
static inline void Doesen (void)
{
	if (!s_pWecker) return;
	s_pWecker->Start (400);
	asm volatile ("mcr p15, 0, %0, c7, c10, 4\n mcr p15, 0, %0, c7, c0, 4" : : "r" (0));
}
#else
static void Weckruf (boolean) {}
static inline void Doesen (void) {}
#endif
#endif

static void Takt (CTask *pTask, boolean bBeginnt)
{
	const u64 t = Uhr (), d = t > s_nSeit ? t - s_nSeit : 0;
	s_nSeit = t;
	const unsigned nBytes = g_nTafflynRein + g_nTafflynRaus;
	if (bBeginnt) { s_nPause += d; s_nBytes = nBytes; return; }	// niemand hatte etwas zu tun
	TAnteil *a = &s_Anteil[((uintptr) pTask >> 5) & 63];
	for (unsigned i = 0; a->p && a->p != pTask && i < 64; i++) a = a == &s_Anteil[63] ? s_Anteil : a + 1;
	if (a->p != pTask)
	{
		if (a->p) return;
		a->p = pTask;
		strncpy (a->Name, pTask->GetName (), sizeof a->Name - 1);
	}
	// Das Netz fragt ohne Pause nach neuen Paketen. War keins da, ist das Warten und keine Arbeit
	const boolean bNetz = a->Name[0] == 'n' && !strcmp (a->Name, "net");
	if (nBytes == s_nBytes && bNetz) s_nPause += d;
	else a->nZeit += d, s_nArbeit += d;
	if (!bNetz) { s_bAndere = TRUE; return; }
	// Niemand hat etwas zu tun: Der Kern schläft bis zum nächsten Weckruf, höchstens etwa eine Zehntel Millisekunde
	if (nBytes != s_nBytes) s_nVerkehr = t;
	const boolean bRuhe = t - s_nVerkehr > Frequenz () / 4;
	if (bRuhe != s_bRuhe) Weckruf (s_bRuhe = bRuhe);
	if (nBytes == s_nBytes && !s_bAndere) Doesen ();
	s_bAndere = FALSE;
}

// ---------------------------------------------------------------- Messen
static u32 Marke (u32 nTag, u32 nWert, u32 nZweiter = 0)	// fragt die Firmware des Pi. 0 = kennt sie nicht
{
	CBcmPropertyTags Tags;
	TPropertyTagClockRate T;			// zwei Werte: Nummer hinein, Antwort im zweiten
	T.nClockId = nWert, T.nRate = nZweiter;
	return Tags.GetTag (nTag, &T, sizeof T, 4) ? T.nRate : 0;
}
static u32 MarkeKurz (u32 nTag)
{
	CBcmPropertyTags Tags;
	TPropertyTagSimple T;
	T.nValue = 0;
	return Tags.GetTag (nTag, &T, sizeof T, 4) ? T.nValue : 0;
}

CMonitor::CMonitor (CNetSubSystem *pNetz, boolean bWLAN)
:	m_pB (new TBWert[Platz]), m_nB (0), m_nBErster (0), m_nBWarte (0), m_nBInMinute (0), m_nBGehoert (0), m_nBGesendet (0), m_nBLetzt (0), m_nBSumme (),
	m_pNetz (pNetz), m_bWLAN (bWLAN), m_pWert (new TWert[Platz]), m_nWerte (0), m_nMinuten (0), m_nWarte (0), m_nAufgaben (0),
	m_nSumme (), m_nInMinute (0), m_nRein (0), m_nRaus (0), m_nPakete (0), m_nStrom (0), m_nKarte (0), m_nKarteFrei (0), m_nEmpfang (0)
{
	SetName ("monitor");
	m_nLetzt = Uhr ();
}
void CMonitor::Starten (CNetSubSystem *pNetz, boolean bWLAN)
{
	if (s_pIch) return;
	s_nSeit = Uhr ();
	s_pIch = new CMonitor (pNetz, bWLAN);
	Weckruf (FALSE);
	g_pTafflynTakt = Takt;
}

void CMonitor::Arbeit (u64 *pArbeit, u64 *pJetzt) { *pArbeit = s_nArbeit, *pJetzt = Uhr (); }

void CMonitor::Run (void)
{
	CScheduler *pS = CScheduler::Get ();
	pS->MsSleep (TaktMs);
	Messen ();				// der erste Wert enthält den Start, er zählt nicht
	m_nWerte = 0;
	unsigned nTakt = 0;
	u64 nZiel = CTimer::GetClockTicks64 ();
	while (1)
	{
		nZiel += TaktMs * (CLOCKHZ / 1000);
		const u64 t = CTimer::GetClockTicks64 ();
		if (nZiel > t) pS->MsSleep ((nZiel - t) / (CLOCKHZ / 1000) + 1); else nZiel = t, pS->Yield ();
#ifndef TAFFLYN_EMULATOR
		if (m_bWLAN && nTakt % 6 == 0 && m_pNetz->IsRunning ())
		{
			// 1 = der Funkchip antwortet nicht. Bleibt das zwei Minuten so, hilft nur ein Neustart, dabei bekommt er kurz keinen Strom
			static unsigned s_nStumm;
			const int n = TafflynEmpfang ();
			const unsigned nJetzt = CTimer::Get ()->GetUptime ();
			m_nEmpfang = n == 1 ? 0 : n;
			if (n != 1) s_nStumm = 0;
			else if (!s_nStumm) s_nStumm = nJetzt;
			else if (nJetzt - s_nStumm > 120 && !g_Zustand.bNeustart)
			{
				CLogger::Get ()->Write ("monitor", LogError, "Der Funkchip antwortet nicht mehr, starte neu");
				g_Zustand.bNeustart = TRUE;
			}
		}
#endif
		if (nTakt % 4 == 0) m_nStrom = MarkeKurz (0x00030046);
		if (nTakt % 1200 == 40)
		{
			FATFS *pF;
			DWORD nFrei;
			if (f_getfree (SD, &nFrei, &pF) == FR_OK) m_nKarte = (u64) (pF->n_fatent - 2) * pF->csize / 2048, m_nKarteFrei = (u64) nFrei * pF->csize / 2048;
		}
		nTakt++;
		Messen ();
		if (nTakt % BTakt == 0) BrueckeMessen ();
		if (g_Zustand.bNeustart) Merken ();
	}
}

void CMonitor::Jetzt (int *pLast, int *pGrad, int *pFrei, int *pEmpfang) const
{
	if (!m_nWerte) return;
	unsigned nLast = 0;			// eine halbe Sekunde allein springt zu sehr
	const unsigned n = m_nWerte < 10 ? m_nWerte : 10;
	for (unsigned i = 1; i <= n; i++) nLast += m_pWert[(m_nWerte - i) % Platz].nLast;
	const TWert &W = m_pWert[(m_nWerte - 1) % Platz];
	*pLast = nLast / n, *pFrei = W.nFrei, *pEmpfang = W.nEmpfang;
	if (W.nGrad) *pGrad = W.nGrad;
}
void CMonitor::Messen (void)
{
	const u64 t = Uhr (), nDauer = t - m_nLetzt;
	m_nLetzt = t;
	if (!nDauer) return;
	const unsigned nMs = nDauer * 1000 / Frequenz ();
	u64 nArbeit = 0;
	m_nAufgaben = 0;
	for (TAnteil &a : s_Anteil)
	{
		if (!a.p) continue;
		nArbeit += a.nZeit;
		const unsigned n = a.nZeit * 1000 / nDauer;
		unsigned i = 0;
		while (i < m_nAufgaben && strcmp (m_Aufgabe[i].Name, a.Name)) i++;
		if (i < m_nAufgaben) m_Aufgabe[i].nPromille += n;
		else if (n && i < Aufgaben) strcpy (m_Aufgabe[i].Name, a.Name), m_Aufgabe[i].nPromille = n, m_nAufgaben++;
		memset (&a, 0, sizeof a);
	}
	s_nPause = 0;

	TWert &W = m_pWert[m_nWerte % Platz];
	W.nLast = nArbeit >= nDauer ? 1000 : nArbeit * 1000 / nDauer;
	W.nGrad = Marke (PROPTAG_GET_TEMPERATURE, 0) / 100;
	const u32 nHz = Marke (PROPTAG_GET_CLOCK_RATE_MEASURED, CLOCK_ID_ARM);
	W.nMHz = (nHz ? nHz : Marke (PROPTAG_GET_CLOCK_RATE, CLOCK_ID_ARM)) / 1000000;
	takt::Deckeln (W.nGrad, m_nStrom & 1);
	W.nEmpfang = m_nEmpfang;
	W.nFrei = CMemorySystem::Get ()->GetHeapFreeSpace (HEAP_ANY) / 1024;
	const u32 nRein = g_nTafflynRein, nRaus = g_nTafflynRaus;
	W.nRein = nMs ? (u64) (nRein - m_nRein) * 1000 / nMs : 0;
	W.nRaus = nMs ? (u64) (nRaus - m_nRaus) * 1000 / nMs : 0;
	const u32 nPakete = CBruecke::Get () ? CBruecke::Get ()->Pakete () : 0;
	W.nPakete = nPakete - m_nPakete > 255 ? 255 : nPakete - m_nPakete;
	m_nRein = nRein, m_nRaus = nRaus, m_nPakete = nPakete;
	m_nWerte++;

	m_nSumme[0] += W.nLast;
	if (W.nLast > m_nSumme[1]) m_nSumme[1] = W.nLast;
	if (W.nGrad > m_nSumme[2]) m_nSumme[2] = W.nGrad;
	if (!m_nInMinute || W.nFrei < m_nSumme[3]) m_nSumme[3] = W.nFrei;
	m_nSumme[4] += W.nRein / 60, m_nSumme[5] += W.nRaus / 60;
	if (++m_nInMinute < 60000 / TaktMs) return;
	m_nMinuten++;
	if (const u32 nUhr = CTimer::Get ()->GetUniversalTime (); nUhr > 1780000000)	// ohne Uhrzeit lässt es sich nicht einordnen
	{
		if (m_nWarte == Buendel) Merken ();
		datenbank::TMinute &M = m_Warte[m_nWarte++];
		M.nZeit = nUhr / 60 * 60;
		M.w[0] = m_nSumme[0] / m_nInMinute, M.w[1] = m_nSumme[1], M.w[2] = m_nSumme[2], M.w[3] = m_nSumme[3], M.w[4] = m_nSumme[4] / (m_nInMinute / 60), M.w[5] = m_nSumme[5] / (m_nInMinute / 60);
	}
	memset (m_nSumme, 0, sizeof m_nSumme);
	m_nInMinute = 0;
}

void CMonitor::BrueckeMessen (void)
{
	CBruecke *pB = CBruecke::Get ();
	const tafflyn::draht::HardwareWerte *w = pB ? pB->Werte () : 0;
	if (!w) { m_nBLetzt = 0; return; }
	const u64 t = Uhr ();
	// Nach einer Lücke oder einem Neustart der Brücke beginnt die Kurve neu: Ein Sprung in der Nummer sagt es der Seite
	if (!m_nBLetzt || w->gehoert < m_nBGehoert || w->gesendet < m_nBGesendet)
	{
		m_nB += Platz, m_nBErster = m_nB, m_nBGehoert = w->gehoert, m_nBGesendet = w->gesendet, m_nBLetzt = t;
		return;		// Pakete je Sekunde gibt es erst mit dem zweiten Bericht
	}
	const unsigned nMs = (t - m_nBLetzt) * 1000 / Frequenz ();
	TBWert &B = m_pB[m_nB++ % Platz];
	auto rate = [&] (u32 n) { const u64 r = nMs ? (u64) n * 10000 / nMs : 0; return (s16) (r > 30000 ? 30000 : r); };
	const u32 nFrei = pB->Frei () / 1024;
	B = {{(s16) w->last, w->grad, (s16) (nFrei > 30000 ? 30000 : nFrei), w->rssi, rate (w->gehoert - m_nBGehoert), rate (w->gesendet - m_nBGesendet)}};
	m_nBGehoert = w->gehoert, m_nBGesendet = w->gesendet, m_nBLetzt = t;
	for (unsigned i = 0; i < 6; i++) if (i != 1) m_nBSumme[i] += B.w[i]; else if (!m_nBInMinute || B.w[1] > m_nBSumme[1]) m_nBSumme[1] = B.w[1];
	if (++m_nBInMinute < 60000 / TaktMs / BTakt) return;
	if (const u32 nUhr = CTimer::Get ()->GetUniversalTime (); nUhr > 1780000000)
	{
		if (m_nBWarte == Buendel) Merken ();
		datenbank::TMinute &M = m_BWarte[m_nBWarte++];
		M.nZeit = nUhr / 60 * 60;
		for (unsigned i = 0; i < 6; i++) M.w[i] = i == 1 ? m_nBSumme[1] : m_nBSumme[i] / (int) m_nBInMinute;
	}
	memset (m_nBSumme, 0, sizeof m_nBSumme);
	m_nBInMinute = 0;
}

// ---------------------------------------------------------------- Ausgabe
namespace
{
struct TText
{
	char *p;
	unsigned nMax, n;
	void An (const char *t) { const unsigned l = strlen (t); if (n + l < nMax) memcpy (p + n, t, l), n += l; else nMax = 0; }
};
}

unsigned CMonitor::Stand (char *pZiel, unsigned nMax, unsigned nAb, boolean bKurz)
{
	TText Z = {pZiel, nMax, 0};
	CString T;
	const unsigned nHoechstens = bKurz ? 240 : 600, nErster = m_nWerte > nHoechstens ? m_nWerte - nHoechstens : 0;
	if (nAb < nErster || nAb > m_nWerte) nAb = nErster;
	const u32 nGesamt = s_nSpeicher;
	CBruecke *pB = CBruecke::Get ();
	T.Format ("{\"takt\":%u,\"nr\":%u,\"vor\":%u,\"modell\":\"%s\",\"ram\":%u,\"wlan\":%s,\"strom\":%u,\"karte\":%u,\"kartefrei\":%u,\"seit\":%u,\"minuten\":%u,\"bruecke\":{\"da\":%s,\"frei\":%u,\"kleinster\":%u,\"seit\":%u,\"kanal\":%u},\"aufgaben\":[",
		  TaktMs, nAb, (unsigned) ((Uhr () - m_nLetzt) * 1000 / Frequenz ()), CMachineInfo::Get ()->GetMachineName (), nGesamt, m_bWLAN ? "true" : "false", m_nStrom, m_nKarte, m_nKarteFrei,
		  CTimer::Get ()->GetUptime (), m_nMinuten, pB && pB->Offen () ? "true" : "false", pB ? pB->Frei () : 0, pB ? pB->Kleinster () : 0, pB ? pB->Laufzeit () : 0, pB ? pB->Kanal () : 0);
	Z.An (T);
	for (unsigned i = 0; i < m_nAufgaben; i++) T.Format ("%s[\"%s\",%u]", i ? "," : "", m_Aufgabe[i].Name, m_Aufgabe[i].nPromille), Z.An (T);
	Z.An ("],\"werte\":[");
	for (unsigned i = nAb; i < m_nWerte; i++)
	{
		const TWert &W = m_pWert[i % Platz];
		T.Format ("%s[%u,%u,%u,%u,%u,%u,%d,%u]", i > nAb ? "," : "", W.nLast, W.nGrad, W.nMHz, W.nFrei, W.nRein, W.nRaus, (int) W.nEmpfang, W.nPakete);
		Z.An (T);
	}
	Z.An ("]}");
	return Z.nMax ? Z.n : 0;
}

unsigned CMonitor::Bruecke (char *pZiel, unsigned nMax, unsigned nAb)
{
	CBruecke *pB = CBruecke::Get ();
	if (!pB) return 0;
	const unsigned nErster = m_nB - m_nBErster > 600 ? m_nB - 600 : m_nBErster;
	if (nAb < nErster || nAb > m_nB) nAb = nErster;
	TText Z = {pZiel, nMax, 0};
	CString T;
	T.Format ("{\"takt\":%u,\"nr\":%u,\"vor\":%u,", TaktMs * BTakt, nAb, m_nBLetzt ? (unsigned) ((Uhr () - m_nBLetzt) * 1000 / Frequenz ()) : 0);
	pB->WerteJson (&T);
	T.Append (",\"werte\":[");
	Z.An (T);
	for (unsigned i = nAb; i < m_nB; i++)
	{
		const s16 *w = m_pB[i % Platz].w;
		T.Format ("%s[%d,%d,%d,%d,%d,%d]", i > nAb ? "," : "", w[0], w[1], w[2], w[3], w[4], w[5]);
		Z.An (T);
	}
	Z.An ("]}");
	return Z.nMax ? Z.n : 0;
}

void CMonitor::Merken (void)
{
	if (m_nBWarte && datenbank::VerlaufSchreiben ("bruecke", m_BWarte, m_nBWarte)) m_nBWarte = 0;
	else if (m_nBWarte == Buendel) memmove (m_BWarte, m_BWarte + 1, --m_nBWarte * sizeof m_BWarte[0]);
	if (m_nWarte && datenbank::VerlaufSchreiben ("pi", m_Warte, m_nWarte)) m_nWarte = 0;
	else if (m_nWarte == Buendel) memmove (m_Warte, m_Warte + 1, --m_nWarte * sizeof m_Warte[0]);
}
unsigned CMonitor::Verlauf (char *pZiel, unsigned nMax, unsigned nTage, boolean bBruecke)
{
	Merken ();
	const u32 nUhr = CTimer::Get ()->GetUniversalTime ();
	CString A;
	A.Format ("{\"uhr\":%u,\"minuten\":[", nUhr);
	datenbank::VerlaufLesen (bBruecke ? "bruecke" : "pi", nUhr - nTage * 86400, nTage <= 1 ? 60 : nTage <= 7 ? 600 : nTage <= 31 ? 3600 : 43200, &A, 1500);
	A.Append ("]}");
	if (A.GetLength () > nMax) return 0;
	memcpy (pZiel, (const char *) A, A.GetLength ());
	return A.GetLength ();
}
