// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
#include "web.h"
#include "bruecke.h"
#include "kernel.h"
#include "seite.h"
#include "zustand.h"
#include <circle/cputhrottle.h>
#include <circle/memory.h>
#include <circle/string.h>
#include <circle/util.h>

static int HexWert (char c) { return c >= '0' && c <= '9' ? c - '0' : c >= 'a' && c <= 'f' ? c - 'a' + 10 : c >= 'A' && c <= 'F' ? c - 'A' + 10 : -1; }

// Wert eines Feldes aus name=wert&… FALSE: fehlt, zu lang oder enthält Steuerzeichen
static boolean Feld (const char *pForm, const char *pName, char *pZiel, unsigned nMax)
{
	const unsigned l = strlen (pName);
	for (const char *p = pForm; p && *p; p = strchr (p, '&') ? strchr (p, '&') + 1 : 0)
	{
		if (strncmp (p, pName, l) || p[l] != '=') continue;
		unsigned n = 0;
		for (p += l + 1; *p && *p != '&'; p++)
		{
			int c = (u8) *p;
			if (c == '+') c = ' ';
			else if (c == '%')
			{
				const int a = HexWert (p[1]), b = a < 0 ? -1 : HexWert (p[2]);
				if (b < 0) return FALSE;
				c = a << 4 | b;
				p += 2;
			}
			if (c < 32 || n + 1 >= nMax) return FALSE;
			pZiel[n++] = (char) c;
		}
		pZiel[n] = 0;
		return TRUE;
	}
	return FALSE;
}

static boolean MarkeStimmt (const char *pForm)
{
	char m[33];
	if (!Feld (pForm, "marke", m, sizeof m) || strlen (m) != 32) return FALSE;
	u8 d = 0;
	for (unsigned i = 0; i < 32; i++) d |= m[i] ^ g_Zustand.Marke[i];
	return !d;
}

static THTTPStatus Antwort (const char *pText, u8 *pZiel, unsigned *pLaenge, const char **ppArt, const char *pArt)
{
	const unsigned n = strlen (pText);
	if (n > *pLaenge) return HTTPInternalServerError;
	memcpy (pZiel, pText, n);
	*pLaenge = n;
	*ppArt = pArt;
	return HTTPOK;
}

// Leerer Text heißt: hat geklappt
static const char *Befehl (const char *pPfad, const char *pForm)
{
	static const char Nicht[] = "Das geht gerade nicht.";
	if (!MarkeStimmt (pForm)) return "Bitte die Seite neu laden.";
	if (!strcmp (pPfad, "/wlan"))
	{
		if (!g_Zustand.bEinrichten) return Nicht;	// im Heimnetz könnte sonst jeder die Basis umhängen
		char SSID[33], Wort[64], Land[3];
		if (!Feld (pForm, "ssid", SSID, sizeof SSID) || !SSID[0]) return "Der Name des WLANs fehlt oder ist länger als 32 Zeichen.";
		if (!Feld (pForm, "passwort", Wort, sizeof Wort) || strlen (Wort) < 8) return "Das Passwort hat 8 bis 63 Zeichen.";
		for (const char *p = Wort; *p; p++) if ((u8) *p > 126) return "Umlaute im WLAN-Passwort gehen nicht.";
		if (!Feld (pForm, "land", Land, sizeof Land) || strlen (Land) != 2 || Land[0] < 'A' || Land[0] > 'Z' || Land[1] < 'A' || Land[1] > 'Z') return "Bitte eine gültige Country-ID auswählen.";
		if (!WlanSpeichern (SSID, Wort, Land)) return "Die SD-Karte nimmt nichts an.";
		g_Zustand.bNeustart = TRUE;
		return "";
	}
	CBruecke *pB = CBruecke::Get ();
	if (!pB) return Nicht;
	char t[161];
	if (!strcmp (pPfad, "/koppeln")) return Feld (pForm, "id", t, sizeof t) && pB->Koppeln (t) ? "" : "Diese Brücke antwortet nicht mehr.";
	if (!strcmp (pPfad, "/gleich")) return pB->Bestaetigen () ? "" : Nicht;
	if (!strcmp (pPfad, "/trennen")) return pB->Trennen (), "";
	if (!strcmp (pPfad, "/meldung")) return Feld (pForm, "text", t, sizeof t) && t[0] && pB->Meldung (t) ? "" : "Die Brücke ist nicht verbunden.";
	return Nicht;
}

THTTPStatus CWeb::GetContent (const char *pPfad, const char *, const char *pForm, u8 *pZiel, unsigned *pLaenge, const char **ppArt)
{
	static const char Json[] = "application/json; charset=utf-8", Html[] = "text/html; charset=utf-8";
	g_Zustand.nLetzterBesuch = CTimer::Get ()->GetUptime ();
	if (pForm && *pForm)
	{
		CString A ("{\"fehler\":");
		JsonText (&A, Befehl (pPfad, pForm));
		A.Append ("}");
		return Antwort (A, pZiel, pLaenge, ppArt, Json);
	}
	if (!strcmp (pPfad, "/stand"))
	{
		CString A;
		A.Format ("{\"einrichten\":%s,\"gescheitert\":%s,\"version\":\"" TAFFLYN_VERSION "\",\"ip\":\"%s\",\"seit\":%u,\"warm\":%u,\"speicher\":%u",
			  g_Zustand.bEinrichten ? "true" : "false", g_Zustand.bGescheitert ? "true" : "false", g_Zustand.IP, CTimer::Get ()->GetUptime (),
			  CCPUThrottle::Get ()->GetTemperature (), (unsigned) (CMemorySystem::Get ()->GetHeapFreeSpace (HEAP_ANY) / 1048576));
		if (CBruecke::Get ()) { A.Append (","); CBruecke::Get ()->Json (&A); }
		A.Append ("}");
		return Antwort (A, pZiel, pLaenge, ppArt, Json);
	}
	if (!strcmp (pPfad, "/wesen.svg"))
	{
		if (!(*pLaenge = DateiLesen ("SD:/wesen/basis.svg", pZiel, *pLaenge))) return HTTPNotFound;
		*ppArt = "image/svg+xml";
		return HTTPOK;
	}
	// Im Einrichtungs-WLAN jede Adresse beantworten: So merkt das Handy, dass es sich anmelden soll
	if (!g_Zustand.bEinrichten && strcmp (pPfad, "/") && strcmp (pPfad, "/index.html")) return HTTPNotFound;
	const char *pStelle = strstr (kSeite, "{MARKE}");
	const unsigned n = sizeof kSeite - 1, a = pStelle - kSeite;
	if (n + 32 > *pLaenge) return HTTPInternalServerError;
	memcpy (pZiel, kSeite, a);
	memcpy (pZiel + a, g_Zustand.Marke, 32);
	memcpy (pZiel + a + 32, pStelle + 7, n - a - 7);
	*pLaenge = n - 7 + 32;
	*ppArt = Html;
	return HTTPOK;
}
