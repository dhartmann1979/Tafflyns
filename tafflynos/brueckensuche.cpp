// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
#include "brueckensuche.h"
#include "aktualisieren.h"
#include "wlansuche.h"
#include "zustand.h"
#include <circle/logger.h>
#include <circle/net/httpclient.h>
#include <circle/net/netsubsystem.h>
#include <circle/sched/scheduler.h>
#include <circle/sched/task.h>
#include <circle/string.h>
#include <circle/timer.h>
#include <circle/util.h>
#ifndef TAFFLYN_EMULATOR
#include <wlan/bcm4343.h>
#endif

#define AUFTRAG "SD:/bruecke-auftrag.bin"
#define FUND "SD:/bruecke-fund.bin"
#define AP_NAME "Tafflyns-Bruecke"	// einrichten::netz() in firmware/funkbruecke
#if defined TAFFLYN_LXFUNK && !defined TAFFLYN_H616
#define OHNE_FUNK			// der kleine Linux-Kern kann keinem offenen WLAN beitreten
#endif

namespace brueckensuche
{
static const char Von[] = "brsuche";
struct TAuftrag { char Art[4]; char Name[33]; char Wort[64]; };
#ifdef TAFFLYN_EMULATOR			// dort steht die nachgebaute Brücke auf dem PC
static const u8 kBruecke[] = {10, 0, 2, 2}, kIch[] = {10, 0, 2, 15};
static const u16 kPort = 18079;
#else
static const u8 kBruecke[] = {192, 168, 4, 1}, kIch[] = {192, 168, 4, 200};	// sie verteilt ab .2 aufwärts
static const u16 kPort = 80;
#endif
static const u8 kMaske[] = {255, 255, 255, 0};

static boolean WlanWort (char *pZiel);
boolean Kann (void)
{
#ifdef OHNE_FUNK
	return FALSE;
#else
	return TRUE;
#endif
}

void WlanName (char *pZiel)
{
	TAuftrag A;
	*pZiel = 0;
	if (g_Zustand.Zuletzt[0] && WlanWort (A.Wort)) strcpy (pZiel, g_Zustand.Zuletzt);
	memset (&A, 0, sizeof A);
}

boolean Wlan (char *pName, char *pWort)
{
	if (!g_Zustand.Zuletzt[0] || !WlanWort (pWort)) return FALSE;
	strcpy (pName, g_Zustand.Zuletzt);
	return TRUE;
}

// Das Passwort aus wlan.conf. Von Hand geschrieben kann dort statt dessen der fertige Schlüssel stehen, den nimmt die Brücke nicht
static boolean WlanWort (char *pZiel)
{
	static char t[4096];
	const unsigned n = DateiLesen ("SD:/wlan.conf", t, sizeof t - 1);
	t[n] = 0;
	boolean bGut = FALSE;
	for (const char *p = t; (p = strstr (p, "psk=\"")); p += 5)
	{
		if (p > t && p[-1] != ' ' && p[-1] != '\t' && p[-1] != '\n') continue;
		const char *a = p + 5, *e = 0;
		for (const char *q = a; *q && *q != '\n' && *q != '\r'; q++) if (*q == '"') e = q;	// wie wpa_supplicant bis zum letzten in der Zeile
		if (e && e - a >= 8 && e - a <= 63) memcpy (pZiel, a, e - a), pZiel[e - a] = 0, bGut = TRUE;
		break;
	}
	memset (t, 0, sizeof t);
	return bGut;
}

const char *Beauftragen (const char *pName, const char *pPasswort)
{
	TAuftrag A;
	memset (&A, 0, sizeof A);
	memcpy (A.Art, "TBA1", 4);
	if (!Kann ()) return "Mir fehlt hier der Funk dafür.";
	if (CAktualisierung::Probe ()) return "Gerade läuft eine neue Fassung zur Probe. Versuch es in ein paar Minuten noch einmal.";
	if (*pName)
	{
		if (strlen (pName) > 32) return "Der Name des WLANs ist länger als 32 Zeichen.";
		if (strlen (pPasswort) < 8 || strlen (pPasswort) > 63) return "Das Passwort hat 8 bis 63 Zeichen.";
		for (const char *p = pPasswort; *p; p++) if ((u8) *p < 32 || (u8) *p > 126) return "Umlaute im WLAN-Passwort gehen nicht.";
		strcpy (A.Name, pName), strcpy (A.Wort, pPasswort);
	}
	else
	{
		if (!g_Zustand.Zuletzt[0] || !WlanWort (A.Wort)) return "Ich kenne dein WLAN nicht. Gib Name und Passwort ein.";
		strcpy (A.Name, g_Zustand.Zuletzt);
	}
	DateiWeg (FUND);
	const boolean bGut = DateiSchreiben (AUFTRAG, &A, sizeof A);
	memset (&A, 0, sizeof A);
	return bGut ? "" : "Die SD-Karte nimmt nichts an.";
}

boolean Faellig (void) { return DateiDa (AUFTRAG); }

boolean Ergebnis (TErgebnis *pZiel)
{
	const boolean bDa = DateiLesen (FUND, pZiel, sizeof *pZiel) == sizeof *pZiel && !memcmp (pZiel->Art, "TBF1", 4);
	if (bDa) DateiWeg (FUND);
	return bDa;
}

const char *Text (u8 nLage)
{
	switch (nLage)
	{
	case NichtDa: return "Ich habe in der Nähe keine Funkbrücke gefunden, die eingerichtet werden möchte.";
	case Zu: return "Diese Funkbrücke hat noch ein Passwort in ihrem Einrichtungs-WLAN. Sie braucht zuerst eine neuere Firmware.";
	case NichtHinein: return "Ich sehe eine Funkbrücke, erreiche sie aber nicht. Stell sie näher zu mir.";
	case Abgelehnt: return "Die Funkbrücke hat die WLAN-Daten nicht angenommen.";
	case Passwort: return "Der Router lässt die Funkbrücke nicht hinein. Stimmt das WLAN-Passwort?";
	case WlanFehlt: return "Die Funkbrücke findet dein WLAN nicht. Sie braucht 2,4 GHz und darf nicht zu weit vom Router stehen.";
	case Uebergeben: case Drin: return "Die Funkbrücke hat dein WLAN bekommen, meldet sich hier aber nicht.";
	default: return "Mein eigener Funk startet gerade nicht. Zieh kurz mein Kabel ab und steck es wieder ein.";
	}
}

// Antwort als Text, FALSE: niemand da oder eine Fehlermeldung
static boolean Frage (const u8 *pIP, const char *pPfad, const char *pForm, char *pAntwort, unsigned nMax)
{
	CIPAddress IP (pIP);
	CString Name;
	IP.Format (&Name);			// die Seite der Brücke nimmt Änderungen nur unter ihrer eigenen Adresse an
	CHTTPClient H (CNetSubSystem::Get (), IP, kPort, Name);
	unsigned n = nMax - 1;
	const THTTPStatus S = pForm ? H.Post (pPfad, (u8 *) pAntwort, &n, pForm) : H.Get (pPfad, (u8 *) pAntwort, &n);
	pAntwort[S == HTTPOK ? n : 0] = 0;
	return S == HTTPOK;
}

boolean Bestaetigen (const u8 *pIP, unsigned nZahl)
{
	static char t[4096];
	CString Z;
	Z.Format ("\"zahl\":\"%06u\"", nZahl);
	if (!Frage (pIP, "/stand", 0, t, sizeof t) || !strstr (t, Z)) return FALSE;
	Z.Format ("zahl=%06u&ja=1", nZahl);
	return Frage (pIP, "/bestaetigen", Z, t, sizeof t) && strstr (t, "\"fehler\":\"\"");
}

#ifndef OHNE_FUNK
static TErgebnis s_E;
static void Melden (u8 nLage) { s_E.nLage = nLage; DateiSchreiben (FUND, &s_E, sizeof s_E); }

static void Feld (CString *pZiel, const char *pName, const char *pWert)
{
	pZiel->Append (pName);
	for (; *pWert; pWert++) { CString Z; Z.Format ("%%%02x", (unsigned) (u8) *pWert); pZiel->Append (Z); }
}

// In einer eigenen Aufgabe: Ist die Brücke plötzlich fort, hängt eine Anfrage lange, und dann soll es trotzdem weitergehen
class CGespraech : public CTask
{
public:
	CGespraech (TAuftrag *pA) : m_pA (pA) { SetName ("brsuche"); }
	void Run (void) override { Reden (); s_bFertig = TRUE; }
	static volatile boolean s_bFertig;
private:
	void Reden (void)
	{
		static char t[12000];
		boolean bDa = FALSE;
		for (unsigned i = 0; i < 4 && !(bDa = Frage (kBruecke, "/stand", 0, t, sizeof t)); i++) CScheduler::Get ()->MsSleep (1000);
		if (!bDa) return;
		if (!strstr (t, "\"einrichten\":true")) return Melden (Abgelehnt);
		CString F;
		Feld (&F, "ssid=", m_pA->Name), Feld (&F, "&passwort=", m_pA->Wort), Feld (&F, "&land=", g_Zustand.Land);
		const boolean bAn = Frage (kBruecke, "/wlan", F, t, sizeof t);
		if (bAn && !strstr (t, "\"fehler\":\"\"")) return Melden (Abgelehnt);
		if (!bAn) return;
		Melden (Uebergeben);
		CLogger::Get ()->Write (Von, LogNotice, "WLAN uebergeben");
		// Klappt es, wechselt sie den Kanal, und wir hören oft nichts mehr. Nur ein klares Nein zählt, und auch das erst beim dritten Mal
		for (unsigned i = 0, nWort = 0, nWeg = 0; i < 20; i++)
		{
			CScheduler::Get ()->MsSleep (1500);
			if (!Frage (kBruecke, "/stand", 0, t, sizeof t)) return;
			if (strstr (t, "\"zustand\":\"verbunden\"")) return Melden (Drin);
			nWort = strstr (t, "\"zustand\":\"falsches_passwort\"") ? nWort + 1 : 0;
			nWeg = strstr (t, "\"zustand\":\"nicht_gefunden\"") ? nWeg + 1 : 0;
			if (nWort >= 3) return Melden (Passwort);
			if (nWeg >= 3) return Melden (WlanFehlt);
		}
	}
	TAuftrag *m_pA;
};
volatile boolean CGespraech::s_bFertig = FALSE;

static void Warten (unsigned nSekunden, boolean (*pFertig) (void))
{
	for (unsigned i = 0; i < nSekunden * 5 && !(*pFertig) (); i++) CScheduler::Get ()->MsSleep (200), CAktualisierung::Lebt ();
}
#endif

void Ausfuehren (CBcm4343Device *pFunk)
{
#ifndef OHNE_FUNK
	static TAuftrag A;
	const boolean bAuftrag = DateiLesen (AUFTRAG, &A, sizeof A) == sizeof A && !memcmp (A.Art, "TBA1", 4);
	DateiWeg (AUFTRAG);		// zuerst: Geht etwas schief, startet TafflynOS danach ganz normal
	if (!bAuftrag) return;
	memset (&s_E, 0, sizeof s_E);
	memcpy (s_E.Art, "TBF1", 4);
	Melden (Funk);
#ifdef TAFFLYN_EMULATOR
	(void) pFunk;
	static const u8 kID[] = {0x24, 0x6F, 0x28, 1, 2, 4};
	memcpy (s_E.ID, kID, 6);
	const TNetDeviceType Weg = NetDeviceTypeEthernet;
#else
	if (!pFunk) return;
	Melden (NichtDa);
	int nArt = -1;
	for (unsigned i = 0; i < 2 && nArt < 0; i++) wlansuche::Suchen (pFunk), nArt = wlansuche::ArtVon (AP_NAME);
	if (nArt < 0) return;
	if (nArt != wlansuche::Offen) return Melden (Zu);
	Melden (NichtHinein);
	boolean bDrin = FALSE;
	for (unsigned i = 0; i < 3 && !(bDrin = pFunk->JoinOpenNet (AP_NAME)); i++) CScheduler::Get ()->MsSleep (1000);
	if (!bDrin) return;
	const TNetDeviceType Weg = NetDeviceTypeWLAN;
#endif
	CNetSubSystem *pNetz = new CNetSubSystem (kIch, kMaske, kBruecke, kBruecke, "tafflyns-pi", Weg);
	if (!pNetz->Initialize (FALSE)) return;
	Warten (15, [] () -> boolean { return CNetSubSystem::Get ()->IsRunning (); });
	if (!pNetz->IsRunning ()) return;
#ifndef TAFFLYN_EMULATOR
	pFunk->GetBSSID ()->CopyTo (s_E.ID);	// die Adresse ihres eigenen WLANs, ihre Kennung ist die davor (ESP-IDF, vier Adressen je Chip)
	s_E.ID[5]--;
	Melden (NichtHinein);
#endif
	new CGespraech (&A);
	Warten (75, [] () -> boolean { return CGespraech::s_bFertig; });
	CLogger::Get ()->Write (Von, LogNotice, "Fertig, Lage %u", (unsigned) s_E.nLage);
	memset (&A, 0, sizeof A);
#ifndef TAFFLYN_EMULATOR
	pFunk->Control ("disassoc 3");
#endif
#else
	(void) pFunk;
	DateiWeg (AUFTRAG);
#endif
}
}
