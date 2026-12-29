// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (c) 2026 Daniel (GitHub: dhartmann1979). Ersatz für die gleichnamige Datei von Circle, wenn TafflynOS auf einem Linux-Kern läuft
#ifndef _wlan_bcm4343_h
#define _wlan_bcm4343_h
#include <circle/linuxnetz.h>
class CBcm4343Device : public CLinuxNetz
{
public:
	CBcm4343Device (const char *) : CLinuxNetz (NetDeviceTypeWLAN) {}
	boolean Initialize (void);
	boolean Control (const char *pFormat, ...);	// kennt nur „country XX“
	boolean CreateOpenNet (const char *pSSID, int nChannel, bool bHidden);
#ifdef TAFFLYN_H616
	boolean JoinOpenNet (const char *pSSID);
	const CMACAddress *GetBSSID (void);
#endif
};
#endif
