// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (c) 2026 Daniel (GitHub: dhartmann1979). Ersatz für die gleichnamige Datei von Circle, wenn TafflynOS auf einem Linux-Kern läuft
#ifndef _circle_actled_h
#define _circle_actled_h
#include <circle/types.h>
class CActLED
{
public:
	CActLED (boolean bSafeMode = FALSE);
	void On (void);
	void Off (void);
	void Blink (unsigned nCount, unsigned nTimeOnMs = 200, unsigned nTimeOffMs = 500);
	static CActLED *Get (void);
};
#endif
