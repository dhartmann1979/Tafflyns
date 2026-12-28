// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (c) 2026 Daniel (GitHub: dhartmann1979). Ersatz für die gleichnamige Datei von Circle, wenn TafflynOS auf einem Linux-Kern läuft
#ifndef _wlan_hostap_wpa_supplicant_wpasupplicant_h
#define _wlan_hostap_wpa_supplicant_wpasupplicant_h
#include <circle/string.h>
class CWPASupplicant
{
public:
	CWPASupplicant (const char *pConfigFile) : m_ConfigFile (pConfigFile) {}
	boolean Initialize (void);
	static boolean IsConnected (void);
private:
	CString m_ConfigFile;
};
#endif
