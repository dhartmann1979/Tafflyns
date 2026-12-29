// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (c) 2026 Daniel (GitHub: dhartmann1979). Ersatz für die gleichnamige Datei von Circle, wenn TafflynOS auf einem Linux-Kern läuft
#ifndef _circle_cputhrottle_h
#define _circle_cputhrottle_h
#include <circle/types.h>
enum TCPUSpeed { CPUSpeedLow, CPUSpeedMaximum, CPUSpeedUnknown };
class CCPUThrottle
{
public:
	CCPUThrottle (TCPUSpeed InitialSpeed = CPUSpeedUnknown);
	unsigned GetTemperature (void) const;
	unsigned GetMaxTemperature (void) const { return 80; }
	boolean Update (void) { return TRUE; }		// heruntertakten bei Hitze macht der Kern selbst
	static CCPUThrottle *Get (void);
};
#endif
