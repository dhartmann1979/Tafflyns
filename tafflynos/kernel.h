// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
// Pi-Basis der Tafflyns: läuft auf dem Raspberry Pi Zero 2 W ohne Betriebssystem, auf der Grundlage von Circle (GPLv3, siehe LIESMICH.md)
#pragma once
#include <SDCard/emmc.h>
#include <circle/actled.h>
#include <circle/bcmrandom.h>
#include <circle/cputhrottle.h>
#include <circle/devicenameservice.h>
#include <circle/exceptionhandler.h>
#include <circle/interrupt.h>
#include <circle/koptions.h>
#include <circle/logger.h>
#include <circle/net/netsubsystem.h>
#include <circle/nulldevice.h>
#include <circle/sched/scheduler.h>
#include <circle/serial.h>
#include <circle/timer.h>
#include <fatfs/ff.h>
#ifdef TAFFLYN_EMULATOR
#include <circle/usb/usbhcidevice.h>
#else
#include <wlan/bcm4343.h>
#include <wlan/hostap/wpa_supplicant/wpasupplicant.h>
#endif

#define TAFFLYN_VERSION "0.1.2"
#define SD "SD:"

class CKernel
{
public:
	CKernel (void);
	boolean Initialize (void);
	void Run (void);			// kehrt nur zurück, wenn neu gestartet werden soll

private:
	boolean NetzStarten (void);
	void Heimnetz (void);
	void Einrichten (void);
	void Blinken (unsigned nAn, unsigned nAus);

	CActLED m_LED;
	CKernelOptions m_Options;
	CDeviceNameService m_Namen;
	CSerialDevice m_Serial;
	CExceptionHandler m_Ausnahmen;
	CInterruptSystem m_Interrupt;
	CTimer m_Timer;
	CLogger m_Logger;
	CScheduler m_Scheduler;
	CCPUThrottle m_Takt;
	CBcmRandomNumberGenerator m_Zufall;
#ifdef TAFFLYN_EMULATOR
	CUSBHCIDevice m_USB;
#else
	CBcm4343Device m_WLAN;
	CWPASupplicant m_WPA;
#endif
	CEMMCDevice m_EMMC;
	FATFS m_Datei;
	CNetSubSystem *m_pNetz;
	boolean m_bEinrichten;
	boolean m_bGescheitert;			// das eingetragene WLAN war beim letzten Start nicht zu erreichen
};
