// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
#include "kernel.h"
#include <circle/startup.h>

int main (void)
{
	CKernel Kernel;
	if (!Kernel.Initialize ()) { halt (); return EXIT_HALT; }
	Kernel.Run ();
	reboot ();
	return EXIT_REBOOT;
}
