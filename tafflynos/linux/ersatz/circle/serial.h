// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (c) 2026 Daniel (GitHub: dhartmann1979). Ersatz für die gleichnamige Datei von Circle, wenn TafflynOS auf einem Linux-Kern läuft
#ifndef _circle_serial_h
#define _circle_serial_h
#include <circle/device.h>
class CSerialDevice : public CDevice	// die Konsole des Kerns
{
public:
	boolean Initialize (unsigned nBaudrate = 115200);
	int Write (const void *pBuffer, size_t nCount);
};
#endif
