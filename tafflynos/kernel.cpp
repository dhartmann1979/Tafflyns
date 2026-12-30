// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
#include "kernel.h"
#include "aktualisieren.h"
#include "anmeldung.h"
#include "uhrdienst.h"
#include "besuch.h"
#include "badgedienst.h"
#include "bruecke.h"
#include "brueckensuche.h"
#include "espnow.h"
#include "kabeldienst.h"
#include "einzug.h"
#include "datenbank.h"
#include "einstellung.h"
#include "meshdienst.h"
#include "monitor.h"
#include "takt.h"
#include "funkradio.h"
#include "fernabgleich.h"
#include "minibasis.h"
#include "moduldienst.h"
#include "kinodienst.h"
#include "musikdienst.h"
#include "netzdienste.h"
#include "speicher.h"
#include "sprachdienst.h"
#include "web.h"
#include "protokoll.h"
#include "wlansuche.h"
#include "zustand.h"
#include <circle/bcmpropertytags.h>
#include <circle/machineinfo.h>
#include <circle/memory.h>
#include <circle/net/mdnsdaemon.h>
#include <circle/startup.h>
#include <circle/string.h>
#include <circle/util.h>
#ifdef TAFFLYN_LINUX
#include <circle/linuxnetz.h>
#elif RASPPI <= 3
#include <circle/usb/usbhcidevice.h>
#elif RASPPI == 4
#include <circle/bcm54213.h>
#else
#include <circle/macb.h>
#endif

#define WLAN_DATEI SD "/wlan.conf"
#define LAND "DE"			// steht als country= in wlan.conf, ohne diese Zeile tritt der Treiber von Circle keinem WLAN bei („Country code not set“)
#define WLAN_KURZ SD "/wlan.tmp"	// nur für den Augenblick, in dem das WLAN startet. Die Angaben stehen in der Datenbank
#define NETZ_DATEI SD "/netz.txt"	// feste Adresse. Fehlt sie, vergibt der Router eine
#define WLAN_GUT SD "/wlan-gut.txt"	// liegt da, wenn es mit diesem WLAN schon einmal ging. Darin: Fehlversuche seither, ab „1“
#define MERKER SD "/einrichten.txt"	// liegt da, wenn das Heimnetz beim letzten Start nicht zu erreichen war
#define KABEL_MERKER SD "/kabel.txt"	// liegt da, wenn das Netzwerkkabel beim letzten Start keine Adresse brachte
#define AP_NAME "Tafflyns-Basis"
#define AP_KANAL 6

static const char Von[] = "basis";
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

#if AARCH == 64 && !defined TAFFLYN_LINUX
extern "C" unsigned long __getauxval (unsigned long) { return 0; }	// fragt die Bibliothek des Compilers für unteilbare Zugriffe. 0 = die einfache Art, die kann jeder Pi
#endif
boolean DateiDa (const char *pPfad) { return datenbank::Gehoert (pPfad) ? datenbank::Groesse (pPfad) >= 0 : f_stat (pPfad, 0) == FR_OK; }
boolean DateiWeg (const char *pPfad) { return datenbank::Gehoert (pPfad) ? datenbank::Loeschen (pPfad) : f_unlink (pPfad) == FR_OK || f_stat (pPfad, 0) != FR_OK; }

// Erst daneben schreiben, dann umbenennen: Geht der Strom aus, bleibt eine ganze Datei übrig
boolean DateiSchreiben (const char *pPfad, const void *pDaten, unsigned n)
{
	if (datenbank::Gehoert (pPfad)) return datenbank::Schreiben (pPfad, pDaten, n);
	CString Neu (pPfad);
	Neu.Append (".neu");
	FIL Datei;
	UINT nDa = 0;
	if (f_open (&Datei, Neu, FA_WRITE | FA_CREATE_ALWAYS) != FR_OK) return FALSE;
	boolean bGut = f_write (&Datei, pDaten, n, &nDa) == FR_OK && nDa == n;
	bGut = f_close (&Datei) == FR_OK && bGut;
	if (!bGut) { f_unlink (Neu); return FALSE; }	// Karte voll: Die halbe Datei naehme nur noch mehr Platz weg
	f_unlink (pPfad);
	return f_rename (Neu, pPfad) == FR_OK;
}

unsigned DateiLesen (const char *pPfad, void *pZiel, unsigned nMax)
{
	if (datenbank::Gehoert (pPfad)) return datenbank::Lesen (pPfad, pZiel, nMax);
	FIL Datei;
	UINT n = 0;
	if (f_open (&Datei, pPfad, FA_READ) != FR_OK) return 0;
	if (f_size (&Datei) > nMax || f_read (&Datei, pZiel, (UINT) f_size (&Datei), &n) != FR_OK) n = 0;
	f_close (&Datei);
	return n;
}

boolean WlanSpeichern (const char *pSSID, const char *pPasswort, const char *pLand)
{
	CString Text ("# Vom Webinterface der Basis geschrieben. Datei loeschen = neu einrichten\n");
	CString Teil;
	Text.Append ("country=");
	Text.Append (pLand);
	Text.Append ("\nnetwork={\n\tssid=");
	for (const char *p = pSSID; *p; p++) { Teil.Format ("%02x", (unsigned) (u8) *p); Text.Append (Teil); }	// so darf jedes Zeichen vorkommen
	Text.Append ("\n\tpsk=\"");
	Text.Append (pPasswort);
	Text.Append ("\"\n\tproto=WPA2\n\tkey_mgmt=WPA-PSK\n\tscan_ssid=1\n}\n");
	DateiWeg (MERKER);
	DateiWeg (WLAN_GUT);
	return DateiSchreiben (WLAN_DATEI, (const char *) Text, Text.GetLength ());
}

// wlan.conf aus älteren Fassungen, vom Flasher oder von Hand hat oft kein Land
static void LandLesen (void)
{
	strcpy (g_Zustand.Land, LAND);
	static char t[4096];
	const unsigned n = DateiLesen (WLAN_DATEI, t, sizeof t - 1);
	if (!n) return;
	t[n] = 0;
	for (const char *p = t; p && *p; p = strchr (p, '\n') ? strchr (p, '\n') + 1 : 0)
	{
		while (*p == ' ' || *p == '\t') p++;
		if (strncmp (p, "country=", 8)) continue;
		const char Land[3] = {p[8], p[8] ? p[9] : (char) 0, 0};
		if (tafflyn::landGueltig (Land)) strcpy (g_Zustand.Land, Land);
		return;
	}
	CString Neu ("country=" LAND "\n");
	Neu.Append (t);
	DateiWeg (WLAN_GUT);
	const boolean bGut = DateiSchreiben (WLAN_DATEI, (const char *) Neu, Neu.GetLength ());
	CLogger::Get ()->Write (Von, bGut ? LogNotice : LogError, bGut ? "wlan.conf: Land ergaenzt" : "wlan.conf: Land fehlt und laesst sich nicht ergaenzen");
}

boolean NetzSpeichern (const tafflyn::Netzadresse &r)
{
	if (!r.fest) return DateiWeg (NETZ_DATEI);
	CString T;
	T.Format ("%u.%u.%u.%u\n%u.%u.%u.%u\n%u.%u.%u.%u\n%u.%u.%u.%u\nFeste Adresse: IP, Subnetzmaske, Router, DNS. Datei loeschen = Adresse vom Router\n", r.ip[0], r.ip[1], r.ip[2], r.ip[3], r.maske[0], r.maske[1], r.maske[2], r.maske[3],
		  r.router[0], r.router[1], r.router[2], r.router[3], r.dns[0], r.dns[1], r.dns[2], r.dns[3]);
	return DateiSchreiben (NETZ_DATEI, (const char *) T, T.GetLength ());
}

static void NetzLesen (tafflyn::Netzadresse *pNetz)
{
	char t[400], *z[4], *p = t;
	pNetz->fest = FALSE;
	const unsigned n = DateiLesen (NETZ_DATEI, t, sizeof t - 1);
	if (!n) return;
	t[n] = 0;
	for (unsigned i = 0; i < 4; i++)
	{
		z[i] = p;
		while (*p && *p != '\r' && *p != '\n') p++;
		if (*p == '\r') *p++ = 0;
		if (*p) *p++ = 0;
	}
	const char *pFehler = tafflyn::netzadressePruefen (*pNetz, z[0], z[1], z[2], z[3]);
	if (*pFehler) pNetz->fest = FALSE, CLogger::Get ()->Write (Von, LogWarning, "netz.txt: %s", pFehler);
}

// Name aus wlan.conf, für die Seite. Er steht dort in Anführungszeichen oder als Hex
static void NameLesen (char *pZiel)
{
	static char t[2048];
	t[DateiLesen (WLAN_DATEI, t, sizeof t - 1)] = 0;
	const char *p = t;
	while (p && (p = strstr (p, "ssid=")) && p > t && p[-1] == '_') p += 5;	// nicht scan_ssid
	unsigned n = 0;
	if (p && p[5] == '"') { for (p += 6; *p && *p != '"' && *p != '\n' && n < 32; p++) pZiel[n++] = *p; }
	else if (p)
	{
		auto Wert = [] (char c) { return c >= '0' && c <= '9' ? c - '0' : c >= 'a' && c <= 'f' ? c - 'a' + 10 : -1; };
		for (p += 5; n < 32 && Wert (p[0]) >= 0 && Wert (p[1]) >= 0; p += 2) pZiel[n++] = (char) (Wert (p[0]) << 4 | Wert (p[1]));
	}
	pZiel[n] = 0;
}

static void Merken (TGrund Grund)
{
	if (CAktualisierung::Probe ()) return;	// das alte Programm kennt das WLAN noch, es soll nicht das Einrichten öffnen
	const char c = '0' + Grund;
	DateiSchreiben (MERKER, &c, 1);
}

void NochmalEinrichten (void)
{
	if (DateiDa (WLAN_DATEI)) Merken (GrundGewollt);
	g_Zustand.bNeustart = TRUE;
}

CKernel::CKernel (void)
:	m_Timer (&m_Interrupt),
	m_Logger (m_Options.GetLogLevel (), &m_Timer),
	m_Takt (CPUSpeedMaximum),
#ifndef TAFFLYN_EMULATOR
	m_WLAN (SD "/firmware/"),
	m_WPA (WLAN_KURZ),
#endif
	m_EMMC (&m_Interrupt, &m_Timer, &m_LED),
	m_pNetz (0), m_pBuchse (0), m_bKabel (FALSE), m_bOhneKabel (FALSE), m_bEinrichten (FALSE), m_bGescheitert (FALSE)
{
	s_pZufall = &m_Zufall;
}

boolean CKernel::Initialize (void)
{
	if (!m_Serial.Initialize (115200) || !m_Logger.Initialize (&m_Serial) || !m_Interrupt.Initialize () || !m_Timer.Initialize ()) return FALSE;
	if (!m_EMMC.Initialize () || f_mount (&m_Datei, SD, 1) != FR_OK)
	{
		m_Logger.Write (Von, LogError, "SD-Karte nicht lesbar");
		while (1) m_LED.Blink (2, 100, 300), m_Timer.SimpleMsDelay (1000);
	}
	m_Logger.Write (Von, LogNotice, "TafflynOS " TAFFLYN_VERSION " auf %s, gebaut " __DATE__ " " __TIME__, CMachineInfo::Get ()->GetMachineName ());
	CAktualisierung::Anfang ();		// zuerst: Ab hier passt der Wächter auf, falls eine neue Fassung hängen bleibt
	if (!datenbank::Oeffnen ()) m_Logger.Write (Von, LogError, "Ohne Datenbank: Diese Karte laesst sich nicht beschreiben");
	new CProtokoll;
	CAktualisierung::Kartentempo ();
	einstellung::Laden ();
	sicherung::Vollenden ();
	if (brueckensuche::Faellig ())
	{
		BrueckeHolen ();
		CProtokoll::Schreiben ();
		f_unmount (SD);
		reboot ();
	}
	m_bOhneKabel = DateiDa (KABEL_MERKER);
	if (m_bOhneKabel) DateiWeg (KABEL_MERKER);
	m_bKabel = KabelSteckt () && !m_bOhneKabel;
#ifdef TAFFLYN_EMULATOR
	if (!DateiDa (WLAN_DATEI)) m_bKabel = FALSE, m_bOhneKabel = TRUE;	// so lässt sich dort auch das Einrichten prüfen
#endif
	m_bGescheitert = DateiDa (MERKER) && !m_bKabel;
	char Grund = 0;
	if (m_bGescheitert && DateiLesen (MERKER, &Grund, 1)) g_Zustand.nGrund = Grund >= '1' && Grund <= '3' ? Grund - '0' : GrundKeinWlan;
	m_bEinrichten = !m_bKabel && (!DateiDa (WLAN_DATEI) || m_bGescheitert);
	DateiWeg (MERKER);			// der nächste Start versucht es wieder
	g_Zustand.bEinrichten = m_bEinrichten;
	g_Zustand.bGescheitert = m_bGescheitert;
	NameLesen (g_Zustand.Zuletzt);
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
		CProtokoll::Schreiben ();
		if (CAktualisierung::Probe ()) reboot ();
		do m_LED.Blink (3, 100, 300), m_Timer.SimpleMsDelay (1000); while (!Verbunden ());
		reboot ();			// jetzt steckt ein Kabel, damit geht es auch ohne Funk
	}
	return TRUE;
}

// Zero W, Zero 2 W und 3A+ haben keine Buchse. Am 3B und 3B+ hängt sie am USB, bei 4 und 5 ist sie eingebaut
boolean CKernel::KabelSteckt (void)
{
#ifdef TAFFLYN_LINUX
	CLinuxNetz *pGeraet = new CLinuxNetz (NetDeviceTypeEthernet);
	if (!pGeraet->Initialize ()) return FALSE;
#elif RASPPI <= 3
#ifndef TAFFLYN_EMULATOR	// dort hängt an jedem Modell eine USB-Netzwerkkarte
	const TMachineModel Modell = CMachineInfo::Get ()->GetMachineModel ();
	if (Modell != MachineModel3B && Modell != MachineModel3BPlus) return FALSE;
#endif
	CUSBHCIDevice *pUSB = new CUSBHCIDevice (&m_Interrupt, &m_Timer);
	g_Zustand.bUsb = TRUE;
	if (!pUSB->Initialize ()) return FALSE;
#elif RASPPI == 4
	CBcm54213Device *pGeraet = new CBcm54213Device;
	if (!pGeraet->Initialize ()) return FALSE;
#else
	CMACBDevice *pGeraet = new CMACBDevice;
	if (!pGeraet->Initialize ()) return FALSE;
#endif
	m_pBuchse = CNetDevice::GetNetDevice (NetDeviceTypeEthernet);
	// Bis sich beide Enden einig sind, vergehen bei Gigabit einige Sekunden
	for (unsigned i = 0; m_pBuchse && i < 25; i++)
	{
		if (Verbunden ()) return TRUE;
		m_Scheduler.MsSleep (200);
	}
	return FALSE;
}

boolean CKernel::Verbunden (void)
{
	if (!m_pBuchse) return FALSE;
	m_pBuchse->UpdatePHY ();
	return m_pBuchse->IsLinkUp ();
}

// Bei einem Neustart behält der WLAN-Chip seinen Strom und damit seinen alten Zustand. Dann findet er manchmal sein Netz nicht mehr,
// bis jemand den Stecker zieht. Darum einmal aus und wieder an, so wie Linux es auch macht. Die Leitung hängt hinter der Firmware
#ifndef TAFFLYN_EMULATOR
static void WlanAufwecken (void)
{
#if (RASPPI == 3 || RASPPI == 4) && !defined TAFFLYN_LINUX	// Linux schaltet ihn selbst
	CBcmPropertyTags Tags;
	for (unsigned nAn = 0; nAn < 2; nAn++)
	{
		struct { TPropertyTag Tag; u32 nNr, nStand; } PACKED T;
		T.nNr = 129, T.nStand = nAn;			// WL_ON an 3B, 3B+, 3A+ und 4
		if (!Tags.GetTag (PROPTAG_SET_SET_GPIO_STATE, &T, sizeof T, 8)) CLogger::Get ()->Write (Von, LogWarning, "WLAN-Chip laesst sich nicht schalten");
		CTimer::SimpleMsDelay (nAn ? 250 : 60);
	}
#endif
}
#endif

// Als Gast ins Einrichtungs-WLAN einer neuen Funkbrücke. Das Heimnetz startet dabei gar nicht erst, auch nicht über das Kabel
void CKernel::BrueckeHolen (void)
{
	m_Logger.Write (Von, LogNotice, "Hole eine Funkbruecke ins WLAN");
	LandLesen ();
#ifdef TAFFLYN_EMULATOR
	KabelSteckt ();
	brueckensuche::Ausfuehren (0);
#else
	WlanAufwecken ();
	brueckensuche::Ausfuehren (m_WLAN.Initialize () && m_WLAN.Control ("country %s", g_Zustand.Land) ? &m_WLAN : 0);
#endif
}

boolean CKernel::NetzStarten (void)
{
	LandLesen ();
	NetzLesen (&m_Netz);
	const u8 *pIP = m_Netz.fest ? m_Netz.ip : 0, *pMaske = m_Netz.fest ? m_Netz.maske : 0, *pRouter = m_Netz.fest ? m_Netz.router : 0, *pDNS = m_Netz.fest ? m_Netz.dns : 0;
	if (m_bKabel)
	{
#if !defined TAFFLYN_EMULATOR && !defined TAFFLYN_H616	// der Chip des Orange Pi schaltet sich selbst ein
		if (espnow::An ())		// der Funkchip bleibt sonst aus, wenn ein Netzwerkkabel steckt
		{
			WlanAufwecken ();
			if (m_WLAN.Initialize () && m_WLAN.Control ("country %s", g_Zustand.Land)) espnow::Vorbereiten ();
		}
#endif
		m_pNetz = new CNetSubSystem (pIP, pMaske, pRouter, pDNS, "tafflyns-pi", NetDeviceTypeEthernet);
		return m_pNetz->Initialize (FALSE);
	}
#ifdef TAFFLYN_EMULATOR
	wlansuche::Suchen (0);
	m_pNetz = new CNetSubSystem (kIP, kMaske, kIP, kIP, "tafflyns-pi", NetDeviceTypeEthernet);
	return m_bEinrichten && m_pNetz->Initialize ();
#else
	WlanAufwecken ();
	if (!m_WLAN.Initialize () || !m_WLAN.Control ("country %s", g_Zustand.Land)) return FALSE;
	if (m_bEinrichten)
	{
		wlansuche::Suchen (&m_WLAN);
		m_Logger.Write (Von, LogNotice, "Einrichten: WLAN %s, http://192.168.4.1", AP_NAME);
		if (!m_WLAN.CreateOpenNet (AP_NAME, AP_KANAL, FALSE)) return FALSE;
		m_pNetz = new CNetSubSystem (kIP, kMaske, kIP, kIP, "tafflyns-pi", NetDeviceTypeWLAN);
		return m_pNetz->Initialize ();
	}
	espnow::Vorbereiten ();
	m_pNetz = new CNetSubSystem (pIP, pMaske, pRouter, pDNS, "tafflyns-pi", NetDeviceTypeWLAN);
	static char t[4096];
	const unsigned n = DateiLesen (WLAN_DATEI, t, sizeof t);
	return DateiSchreiben (WLAN_KURZ, t, n) && m_pNetz->Initialize (FALSE) && m_WPA.Initialize ();
#endif
}

// CActLED::Blink hält alles an, auch das Netz. Hier kommen die anderen Aufgaben derweil dran
void CKernel::Blinken (unsigned nAn, unsigned nAus)
{
	CAktualisierung::Lebt ();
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
		if (m_Timer.GetUptime () % 30 == 0) m_Logger.Write (Von, LogNotice, "laeuft, %u MB frei, %u Grad", (unsigned) (CMemorySystem::Get ()->GetHeapFreeSpace (HEAP_ANY) / 1048576), m_Takt.GetTemperature ());
		m_Takt.Update ();
		// Nur der Router war weg? Nach vier Minuten, gewollt nach zehn, ohne Besuch noch einmal versuchen
		if ((m_bGescheitert || m_bOhneKabel) && m_Timer.GetUptime () - g_Zustand.nLetzterBesuch > (g_Zustand.nGrund == GrundGewollt ? 600u : 240u)) return;
		// Hat jemand statt des WLANs ein Netzwerkkabel genommen? Dann gibt es nichts mehr einzurichten
		if (!m_bOhneKabel && Verbunden ()) return;
	}
}

void CKernel::Heimnetz (void)
{
	for (unsigned s = 0; !m_pNetz->IsRunning (); s++)
	{
		if (s == 5) DateiWeg (WLAN_KURZ);	// längst gelesen
		if (s >= (m_bKabel ? 45 : 90))
		{
			m_Logger.Write (Von, LogWarning, m_bKabel ? "Am Netzwerkkabel gibt es keine Adresse, versuche das WLAN" : "WLAN nicht erreichbar, oeffne das Einrichtungs-WLAN");
			if (m_bKabel) DateiSchreiben (KABEL_MERKER, "1", 1);
#ifndef TAFFLYN_EMULATOR
			char v[2] = "";
			if (m_bKabel) return;
			if (DateiLesen (WLAN_GUT, v, 1) && *v < '3')	// hier ging es schon einmal: erst zweimal neu versuchen
			{
				v[0]++;
				DateiSchreiben (WLAN_GUT, v, 1);
				m_Logger.Write (Von, LogNotice, "Mit diesem WLAN ging es schon, neuer Versuch");
			}
			else Merken (m_WPA.IsConnected () ? GrundKeineAdresse : GrundKeinWlan);
#endif
			return;
		}
		Blinken (500, 500);
	}
	CString IP;
	m_pNetz->GetConfig ()->GetIPAddress ()->Format (&IP);
	strncpy (g_Zustand.IP, IP, sizeof g_Zustand.IP - 1);
	g_Zustand.bKabel = m_bKabel;
	m_Logger.Write (Von, LogNotice, "Bereit: http://%s und http://tafflyns-pi.local", (const char *) IP);
	new CZeitDienst (m_pNetz);
	CAktualisierung::Starten (m_pNetz);
	CmDNSDaemon::Get ();
	CBruecke::Starten (m_pNetz);
	kabeldienst::Starten ();
	espnow::Starten ();
	badgedienst::Starten ();
	CBesuch::Starten (m_pNetz);
	CEinzug::Starten ();
	CSpeicher::Starten ();
	DateiWeg (WLAN_KURZ);
	if (!m_bKabel) DateiSchreiben (WLAN_GUT, "1", 1);
	datenbank::Starten ();
	CMonitor::Starten (m_pNetz, !m_bKabel);
	takt::Starten ();			// misst mit dem Monitor
	anmeldung::Laden ();
	uhr::Laden ();
	CMeshDienst::Starten (m_pNetz);
	CSprachDienst::Starten (m_pNetz, &m_Interrupt);
	CModulDienst::Starten (m_pNetz);
	CMiniBasis::Starten (m_pNetz);
	CFernabgleich::Starten (m_pNetz);
	CFunkRadio::Starten (m_pNetz);
	CMusikDienst::Starten (m_pNetz);
	CKinoDienst::Starten (m_pNetz);
	new CWeb (m_pNetz);
	while (!g_Zustand.bNeustart) m_Scheduler.Sleep (1), CAktualisierung::Lebt ();
}

void CKernel::Run (void)
{
	if (m_bEinrichten) Einrichten (); else Heimnetz ();
	CProtokoll::Schreiben ();
	m_Scheduler.Sleep (3);			// die letzte Antwort soll noch ankommen
	f_unmount (SD);
}
