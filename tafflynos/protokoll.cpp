// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
#include "protokoll.h"
#include <circle/sched/scheduler.h>
#include <circle/timer.h>
#include <fatfs/ff.h>

#define DATEI "SD:/protokoll.txt"
#define DAVOR "SD:/protokoll-davor.txt"		// der Start davor, denn oft kommt der Fehler vor einem Neustart

static boolean s_bAn;

CProtokoll::CProtokoll (void)
{
	SetName ("protokoll");
	f_unlink (DAVOR);
	f_rename (DATEI, DAVOR);
	s_bAn = TRUE;
	CLogger::Get ()->RegisterPanicHandler (Schreiben);
}

void CProtokoll::Schreiben (void)
{
	static char s_Text[0x1000];
	static boolean s_bDrin;
	if (!s_bAn || s_bDrin) return;
	s_bDrin = TRUE;
	int n = CLogger::Get ()->Read (s_Text, sizeof s_Text);
	FIL Datei;
	if (n > 0 && f_open (&Datei, DATEI, FA_WRITE | FA_OPEN_APPEND) == FR_OK)
	{
		UINT nDa;
		do
		{
			if (f_size (&Datei) > 300000 || f_write (&Datei, s_Text, n, &nDa) != FR_OK) break;
			n = CLogger::Get ()->Read (s_Text, sizeof s_Text);
		}
		while (n > 0);
		f_close (&Datei);
	}
	s_bDrin = FALSE;
}

void CProtokoll::Run (void)
{
	while (CTimer::Get ()->GetUptime () < 900) CScheduler::Get ()->Sleep (2), Schreiben ();
	s_bAn = FALSE;
}
