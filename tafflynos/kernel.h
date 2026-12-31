// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
// Pi-Basis der Tafflyns: läuft auf Raspberry Pi Zero W, Zero 2 W, 3, 4 und 5 ohne Betriebssystem, auf der Grundlage von Circle (GPLv3, siehe LIESMICH.md)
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
#ifndef TAFFLYN_EMULATOR
#include <wlan/bcm4343.h>
#include <wlan/hostap/wpa_supplicant/wpasupplicant.h>
#endif

#define TAFFLYN_VERSION "0.5.85"
#define SD "SD:"
#include "zustand.h"

class CKernel
{
public:
	CKernel (void);
	boolean Initialize (void);
	void Run (void);			// kehrt nur zurück, wenn neu gestartet werden soll

private:
	boolean KabelSteckt (void);		// startet die Buchse und wartet einen Moment
	boolean Verbunden (void);
	boolean NetzStarten (void);
	void BrueckeHolen (void);		// danach neu starten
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
#ifndef TAFFLYN_EMULATOR
	CBcm4343Device m_WLAN;
	CWPASupplicant m_WPA;
#endif
	CEMMCDevice m_EMMC;
	FATFS m_Datei;
	CNetSubSystem *m_pNetz;
	tafflyn::Netzadresse m_Netz;			// feste Adresse oder keine
	CNetDevice *m_pBuchse;			// 0: Dieses Modell hat keine Netzwerkbuchse
	boolean m_bKabel;			// steckt ein Netzwerkkabel, bleibt das WLAN aus
	boolean m_bOhneKabel;			// am Kabel gab es beim letzten Start keine Adresse
	boolean m_bEinrichten;
	boolean m_bGescheitert;			// das eingetragene WLAN war beim letzten Start nicht zu erreichen
};
