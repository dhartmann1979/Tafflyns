// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
#include "kernel.h"
#include "bruecke.h"
#include "netzdienste.h"
#include "web.h"
#include "zustand.h"
#include <circle/net/mdnsdaemon.h>
#include <circle/net/ntpdaemon.h>
#include <circle/string.h>
#include <circle/util.h>
#include <string.h>

#define WLAN_DATEI SD "/wlan.conf"
#define MERKER SD "/einrichten.txt"	// liegt da, wenn das Heimnetz beim letzten Start nicht zu erreichen war
#define AP_NAME "Tafflyns-Basis"
#define AP_KANAL 6

static const char Von[] = "basis";
static void WlanLandLesen (char *pLand)
{
	strcpy (pLand, "DE");
	char Inhalt[2048];
	const unsigned n = DateiLesen (WLAN_DATEI, Inhalt, sizeof Inhalt - 1);
	if (!n) return;
	Inhalt[n] = '\0';
	const char *p = strstr (Inhalt, "country=");
	if (p && p[8] >= 'A' && p[8] <= 'Z' && p[9] >= 'A' && p[9] <= 'Z' && (p[10] == '\n' || p[10] == '\r')) { pLand[0] = p[8]; pLand[1] = p[9]; pLand[2] = '\0'; }
}
static const u8 kIP[] = {192, 168, 4, 1}, kMaske[] = {255, 255, 255, 0};
static CBcmRandomNumberGenerator *s_pZufall;
TZustand g_Zustand;

void ZufallsBytes (u8 *pZiel, unsigned n)
{
	for (unsigned i = 0; i < n;)
	{
		u32 z = s_pZufall->GetNumber ();
		for (unsigned k = 0; k < 4 && i < n; k++, z >>= 8) pZiel[i++] = (u8) z;
	}
}

static boolean Da (const char *pPfad) { return f_stat (pPfad, 0) == FR_OK; }

// Erst daneben schreiben, dann umbenennen: Geht der Strom aus, bleibt eine ganze Datei übrig
static boolean Schreiben (const char *pPfad, const void *pDaten, unsigned n)
{
	CString Neu (pPfad);
	Neu.Append (".neu");
	FIL Datei;
	UINT nDa = 0;
	if (f_open (&Datei, Neu, FA_WRITE | FA_CREATE_ALWAYS) != FR_OK) return FALSE;
	boolean bGut = f_write (&Datei, pDaten, n, &nDa) == FR_OK && nDa == n;
	bGut = f_close (&Datei) == FR_OK && bGut;
	if (!bGut) return FALSE;
	f_unlink (pPfad);
	return f_rename (Neu, pPfad) == FR_OK;
}

unsigned DateiLesen (const char *pPfad, void *pZiel, unsigned nMax)
{
	FIL Datei;
	UINT n = 0;
	if (f_open (&Datei, pPfad, FA_READ) != FR_OK) return 0;
	if (f_size (&Datei) > nMax || f_read (&Datei, pZiel, (UINT) f_size (&Datei), &n) != FR_OK) n = 0;
	f_close (&Datei);
	return n;
}

boolean WlanSpeichern (const char *pSSID, const char *pPasswort, const char *pLand)
{
	if (!pLand || strlen (pLand) != 2) return FALSE;
	CString Text ("country=");
	Text.Append (pLand);
	Text.Append ("\n# Vom Webinterface der Basis geschrieben. Datei loeschen = neu einrichten\n");
	CString Teil;
	Text.Append ("network={\n\tssid=");
	for (const char *p = pSSID; *p; p++) { Teil.Format ("%02x", (unsigned) (u8) *p); Text.Append (Teil); }	// so darf jedes Zeichen vorkommen
	Text.Append ("\n\tpsk=\"");
	Text.Append (pPasswort);
	Text.Append ("\"\n\tproto=WPA2\n\tkey_mgmt=WPA-PSK\n\tscan_ssid=1\n}\n");
	f_unlink (MERKER);
	return Schreiben (WLAN_DATEI, (const char *) Text, Text.GetLength ());
}

// Alte WLAN-Dateien beim Start ergänzen: wpa_supplicant braucht den Länder-Code selbst.
boolean WlanLandSichern (void)
{
	char Inhalt[2048];
	const unsigned n = DateiLesen (WLAN_DATEI, Inhalt, sizeof Inhalt - 1);
	if (!n) return FALSE;
	Inhalt[n] = '\0';
	if (strstr (Inhalt, "country=")) return TRUE;
	CString Text ("country=DE\n");
	Text.Append (Inhalt);
	return Schreiben (WLAN_DATEI, (const char *) Text, Text.GetLength ());
}

CKernel::CKernel (void)
:	m_Timer (&m_Interrupt),
	m_Logger (m_Options.GetLogLevel (), &m_Timer),
	m_Takt (CPUSpeedMaximum),
#ifdef TAFFLYN_EMULATOR
	m_USB (&m_Interrupt, &m_Timer),
#else
	m_WLAN (SD "/firmware/"),
	m_WPA (WLAN_DATEI),
#endif
	m_EMMC (&m_Interrupt, &m_Timer, &m_LED),
	m_pNetz (0), m_bEinrichten (FALSE), m_bGescheitert (FALSE)
{
	s_pZufall = &m_Zufall;
}

boolean CKernel::Initialize (void)
{
	if (!m_Serial.Initialize (115200) || !m_Logger.Initialize (&m_Serial) || !m_Interrupt.Initialize () || !m_Timer.Initialize ()) return FALSE;
#ifdef TAFFLYN_EMULATOR
	if (!m_USB.Initialize ()) return FALSE;
#endif
	if (!m_EMMC.Initialize () || f_mount (&m_Datei, SD, 1) != FR_OK)
	{
		m_Logger.Write (Von, LogError, "SD-Karte nicht lesbar");
		while (1) m_LED.Blink (2, 100, 300), m_Timer.SimpleMsDelay (1000);
	}
	m_bGescheitert = Da (MERKER);
	m_bEinrichten = !Da (WLAN_DATEI) || m_bGescheitert;
	if (m_bGescheitert) f_unlink (MERKER);	// der nächste Start versucht es wieder
	g_Zustand.bEinrichten = m_bEinrichten;
	g_Zustand.bGescheitert = m_bGescheitert;
	u8 Marke[16];
	ZufallsBytes (Marke, sizeof Marke);
	for (unsigned i = 0; i < sizeof Marke; i++)
	{
		g_Zustand.Marke[2*i] = "0123456789abcdef"[Marke[i] >> 4];
		g_Zustand.Marke[2*i+1] = "0123456789abcdef"[Marke[i] & 15];
	}
	if (!NetzStarten ())
	{
		m_Logger.Write (Von, LogError, "Netz startet nicht");
		while (1) m_LED.Blink (3, 100, 300), m_Timer.SimpleMsDelay (1000);
	}
	return TRUE;
}

boolean CKernel::NetzStarten (void)
{
#ifdef TAFFLYN_EMULATOR
	const TNetDeviceType Art = NetDeviceTypeEthernet;
#else
	const TNetDeviceType Art = NetDeviceTypeWLAN;
	char Land[3];
	WlanLandLesen (Land);
	if (!m_WLAN.Initialize () || !m_WLAN.Control ("country %s", Land)) return FALSE;
#endif
	if (m_bEinrichten)
	{
		m_Logger.Write (Von, LogNotice, "Einrichten: WLAN %s, http://192.168.4.1", AP_NAME);
#ifndef TAFFLYN_EMULATOR
		if (!m_WLAN.CreateOpenNet (AP_NAME, AP_KANAL, FALSE)) return FALSE;
#endif
		m_pNetz = new CNetSubSystem (kIP, kMaske, kIP, kIP, "tafflyns-pi", Art);
		return m_pNetz->Initialize ();
	}
	m_pNetz = new CNetSubSystem (0, 0, 0, 0, "tafflyns-pi", Art);
	if (!m_pNetz->Initialize (FALSE)) return FALSE;
#ifndef TAFFLYN_EMULATOR
	if (!WlanLandSichern () || !m_WPA.Initialize ()) return FALSE;
#endif
	return TRUE;
}

// CActLED::Blink hält alles an, auch das Netz. Hier kommen die anderen Aufgaben derweil dran
void CKernel::Blinken (unsigned nAn, unsigned nAus)
{
	m_LED.On ();
	m_Scheduler.MsSleep (nAn);
	m_LED.Off ();
	m_Scheduler.MsSleep (nAus);
}

void CKernel::Einrichten (void)
{
	new CDhcpDienst (m_pNetz);
	new CNamenDienst (m_pNetz);
	new CWeb (m_pNetz);
	while (!g_Zustand.bNeustart)
	{
		Blinken (60, 940);
		m_Takt.Update ();
		// Nur der Router war weg? Nach zehn Minuten ohne Besuch noch einmal versuchen
		if (m_bGescheitert && m_Timer.GetUptime () - g_Zustand.nLetzterBesuch > 600) return;
	}
}

void CKernel::Heimnetz (void)
{
	for (unsigned s = 0; !m_pNetz->IsRunning (); s++)
	{
		if (s >= 90)
		{
			m_Logger.Write (Von, LogWarning, "WLAN nicht erreichbar, oeffne das Einrichtungs-WLAN");
			Schreiben (MERKER, "1", 1);
			return;
		}
		Blinken (500, 500);
	}
	CString IP;
	m_pNetz->GetConfig ()->GetIPAddress ()->Format (&IP);
	strncpy (g_Zustand.IP, IP, sizeof g_Zustand.IP - 1);
	m_Logger.Write (Von, LogNotice, "Bereit: http://%s und http://tafflyns-pi.local", (const char *) IP);
	new CNTPDaemon ("time.cloudflare.com", m_pNetz);
	CmDNSDaemon::Get ();
	CBruecke::Starten (m_pNetz);
	new CWeb (m_pNetz);
	while (!g_Zustand.bNeustart) m_Scheduler.Sleep (1), m_Takt.Update ();
}

void CKernel::Run (void)
{
	m_Logger.Write (Von, LogNotice, "TafflynOS " TAFFLYN_VERSION);
	if (m_bEinrichten) Einrichten (); else Heimnetz ();
	m_Scheduler.Sleep (3);			// die letzte Antwort soll noch ankommen
	f_unmount (SD);
}
