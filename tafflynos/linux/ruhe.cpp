// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (c) 2026 Daniel (GitHub: dhartmann1979). Ersetzt lib/net/nettask.cpp von Circle
// Dort fragt diese Aufgabe ohne Pause nach Paketen. Hier meldet sich der Kern, wenn eins da ist: Bis dahin, oder bis die nächste
// Aufgabe geweckt werden will, schläft der Prozessor
#define private public		// nur um nachzusehen, wer wann geweckt werden will
#include <circle/sched/scheduler.h>
#undef private
#include <circle/net/nettask.h>
#include <circle/net/netsubsystem.h>
#include <circle/timer.h>

extern volatile unsigned g_nTafflynRein, g_nTafflynRaus;
void TafflynRuhe (unsigned nHoechstens);

static unsigned Pause (void)
{
	CScheduler *pS = CScheduler::Get ();
	const unsigned t = CTimer::GetClockTicks ();
	int n = 1000000 / HZ;		// Wecker laufen in diesem Raster ab
	for (unsigned i = 0; i < pS->m_nTasks; i++)
	{
		CTask *p = pS->m_pTask[i];
		if (!p || p == pS->m_pCurrent || p->IsSuspended ()) continue;
		switch (p->GetState ())
		{
		case TaskStateReady:
		case TaskStateTerminated:	return 0;	// der Verteiler will aufräumen
		case TaskStateSleeping:
		case TaskStateBlockedWithTimeout:
			if ((int) (p->GetWakeTicks () - t) < n) n = (int) (p->GetWakeTicks () - t);
			break;
		default:			break;
		}
	}
	return n > 0 ? n : 0;
}

CNetTask::CNetTask (CNetSubSystem *pNetz) : m_pNetSubSystem (pNetz) { SetName ("net"); }
CNetTask::~CNetTask (void) {}
void CNetTask::Run (void)
{
	while (1)
	{
		const unsigned n = g_nTafflynRein + g_nTafflynRaus;
		m_pNetSubSystem->Process ();
		TafflynRuhe (n == g_nTafflynRein + g_nTafflynRaus ? Pause () : 0);
		CScheduler::Get ()->Yield ();
	}
}
