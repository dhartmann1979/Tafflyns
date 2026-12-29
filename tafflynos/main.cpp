// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
#include "kernel.h"
#include <circle/bcmwatchdog.h>
#include <circle/startup.h>

int main (void)
{
	CKernel Kernel;
	if (!Kernel.Initialize ()) { halt (); return EXIT_HALT; }
	Kernel.Run ();
	if (g_Zustand.bAus)
	{
#if RASPPI >= 5
		poweroff ();
#else
		CBcmWatchdog W;
		W.Restart (CBcmWatchdog::PartitionHalt);
#endif
	}
	reboot ();
	return EXIT_REBOOT;
}
