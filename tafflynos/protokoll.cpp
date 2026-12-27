// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
#include "protokoll.h"
#include "datenbank.h"
#include <circle/sched/scheduler.h>
#include <circle/timer.h>


static boolean s_bAn;

CProtokoll::CProtokoll (void)
{
	SetName ("protokoll");
	datenbank::ProtokollBeginn ();
	s_bAn = TRUE;
	CLogger::Get ()->RegisterPanicHandler (Schreiben);
}

void CProtokoll::Schreiben (void)
{
	static char s_Text[0x1000];
	static boolean s_bDrin;
	if (!s_bAn || s_bDrin) return;
	s_bDrin = TRUE;
	static unsigned s_nGesamt;
	for (int n; s_nGesamt < 300000 && (n = CLogger::Get ()->Read (s_Text, sizeof s_Text)) > 0 && datenbank::Protokoll (s_Text, n); ) s_nGesamt += n;
	s_bDrin = FALSE;
}

void CProtokoll::Run (void)
{
	while (CTimer::Get ()->GetUptime () < 900) CScheduler::Get ()->Sleep (2), Schreiben ();
	s_bAn = FALSE;
}
