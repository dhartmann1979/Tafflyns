// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (c) 2026 Daniel (GitHub: dhartmann1979). Ersatz für die gleichnamige Datei von Circle, wenn TafflynOS auf einem Linux-Kern läuft
#ifndef _SDCard_emmc_h
#define _SDCard_emmc_h
#include <circle/actled.h>
#include <circle/device.h>
#include <circle/interrupt.h>
#include <circle/timer.h>
class CEMMCDevice : public CDevice	// die ganze Karte, FatFs liest sie selbst. Der Kern hängt sie nie ein
{
public:
	CEMMCDevice (CInterruptSystem *, CTimer *, CActLED * = 0);
	boolean Initialize (void);
	int Read (void *pBuffer, size_t nCount);
	int Write (const void *pBuffer, size_t nCount);
	u64 Seek (u64 ullOffset);
	u64 GetSize (void) const;
private:
	u64 m_nOrt;
};
#endif
