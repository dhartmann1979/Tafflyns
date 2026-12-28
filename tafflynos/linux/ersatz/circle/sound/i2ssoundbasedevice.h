// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (c) 2026 Daniel (GitHub: dhartmann1979). Ersatz für die gleichnamige Datei von Circle, wenn TafflynOS auf einem Linux-Kern läuft
#ifndef _circle_sound_i2ssoundbasedevice_h
#define _circle_sound_i2ssoundbasedevice_h
#include <circle/types.h>
class CInterruptSystem;
class CI2CMaster;
#define SoundFormatSigned24_32 0
class CI2SSoundBaseDevice	// noch ohne Mikrofon
{
public:
	enum TDeviceMode { DeviceModeTXOnly, DeviceModeRXOnly };
	CI2SSoundBaseDevice (CInterruptSystem *, unsigned, unsigned, boolean, CI2CMaster *, u8, TDeviceMode) {}
	void SetReadFormat (int, unsigned) {}
	boolean AllocateReadQueue (unsigned) { return FALSE; }
	boolean Start (void) { return FALSE; }
	void Cancel (void) {}
	boolean IsActive (void) const { return FALSE; }
	int Read (void *, size_t) { return 0; }
};
#endif
