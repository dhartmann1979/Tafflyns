// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
#include "web.h"
// Eine Seite, wie einbetten.py sie in den Kernel legt: gepackt (Deflate ohne Kopf), dazu Länge und Prüfsumme des Textes. nMarke: Stelle für die Marke, -1 = keine
struct TSeite { const u8 *p; unsigned n, nText; int nMarke; u32 nPruef; };
#include "aktualisieren.h"
#include "anmeldung.h"
#include "anmelden.h"
#include "senderbildseite.h"
#include "ansichtenseite.h"
#include "besuch.h"
#include "bruecke.h"
#include "espnow.h"
#include "kabeldienst.h"
#include "einzug.h"
#include "kernel.h"
#include "funkland.h"
#include "funkkarte.h"
#include "badgedienst.h"
#include "updateliste.h"
#include "hinweise.h"
#include "badgeseite.h"
#include "updateseite.h"
#include "ledspielseite.h"
#include "neuesseite.h"
#include "matrixdienst.h"
#include "fernabgleich.h"
#include "minibasis.h"
#include "matrixuhr.h"
#include "mesh/tafflynmesh.h"
#include "datenbank.h"
#include "einstellung.h"
#include "meshdienst.h"
#include "monitor.h"
#include "takt.h"
#include "uhrdienst.h"
#include "monitorseite.h"
#include "weltseite.h"
#include "kinoseite.h"
#include "musikseite.h"
#include "kinodienst.h"
#include "lager.h"
#include "lernen.h"
#include "musikdienst.h"
#include "speicher.h"
#include "stammbaum.h"
#include "daten/packen.h"
#include "chronik.h"
#include "stammbaumseite.h"
#include "tafflynsseite.h"
#include "postseite.h"
#include "postdienst.h"
#include "zuhoeren.h"
#include "systemseite.h"
#include "moduldienst.h"
#include "modulschalter.h"
#include "modulseite.h"
#include "seite.h"
#include "sprachdienst.h"
#include "sprachseite.h"
#include "wlansuche.h"
#include "zustand.h"
#include <circle/cputhrottle.h>
#include <circle/machineinfo.h>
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

static boolean Zugelassen (const char *m)
{
	if (strlen (m) != 32) return FALSE;
	if (!g_Zustand.bEinrichten) return anmeldung::Gilt (m);
	u8 d = 0;
	for (unsigned i = 0; i < 32; i++) d |= m[i] ^ g_Zustand.Marke[i];
	return !d;
}
static boolean MarkeStimmt (const char *pForm) { char m[33]; return Feld (pForm, "marke", m, sizeof m) && Zugelassen (m); }

const char CWeb::s_Ohne[1] = "";
static const char Html[] = "text/html; charset=utf-8", Skript[] = "text/javascript; charset=utf-8";

// Schickt eine Seite aus dem Kernel, wenn der Browser sie nicht schon hat. pVor: Text davor, nur bei Skripten. Beim Einrichten kommt die Marke
// hinein, die jede Änderung nennen muss. Im Heimnetz fehlt sie, dort gilt der Zugang aus der Anmeldung
THTTPStatus CWeb::Seite (const TSeite &S, u8 *pZiel, unsigned *pLaenge, const char **ppArt, const char *pVor)
{
	const unsigned nVor = strlen (pVor), nMarke = g_Zustand.bEinrichten && S.nMarke >= 0 ? 32 : 0, nAlle = nVor + S.nText + nMarke;
	u8 *z = pZiel;
	*ppArt = pVor == s_Ohne ? Html : Skript;
	if (m_bAcceptGzip && !nMarke && nVor < 65536)	// Kopf, pVor ungepackt, dann der fertige Strom
	{
		static const u8 kKopf[10] = {0x1F, 0x8B, 8, 0, 0, 0, 0, 0, 0, 0xFF};
		if (nVor + S.n + 23 > *pLaenge) return HTTPInternalServerError;
		memcpy (z, kKopf, 10), z += 10;
		if (nVor) *z++ = 0, *z++ = nVor, *z++ = nVor >> 8, *z++ = ~nVor, *z++ = ~nVor >> 8, memcpy (z, pVor, nVor), z += nVor;
		memcpy (z, S.p, S.n), z += S.n;
		const u32 c = nVor ? packen::crcDahinter (packen::crc ((const u8 *) pVor, nVor), S.nPruef, S.nText) : S.nPruef;
		for (unsigned i = 0; i < 4; i++) *z++ = c >> 8 * i;
		for (unsigned i = 0; i < 4; i++) *z++ = nAlle >> 8 * i;
		if (!g_Zustand.bEinrichten) m_nEntityTag = c ? c : 1;
		m_bContentGzip = TRUE;
		*pLaenge = z - pZiel;
		return HTTPOK;
	}
	if (nAlle > *pLaenge) return HTTPInternalServerError;
	memcpy (z, pVor, nVor), z += nVor;
	if (!packen::strom (S.p, S.n, z, S.nText)) return HTTPInternalServerError;
	if (nMarke) memmove (z + S.nMarke + 32, z + S.nMarke, S.nText - S.nMarke), memcpy (z + S.nMarke, g_Zustand.Marke, 32);
	*pLaenge = nAlle;
	if (!g_Zustand.bEinrichten) Kennen (pZiel, nAlle);
	return HTTPOK;
}
// Damit der Browser nicht noch einmal holt, was er schon hat. Im Einrichtungs-WLAN nie: Dort heißt jede Adresse gleich
void CWeb::Kennen (const u8 *p, unsigned n) { const u32 c = packen::crc (p, n); m_nEntityTag = c ? c : 1; }
// Von der SD-Karte, ganz
THTTPStatus CWeb::Datei (const char *pDatei, const char *pArt, u8 *pZiel, unsigned *pLaenge, const char **ppArt)
{
	if (!(*pLaenge = DateiLesen (pDatei, pZiel, *pLaenge))) return HTTPNotFound;
	if (!g_Zustand.bEinrichten) Kennen (pZiel, *pLaenge);
	*ppArt = pArt;
	return HTTPOK;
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
static const char *Befehl (const char *pPfad, const char *pForm, char *pAntwort)
{
	static const char Nicht[] = "Das geht gerade nicht.";
	if (!g_Zustand.bEinrichten && !strcmp (pPfad, "/anmelden"))
	{
		char Wort[64], Name[25], Neu[2];
		if (!Feld (pForm, "passwort", Wort, sizeof Wort)) return "Das Passwort hat höchstens 63 Zeichen.";
		if (!Feld (pForm, "geraet", Name, sizeof Name)) strcpy (Name, "Gerät");
		if (Feld (pForm, "neu", Neu, sizeof Neu))
		{
			const char *pFehler = anmeldung::Setzen (Wort);
			if (*pFehler) return pFehler;
		}
		return anmeldung::Anmelden (Wort, Name, pAntwort);
	}
	if (!MarkeStimmt (pForm)) return g_Zustand.bEinrichten ? "Bitte die Seite neu laden." : "Melde dich zuerst an.";
	if (!strcmp (pPfad, "/neustart") && !g_Zustand.bEinrichten) return g_Zustand.bNeustart = TRUE, "";
	if (!strcmp (pPfad, "/neu-einrichten")) return NochmalEinrichten (), "";	// auch „Noch einmal suchen“ beim Einrichten
	if (!strcmp (pPfad, "/abmelden"))
	{
		char n[4];
		return Feld (pForm, "nr", n, sizeof n) && *n >= '0' && *n <= '9' && anmeldung::Entfernen (n[1] ? (*n - '0') * 10 + n[1] - '0' : *n - '0') ? "" : Nicht;
	}
	if (!g_Zustand.bEinrichten && !strncmp (pPfad, "/uhr-", 5))	// Smartwatch
	{
		char u[9];
		if (!strcmp (pPfad, "/uhr-ja")) return Feld (pForm, "zahl", u, sizeof u) && uhr::Bestaetigen (u) ? "" : "Diese Anfrage gibt es nicht mehr. Beginne an der Uhr noch einmal.";
		if (!strcmp (pPfad, "/uhr-nein")) return uhr::Ablehnen (), "";
		return !strcmp (pPfad, "/uhr-weg") && Feld (pForm, "id", u, sizeof u) && uhr::Entfernen (u) ? "" : Nicht;
	}
	CSprachDienst *pS = CSprachDienst::Get ();
	if (pS && !strncmp (pPfad, "/sprache-", 9))
	{
		const char *a = pPfad + 9;
		static char x[4][400];
		if (!strcmp (a, "frage")) return Feld (pForm, "text", x[0], sizeof x[0]) && x[0][0] ? pS->Fragen (x[0], Feld (pForm, "laut", x[1], sizeof x[1]) && *x[1] == '1') : "Die Frage fehlt oder ist zu lang.";
		if (!strcmp (a, "zuhoeren")) return pS->Zuhoeren ();
		if (!strcmp (a, "lernen")) return pS->Lernen ();
		if (!strcmp (a, "stop")) return pS->Stop (), "";
		if (!strcmp (a, "mikrofon")) return Feld (pForm, "an", x[0], sizeof x[0]) ? pS->Mikrofon (*x[0] == '1') : Nicht;
		if (!strcmp (a, "google")) return Feld (pForm, "code", x[0], sizeof x[0]) ? pS->GoogleCode (x[0]) : Nicht;
		if (!strcmp (a, "setzen"))
		{
			static const char *const F[] = {"teil", "url", "modell", "schluessel"};
			for (unsigned i = 0; i < 4; i++) if (!Feld (pForm, F[i], x[i], sizeof x[i])) return "Angaben fehlen oder sind zu lang.";
			return pS->Setzen (x[0], x[1], x[2], x[3]);
		}
		return Nicht;
	}
	if (CMusikDienst::Get () && !strncmp (pPfad, "/musik-", 7)) return CMusikDienst::Get ()->Befehl (pPfad + 7, pForm, Feld, pAntwort);
	if (CKinoDienst::Get () && !strncmp (pPfad, "/kino-", 6)) return CKinoDienst::Get ()->Befehl (pPfad + 6, pForm, Feld);
	if (CModulDienst::Get () && !strncmp (pPfad, "/modul-", 7)) return CModulDienst::Get ()->Befehl (pPfad + 7, pForm, Feld);
	if (CMiniBasis::Get () && !strncmp (pPfad, "/mini-", 6) && !g_Zustand.bEinrichten) return CMiniBasis::Get ()->Befehl (pPfad + 6, pForm, Feld);
	if (CFernabgleich::Get () && !strncmp (pPfad, "/basen-", 7) && !g_Zustand.bEinrichten) return CFernabgleich::Get ()->Befehl (pPfad + 7, pForm, Feld);
	if (!strncmp (pPfad, "/post-", 6) && !g_Zustand.bEinrichten) return postdienst::Befehl (pPfad + 6, pForm, Feld);
	if (!g_Zustand.bEinrichten && (!strcmp (pPfad, "/lernen-holen") || !strcmp (pPfad, "/nachschlagen-jetzt")))
	{
		char ID[12];
		if (!Feld (pForm, "id", ID, sizeof ID)) return Nicht;
		return pPfad[1] == 'l' ? lernen::Holen (strtoul (ID, 0, 10)) : lernen::Suchen (strtoul (ID, 0, 10));
	}
	if (!strncmp (pPfad, "/matrixuhr-", 11) && !g_Zustand.bEinrichten) return matrixdienst::Befehl (pPfad + 11, pForm, Feld);
	if (!strcmp (pPfad, "/update-geraet") && !g_Zustand.bEinrichten)
	{
		char Art[12], ID[24] = "";
		if (!Feld (pForm, "art", Art, sizeof Art)) return Nicht;
		Feld (pForm, "id", ID, sizeof ID);
		return updateliste::Befehl (Art, ID);
	}
	if (!strncmp (pPfad, "/badge-", 7) && !g_Zustand.bEinrichten) return badgedienst::Befehl (pPfad + 7, pForm, Feld);
	if (!strcmp (pPfad, "/sicherung-holen"))	// auch beim Einrichten
	{
		char Tag[12];
		if (!Feld (pForm, "tag", Tag, sizeof Tag)) return Nicht;
		const char *f = datenbank::Zurueckholen (Tag);
		if (!*f) g_Zustand.bNeustart = TRUE;
		return f;
	}
	if (!strcmp (pPfad, "/wlan"))
	{
		if (!g_Zustand.bEinrichten) return Nicht;	// im Heimnetz könnte sonst jeder die Basis umhängen
		char SSID[33], Wort[64];
		if (!Feld (pForm, "ssid", SSID, sizeof SSID) || !SSID[0]) return "Der Name des WLANs fehlt oder ist länger als 32 Zeichen.";
		if (!Feld (pForm, "passwort", Wort, sizeof Wort) || strlen (Wort) < 8) return "Das Passwort hat 8 bis 63 Zeichen.";
		for (const char *p = Wort; *p; p++) if ((u8) *p > 126) return "Umlaute im WLAN-Passwort gehen nicht.";
		tafflyn::Netzadresse N;
		char Land[3];
		if (!Feld (pForm, "land", Land, sizeof Land) || !tafflyn::landGueltig (Land)) return "Wähle dein Land aus.";
		char a[4][16] = {};
		if (Feld (pForm, "fest", a[0], sizeof a[0]) && a[0][0] == '1')
		{
			static const char *const F[] = {"ip", "maske", "router", "dns"};
			for (unsigned i = 0; i < 4; i++) if (!Feld (pForm, F[i], a[i], sizeof a[i])) return "Eine der Adressen ist zu lang.";
			const char *pFehler = tafflyn::netzadressePruefen (N, a[0], a[1], a[2], a[3]);
			if (*pFehler) return pFehler;
		}
		if (!NetzSpeichern (N) || !WlanSpeichern (SSID, Wort, Land)) return "Die SD-Karte nimmt nichts an.";
		g_Zustand.bNeustart = TRUE;
		return "";
	}
	if (!g_Zustand.bEinrichten && !strncmp (pPfad, "/system-", 8))
	{
		const char *a = pPfad + 8;
		static char w[2][64];
		if (!strcmp (a, "erweitern")) return CSpeicher::Get () ? CSpeicher::Get ()->Erweitern () : Nicht;
		if (!strcmp (a, "auto"))
		{
			const char *f = Feld (pForm, "an", w[0], sizeof w[0]) ? einstellung::SetzeAuto (*w[0] == '1') : Nicht;
			if (!*f && CModulDienst::Get ()) CModulDienst::Get ()->Geschaltet ("updates");
			return f;
		}
		if (!strcmp (a, "welt")) return Feld (pForm, "gemalt", w[0], sizeof w[0]) ? einstellung::SetzeWelt (*w[0] == '1') : Nicht;
		if (!strcmp (a, "takt"))
		{
			if (!Feld (pForm, "von", w[0], sizeof w[0]) || !Feld (pForm, "bis", w[1], sizeof w[1])) return Nicht;
			return takt::Setzen (atoi (w[0]), atoi (w[1]));
		}
		if (!strcmp (a, "pflege"))
		{
			char An[2];
			return Feld (pForm, "an", An, sizeof An) && Feld (pForm, "tag", w[0], sizeof w[0]) && Feld (pForm, "stunde", w[1], sizeof w[1]) ? datenbank::PflegeSetzen (*An == '1', atoi (w[0]), atoi (w[1])) : Nicht;
		}
		if (!strcmp (a, "pflege-jetzt")) return datenbank::PflegeJetzt (), "";
		if (!strcmp (a, "sichern")) return datenbank::Sichern () ? "" : "Die Sicherung hat nicht geklappt. Ist die SD-Karte voll?";
		if (!strcmp (a, "zeitserver"))
		{
			if (!Feld (pForm, "name", w[0], sizeof w[0])) return "Der Name ist zu lang.";
			const char *f = einstellung::SetzeZeitserver (w[0]);
			if (!*f) CZeitDienst::Sofort ();
			return f;
		}
		if (!strcmp (a, "uhr")) return CZeitDienst::Sofort (), "";
		if (!strcmp (a, "passwort"))
		{
			char m[33];
			if (!Feld (pForm, "alt", w[0], sizeof w[0]) || !Feld (pForm, "neu", w[1], sizeof w[1]) || !Feld (pForm, "marke", m, sizeof m)) return "Das Passwort hat höchstens 63 Zeichen.";
			return anmeldung::Aendern (w[0], w[1], m);
		}
		if (!strcmp (a, "aus")) return g_Zustand.bAus = TRUE, g_Zustand.bNeustart = TRUE, "";
		if (!strcmp (a, "zuruecksetzen"))
		{
			if (!Feld (pForm, "sicher", w[0], sizeof w[0]) || strcmp (w[0], "ja")) return Nicht;
			if (!einstellung::Zuruecksetzen ()) return "Die SD-Karte nimmt nichts an.";
			return g_Zustand.bNeustart = TRUE, "";
		}
		return Nicht;
	}
	if (CAktualisierung *pA = CAktualisierung::Get ())
	{
		if (!strcmp (pPfad, "/nachsehen")) { pA->Nachsehen (); if (CBruecke::Get ()) CBruecke::Get ()->Nachsehen (); return ""; }
		if (!strcmp (pPfad, "/trotzdem")) return pA->Trotzdem ();
		if (!strcmp (pPfad, "/vorversion")) return pA->Zurueck ();
		if (!strcmp (pPfad, "/firmware-aufraeumen")) return pA->Raeume (), "";
	}
	CBruecke *pB = CBruecke::Get ();
	if (!pB) return Nicht;
	char t[161];
	if (!strcmp (pPfad, "/koppeln")) return Feld (pForm, "id", t, sizeof t) && pB->Koppeln (t) ? "" : "Diese Brücke antwortet nicht mehr.";
	if (!strcmp (pPfad, "/bruecke-holen"))
	{
		char Name[33] = "", Wort[64] = "";
		if (strstr (pForm, "ssid=") && (!Feld (pForm, "ssid", Name, sizeof Name) || !Name[0] || !Feld (pForm, "passwort", Wort, sizeof Wort))) return "Name oder Passwort des WLANs sind zu lang oder fehlen.";
		return pB->Holen (Name, Wort);
	}
	if (!strcmp (pPfad, "/gleich")) return pB->Bestaetigen () ? "" : Nicht;
	if (!strcmp (pPfad, "/bekannt"))
	{
		char Zahl[6], Ja[2];
		if (!Feld (pForm, "id", t, sizeof t) || !Feld (pForm, "zahl", Zahl, sizeof Zahl) || !Feld (pForm, "ja", Ja, sizeof Ja)) return Nicht;
		return pB->Bekannt (strtoul (t, 0, 10), strtoul (Zahl, 0, 10), *Ja == '1'), "";
	}
	if (!strcmp (pPfad, "/fern"))		// Antwort: Nummer für /fern-stand
	{
		char Was[4];
		static char Auftrag[601];
		if (!Feld (pForm, "id", t, sizeof t) || !Feld (pForm, "was", Was, sizeof Was) || !Feld (pForm, "auftrag", Auftrag, sizeof Auftrag)) return Nicht;
		if (!strcmp (Auftrag, "werkseinstellungen")) return Nicht;	// das geht nur am Tafflyn selbst
		if (atoi (Was) == 7 || atoi (Was) == 10 || atoi (Was) == 17) return Nicht;	// das macht nur der Einzug, sonst wäre das Tafflyn verloren. 10: Das Tagebuch holt lernen.cpp
		const u32 nID = strtoul (t, 0, 10);
		CBesuch *pG = CBesuch::Get ();
		const boolean bBadge = badgedienst::Kennt (nID);	// auf einem runden Badge
		if (bBadge && atoi (Was) != 1 && atoi (Was) != 6) return "Das geht auf dem Badge nicht.";
		const boolean bGast = pG && pG->Pflegbar (nID);	// lebt in der Tafflyns-App
		if (bGast && ((atoi (Was) != 1 && atoi (Was) != 6) || strlen (Auftrag) > CBesuch::AngabenMax)) return "Das geht nur in der App.";
		const unsigned nNr = bBadge ? badgedienst::Fern (nID, atoi (Was), Auftrag) : bGast ? pG->Pflege (nID, atoi (Was), Auftrag, strlen (Auftrag)) : pB->Fern (nID, atoi (Was), Auftrag, strlen (Auftrag));
		CString N;
		N.Format ("%u", nNr);
		strcpy (pAntwort, N);
		return nNr ? "" : bGast || bBadge ? "Gerade ist viel los. Versuch es gleich noch einmal." : "Die Funkbrücke ist gerade nicht verbunden.";
	}
	if (!strcmp (pPfad, "/einzug"))		// Tafflyn eines Geräts zieht in Tafflyns Welt
		return Feld (pForm, "id", t, sizeof t) && CEinzug::Get () ? CEinzug::Get ()->Bitte (strtoul (t, 0, 10)) : Nicht;
	if (!strcmp (pPfad, "/einzug-klar"))	// der Mensch hat am Gerät nachgesehen
	{
		char Weg[2];
		return Feld (pForm, "wer", t, sizeof t) && Feld (pForm, "weg", Weg, sizeof Weg) && CEinzug::Get () ? CEinzug::Get ()->Klaere (strtoul (t, 0, 10), *Weg == '1') : Nicht;
	}
	if (!strcmp (pPfad, "/zurueckholen") || !strcmp (pPfad, "/bleibt-doch"))	// aus Tafflyns Welt auf ein leeres Gerät oder in die App
	{
		if (!Feld (pForm, "wer", t, sizeof t) || !CEinzug::Get ()) return Nicht;
		return pPfad[1] == 'z' ? CEinzug::Get ()->Zurueck (strtoul (t, 0, 10)) : CEinzug::Get ()->BleibtDoch (strtoul (t, 0, 10));
	}
	if (!strcmp (pPfad, "/bruecke-neustart")) return pB->Neustart (FALSE) ? "" : "Die Brücke ist nicht verbunden.";
	if (!strcmp (pPfad, "/bruecke-licht"))	// Animationen auf Ring oder Streifen, wahl = Art + 8 x Farbe (ledspiel.hpp)
	{
		static const char *const Namen[] = {"update", "abgleich", "umzug", "probe"};
		u8 w[4];
		for (unsigned i = 0; i < 4; i++)
		{
			if (!Feld (pForm, Namen[i], t, sizeof t)) return Nicht;
			const unsigned long v = strtoul (t, 0, 10);
			if (i < 3 ? v > 255 || (v & 7) > 4 || v >> 3 > 9 : v > 3) return Nicht;
			w[i] = (u8) v;
		}
		return pB->Licht (w, w[3]) ? "" : "Die Brücke ist nicht verbunden.";
	}
	if (!strcmp (pPfad, "/espnow")) return Feld (pForm, "an", t, sizeof t) ? espnow::Schalten (*t == '1') : Nicht;
	if (!strcmp (pPfad, "/espnow-messen")) return espnow::Messen ();
	if (!strcmp (pPfad, "/bruecke-retten")) return kabeldienst::Retten ();
	if (!strcmp (pPfad, "/bruecke-werk")) return pB->Neustart (TRUE) ? "" : "Die Brücke ist nicht verbunden.";
	if (!strcmp (pPfad, "/trennen")) return pB->Trennen (), "";
	if (!strcmp (pPfad, "/aufnehmen")) return Feld (pForm, "id", t, sizeof t) ? pB->Aufnehmen (strtoul (t, 0, 10)) : Nicht;
	if (!strcmp (pPfad, "/meldung")) return Feld (pForm, "text", t, sizeof t) && t[0] && pB->Meldung (t) ? "" : "Die Brücke ist nicht verbunden.";
	CMeshDienst *pM = CMeshDienst::Get ();
	if (!pM) return Nicht;
	if (!strcmp (pPfad, "/mesh-modem"))
	{
		char Port[6], Token[33];
		unsigned nPort = 0;
		if (!Feld (pForm, "ip", t, sizeof t) || !Feld (pForm, "port", Port, sizeof Port) || !Feld (pForm, "token", Token, sizeof Token)) return "Angaben fehlen oder sind zu lang.";
		for (const char *p = Port; *p >= '0' && *p <= '9'; p++) nPort = nPort * 10 + *p - '0';
		return pM->Modem (t, nPort, Token) ? "" : "Adresse oder Port stimmt nicht.";
	}
	if (!strcmp (pPfad, "/mesh-modem-neu"))
	{
		char IP[16];
		if (!Feld (pForm, "ip", IP, sizeof IP)) IP[0] = 0;
		return pM->ModemErneuern (Feld (pForm, "passwort", t, 65) ? t : "", IP);
	}
	if (!strcmp (pPfad, "/mesh-observer") || !strcmp (pPfad, "/mesh-modul"))
	{
		Observer::Wahl w;
		char Port[6];
		if (!Feld (pForm, "host", w.ziel.host, sizeof w.ziel.host)) return "Der Server fehlt oder ist zu lang.";
		for (const char *p = w.ziel.host; *p; p++) if (!strchr ("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789.-", *p)) return "Der Server ist ein Name oder eine IP-Adresse, ohne Leerzeichen und ohne „https“.";
		if (w.ziel.host[0])
		{
			if (!Feld (pForm, "port", Port, sizeof Port) || !Feld (pForm, "nutzer", w.ziel.nutzer, sizeof w.ziel.nutzer) || !Feld (pForm, "passwort", w.ziel.passwort, sizeof w.ziel.passwort)) return "Angaben fehlen oder sind zu lang.";
			unsigned nPort = 0;
			for (const char *p = Port; *p >= '0' && *p <= '9'; p++) nPort = nPort * 10 + *p - '0';
			if (!nPort || nPort > 65535) return "Der Port stimmt nicht.";
			w.ziel.port = nPort;
			w.ziel.tls = Feld (pForm, "tls", t, sizeof t) && *t == '1';
			w.ziel.ws = Feld (pForm, "ws", t, sizeof t) && *t == '1';
			w.ziel.unterschrift = Feld (pForm, "schluessel", t, sizeof t) && *t == '1';
			w.bleibt = Feld (pForm, "bleibt", t, sizeof t) && *t == '1';
		}
		if (pPfad[6] == 'm')
		{
			MqttModul::Wahl m;
			m.ziel = w.ziel;
			if (w.ziel.host[0])
			{
				if (!Feld (pForm, "bruecke", m.bruecke, sizeof m.bruecke) || !m.bruecke[0]) return "Der Name der Brücke fehlt oder ist länger als 24 Zeichen.";
				for (const char *p = m.bruecke; *p; p++) if (strchr ("/+#", *p)) return "Im Namen der Brücke gehen /, + und # nicht.";
				if (!Feld (pForm, "geheim", m.geheim, sizeof m.geheim) || strlen (m.geheim) < 8) return "Das Geheimwort hat 8 bis 32 Zeichen.";
			}
			return pM->ModulSetzen (m) ? "" : "Die SD-Karte nimmt nichts an.";
		}
		if (!pM->Laeuft ()) return "Der Repeater startet noch.";
		if (!Feld (pForm, "nr", t, sizeof t) || *t < '0' || *t > '3' || t[1]) return Nicht;
		if (w.ziel.host[0])
		{
			if (!Feld (pForm, "ort", w.ort, sizeof w.ort) || strlen (w.ort) != 3) return "Der Ort hat drei Buchstaben, zum Beispiel CGN für Köln.";
			for (char *p = w.ort; *p; p++) { if (*p >= 'a' && *p <= 'z') *p -= 32; if (*p < 'A' || *p > 'Z') return "Der Ort hat drei Buchstaben, zum Beispiel CGN für Köln."; }
		}
		return pM->ObserverSetzen (*t - '0', w) ? "" : "Die SD-Karte nimmt nichts an.";
	}
	if (!pM->Laeuft ()) return "Der Repeater startet noch.";
	if (!strcmp (pPfad, "/mesh-dreh")) return Feld (pForm, "viertel", t, sizeof t) && t[0] >= '0' && t[0] <= '3' && !t[1] ? tafflynmesh::drehe (t[0] - '0'), "" : Nicht;
	if (!strcmp (pPfad, "/mesh-suchen")) return tafflynmesh::suche () ? "" : "Das Funkmodem ist nicht verbunden, oder die letzte Suche läuft noch.";
	if (!strcmp (pPfad, "/mesh-ping"))		// weg 0 direkt, 1 gelernt, 2 berechnet, mal = so oft
	{
		char Id[13] = "", Mal[4] = "1";
		if (!Feld (pForm, "id", Id, sizeof Id) || !Feld (pForm, "weg", t, sizeof t)) return Nicht;
		Feld (pForm, "mal", Mal, sizeof Mal);
		return tafflynmesh::ping (Id, t[0] == '1' ? 1 : t[0] == '2' ? 2 : 0, atoi (Mal));
	}
	if (!strcmp (pPfad, "/mesh-ping-ende")) return tafflynmesh::pingEnde (), "";
	if (!strcmp (pPfad, "/mesh-aufraeumen"))	// Antwort: so viele Stationen sind weg
	{
		char Id[13] = "";
		if (!Feld (pForm, "tage", t, sizeof t) || !Feld (pForm, "id", Id, sizeof Id)) return Nicht;
		const int n = tafflynmesh::raeumeAuf (atoi (t), Id);
		if (n < 0) return Nicht;
		CString N;
		N.Format ("%d", n);
		strcpy (pAntwort, N);
		return "";
	}
	if (!strcmp (pPfad, "/mesh-ort"))	// eigener Ort in Millionstel Grad, leer = vergessen
	{
		char Lon[14], Zeigen[2];
		if (!Feld (pForm, "lat", t, 14) || !Feld (pForm, "lon", Lon, sizeof Lon) || !Feld (pForm, "zeigen", Zeigen, sizeof Zeigen)) return Nicht;
		const int nLat = atoi (t), nLon = atoi (Lon);
		if (nLat < -90000000 || nLat > 90000000 || nLon < -180000000 || nLon > 180000000) return "Diesen Ort gibt es nicht.";
		return pM->OrtSetzen (t[0] && Lon[0], nLat, nLon, *Zeigen == '1') ? "" : "Die SD-Karte nimmt nichts an.";
	}
	if (!strcmp (pPfad, "/mesh-aprs"))
	{
		Aprs::Wahl w;
		if (!Feld (pForm, "host", w.host, sizeof w.host) || !w.host[0]) return "Der Server fehlt oder ist zu lang.";
		for (const char *p = w.host; *p; p++) if (!strchr ("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789.-", *p)) return "Der Server ist ein Name oder eine IP-Adresse, ohne Leerzeichen und ohne „https“.";
		if (!Feld (pForm, "ruf", w.ruf, sizeof w.ruf)) return "Das Rufzeichen ist zu lang.";
		for (char *p = w.ruf; *p; p++) if (*p >= 'a' && *p <= 'z') *p -= 32;
		if (w.ruf[0] && !Aprs::rufzeichen (w.ruf)) return "Das Rufzeichen stimmt nicht. Es sieht aus wie DL1ABC oder DL1ABC-10.";
		if (!Feld (pForm, "code", w.code, sizeof w.code)) return "Der Passcode hat höchstens fünf Ziffern.";
		if (strcmp (w.code, "*")) for (const char *p = w.code; *p; p++) if (*p < '0' || *p > '9') return "Der Passcode besteht nur aus Ziffern.";
		if (!Feld (pForm, "port", t, 6) || atoi (t) < 1 || atoi (t) > 65535) return "Der Port stimmt nicht.";
		w.port = atoi (t);
		if (!Feld (pForm, "umkreis", t, 4) || atoi (t) < 0 || atoi (t) > 300) return "Der Umkreis geht bis 300 km.";
		w.umkreis = atoi (t);
		w.eigene = Feld (pForm, "eigene", t, 2) && *t == '1';
		w.mesh = Feld (pForm, "mesh", t, 2) && *t == '1';
		w.teilnehmer = Feld (pForm, "teilnehmer", t, 2) && *t == '1';
		return pM->AprsSetzen (w) ? "" : "Die SD-Karte nimmt nichts an.";
	}
	if (!strcmp (pPfad, "/mesh-funkland"))
	{
		char Mail[64], Tage[6];
		if (!Feld (pForm, "owner", t, sizeof t) || !Feld (pForm, "mail", Mail, sizeof Mail) || !Feld (pForm, "tage", Tage, sizeof Tage)) return "Angaben fehlen oder sind zu lang.";
		return pM->FunklandSetzen (t, Mail, atoi (Tage));
	}
	if (!strcmp (pPfad, "/mesh-befehl"))
	{
		if (!Feld (pForm, "zeile", t, sizeof t) || !t[0]) return "Der Befehl fehlt oder ist zu lang.";
		tafflynmesh::befehl (t, pAntwort);
		return "";
	}
	return Nicht;
}

// Dateien kommen in Stücken: erst die Felder in dieser Reihenfolge, zuletzt die Daten. Leer = alles da
const char *CWeb::Stueck (const char *const *pFelder, unsigned nFelder, char (*t)[140], const u8 **pp, unsigned *pn)
{
	const char *pKopf;
	for (unsigned i = 0; i <= nFelder; i++)
	{
		CString Such;
		Such.Format ("name=\"%s\"", i < nFelder ? pFelder[i] : "datei");
		if (!GetMultipartFormPart (&pKopf, pp, pn) || !strstr (pKopf, Such)) return "Die Datei ist nicht angekommen.";
		if (i == nFelder) break;
		if (*pn >= sizeof t[0]) return "Eine Angabe ist zu lang.";
		memcpy (t[i], *pp, *pn);
		t[i][*pn] = 0;
		if (!i && !Zugelassen (t[0])) return g_Zustand.bEinrichten ? "Bitte die Seite neu laden." : "Melde dich zuerst an.";
	}
	return *pn ? "" : "Diese Datei ist leer.";
}
static unsigned Zahl (const char *q) { unsigned n = 0; while (*q >= '0' && *q <= '9' && n < 400000000) n = n * 10 + *q++ - '0'; return n; }

// Was über mehrere Anfragen ankommt. Reißt der Browser ab, gibt es den Speicher nach zwei Minuten zurück, vorher blieben bis zu 32 MB liegen
struct Sammler
{
	u8 *p;
	unsigned nGesamt, nDa, nZeit;
	void Weg (void) { delete [] p; p = 0; }
	// FALSE: Das Stück schließt nicht an das vorige an
	boolean Weiter (unsigned nG, unsigned nAb, unsigned nHoechstens)
	{
		nZeit = CTimer::Get ()->GetUptime ();
		if (!nAb) { Weg (); nDa = 0, nGesamt = nG, p = nG && nG <= nHoechstens ? new u8[nG + 1] : 0; }
		return p && nAb == nDa && nG == nGesamt;
	}
	boolean Dazu (const u8 *q, unsigned n) { if (n > nGesamt - nDa) return FALSE; memcpy (p + nDa, q, n); nDa += n; return TRUE; }
};
static Sammler s_aSammler[3], &s_Sicherung = s_aSammler[0], &s_Stand = s_aSammler[1], &s_Heimat = s_aSammler[2];
static void SammlerAufraeumen (void)
{
	const unsigned nJetzt = CTimer::Get ()->GetUptime ();
	for (Sammler &S : s_aSammler) if (S.p && nJetzt - S.nZeit > 120) S.Weg ();
}

const char *CWeb::Sicherungsteil (void)
{
	static const char *const F[] = {"marke", "passwort", "gesamt", "ab"};
	char t[4][140];
	const u8 *p;
	unsigned n;
	const char *pFehler = Stueck (F, 4, t, &p, &n);
	if (*pFehler) return pFehler;
	Sammler &S = s_Sicherung;
	if (!S.Weiter (Zahl (t[2]), Zahl (t[3]), 32u << 20) || !S.Dazu (p, n)) return "Diese Datei passt nicht. Versuch es noch einmal.";
	if (S.nDa < S.nGesamt) return "";
	pFehler = sicherung::Annehmen (t[1], S.p, S.nGesamt);
	S.Weg ();
	return pFehler;
}

// Der Stand eines Tafflyns aus der App (docs/65-abgleich.md). Die Daten kommen in Base64
const char *CWeb::Standteil (void)
{
	static const char *const F[] = {"marke", "gesamt", "ab"};
	char t[3][140];
	const u8 *p;
	unsigned n;
	const char *pFehler = Stueck (F, 3, t, &p, &n);
	if (*pFehler) return pFehler;
	if (g_Zustand.bEinrichten) return "Das geht gerade nicht.";
	Sammler &S = s_Stand;
	if (!S.Weiter (Zahl (t[1]), Zahl (t[2]), 200u << 10)) return "Der Stand ist nicht ganz angekommen.";
	unsigned nWort = 0, nBits = 0;
	for (; n && *p != '='; p++, n--)
	{
		const char c = (char) *p;
		const int v = c >= 'A' && c <= 'Z' ? c - 'A' : c >= 'a' && c <= 'z' ? c - 'a' + 26 : c >= '0' && c <= '9' ? c - '0' + 52 : c == '+' ? 62 : c == '/' ? 63 : -1;
		if (v < 0) return "Der Stand kam nicht heil an.";
		nWort = nWort << 6 | v;
		if ((nBits += 6) < 8) continue;
		if (S.nDa == S.nGesamt) return "Der Stand kam nicht heil an.";
		S.p[S.nDa++] = (u8) (nWort >> (nBits -= 8));
	}
	if (S.nDa < S.nGesamt) return "";
	pFehler = lager::Nimm (S.p, S.nGesamt, 0, TRUE);
	S.Weg ();
	return pFehler;
}

// Tafflyns Welt: Figuren und Zeichnungen sind ein eigenes Werk und liegen nur auf der SD-Karte
#define WELT "SD:/wesen/welt.html"
#define WELT_SEIT "SD:/wesen/welt.txt"
#define HEIMAT "SD:/wesen/heimat.json"
// Die Landschaft rund um die Basis holt der Browser einmal nach Zustimmung (umgebung.js der Welt), hier wird sie nur aufgehoben. Sie verrät den Ort
const char *CWeb::Heimatteil (void)
{
	static const char *const F[] = {"marke", "gesamt", "ab"};
	char t[3][140];
	const u8 *p;
	unsigned n;
	const char *pFehler = Stueck (F, 3, t, &p, &n);
	if (*pFehler) return pFehler;
	Sammler &S = s_Heimat;
	if (!S.Weiter (Zahl (t[1]), Zahl (t[2]), 2u << 20) || !S.Dazu (p, n)) return "Die Landschaft ist nicht ganz angekommen. Versuch es noch einmal.";
	if (S.nDa < S.nGesamt) return "";
	const boolean bGut = S.nGesamt > 6 && !memcmp (S.p, "{\"v\":1", 6) && S.p[S.nGesamt - 1] == '}' && DateiSchreiben (HEIMAT, S.p, S.nGesamt);
	S.Weg ();
	return bGut ? "" : "Die SD-Karte nimmt nichts an.";
}
const char *CWeb::UhrTeil (void)
{
	static const char *const F[] = {"marke", "id", "key"};
	char t[3][140];
	const u8 *p;
	unsigned n;
	if (g_Zustand.bEinrichten) return "Das geht gerade nicht.";
	const char *pFehler = Stueck (F, 3, t, &p, &n);
	return *pFehler ? pFehler : uhr::Bilder (t[1], t[2], (const char *) p, n);
}
const char *CWeb::MusikTeil (void)
{
	static const char *const F[] = {"marke", "name", "ab", "letztes"};
	char t[4][140];
	const u8 *p;
	unsigned n;
	CMusikDienst *pM = CMusikDienst::Get ();
	if (!pM || !modul::An (modul::Musik) || g_Zustand.bEinrichten) return "Schalte das Modul zuerst ein.";
	const char *pFehler = Stueck (F, 4, t, &p, &n);
	return *pFehler ? pFehler : pM->Teil (t[1], Zahl (t[2]), t[3][0] == '1', p, n);
}
// Seit wann es die Welt gibt. Danach richtet sich, wie weit sie ausgebaut ist, auf jedem Gerät gleich
static unsigned WeltSeit (void)
{
	static unsigned nSeit = 0;
	const unsigned nJetzt = CTimer::Get ()->GetUniversalTime ();
	if (nSeit || nJetzt < 1780000000) return nSeit;
	char t[16];
	t[DateiLesen (WELT_SEIT, t, sizeof t - 1)] = 0;
	unsigned v = 0;
	for (const char *p = t; *p >= '0' && *p <= '9'; p++) v = v * 10 + *p - '0';
	if (v >= 1780000000 && v <= nJetzt) return nSeit = v;
	CString T;
	T.Format ("%u\n", nJetzt);
	return DateiSchreiben (WELT_SEIT, (const char *) T, T.GetLength ()) ? nSeit = nJetzt : 0;
}

// Größer, als eine Antwort sein darf, darum in Stücken zu 200.000 Byte: ab=
static THTTPStatus Dateistueck (const char *pDatei, const char *pParams, u8 *pZiel, unsigned *pLaenge, const char **ppArt)
{
	char Ab[10] = "";
	FIL D;
	UINT n = 0;
	const unsigned nAb = Feld (pParams, "ab", Ab, sizeof Ab) ? Zahl (Ab) : 0;
	if (f_open (&D, pDatei, FA_READ) != FR_OK) return HTTPNotFound;
	const boolean bGut = f_lseek (&D, nAb) == FR_OK && f_read (&D, pZiel, *pLaenge < 200000 ? *pLaenge : 200000, &n) == FR_OK;
	f_close (&D);
	if (!bGut) return HTTPInternalServerError;
	*pLaenge = n;
	*ppArt = "application/octet-stream";
	return HTTPOK;
}
THTTPStatus CWeb::GetContent (const char *pPfad, const char *pParams, const char *pForm, u8 *pZiel, unsigned *pLaenge, const char **ppArt)
{
	static const char Json[] = "application/json; charset=utf-8";
	g_Zustand.nLetzterBesuch = CTimer::Get ()->GetUptime ();
	SammlerAufraeumen ();
	if (!strcmp (pPfad, "/api/uhr") && !g_Zustand.bEinrichten)
	{
		CString A;
		boolean bBild;
		const THTTPStatus Status = (THTTPStatus) uhr::Anfrage (pForm ? pForm : "", &A, &bBild);
		const THTTPStatus Fertig = Antwort (A, pZiel, pLaenge, ppArt, bBild ? "text/plain" : Json);
		return Fertig == HTTPOK ? Status : Fertig;
	}
	const boolean bSicherung = !strcmp (pPfad, "/sicherung-teil");
	if (bSicherung || !strcmp (pPfad, "/musik-teil") || !strcmp (pPfad, "/welt-heimat-teil") || !strcmp (pPfad, "/uhr-teil") || !strcmp (pPfad, "/abgleich-teil"))
	{
		CString A ("{\"fehler\":");
		JsonText (&A, bSicherung ? Sicherungsteil () : !strcmp (pPfad, "/musik-teil") ? MusikTeil () : !strcmp (pPfad, "/abgleich-teil") ? Standteil () : !strcmp (pPfad, "/uhr-teil") ? UhrTeil () : Heimatteil ());
		A.Append ("}");
		return Antwort (A, pZiel, pLaenge, ppArt, Json);
	}
	char Wort[64];
	if (CModulDienst::Get () && pForm && !strcmp (pPfad, "/modul-sichern") && MarkeStimmt (pForm) && Feld (pForm, "passwort", Wort, sizeof Wort))
	{
		unsigned n = *pLaenge;
		const char *pFehler = sicherung::Verschliessen (Wort, pZiel, &n);
		if (!*pFehler) return *pLaenge = n, *ppArt = "application/octet-stream", HTTPOK;
		CString A ("{\"fehler\":");
		JsonText (&A, pFehler);
		A.Append ("}");
		return Antwort (A, pZiel, pLaenge, ppArt, Json);
	}
	if (pForm && *pForm)
	{
		CString A ("{\"fehler\":");
		static char Text[512];	// Antwort des Repeaters
		Text[0] = 0;
		JsonText (&A, Befehl (pPfad, pForm, Text));
		A.Append (",\"antwort\":");
		JsonText (&A, Text);
		A.Append ("}");
		return Antwort (A, pZiel, pLaenge, ppArt, Json);
	}
	if (!strcmp (pPfad, "/senderbild.js")) return Seite (kSenderbild, pZiel, pLaenge, ppArt, "");
	if (!strcmp (pPfad, "/ansichten.js")) return Seite (kAnsichten, pZiel, pLaenge, ppArt, "");
	if (!strcmp (pPfad, "/funkkarte.js")) return Seite (kFunkkarte, pZiel, pLaenge, ppArt, "");
	if (!strcmp (pPfad, "/ledspiel.js")) return Seite (kLedspielseite, pZiel, pLaenge, ppArt, "");
	if (!strcmp (pPfad, "/updates.js")) return Seite (kUpdateseite, pZiel, pLaenge, ppArt, "");
	if (!strcmp (pPfad, "/neues.js")) return Seite (kNeues, pZiel, pLaenge, ppArt, "");
	if (!strcmp (pPfad, "/aenderungen.json")) return Datei (CAktualisierung::Texte, Json, pZiel, pLaenge, ppArt);	// steht auch öffentlich auf GitHub
	if (!strcmp (pPfad, "/badge.js")) return Seite (kBadgeseite, pZiel, pLaenge, ppArt, "");
	if (!strcmp (pPfad, "/matrixuhr.js")) return Seite (kMatrixuhr, pZiel, pLaenge, ppArt, "");
	if (!strcmp (pPfad, "/anmelden.js"))
	{
		CString K;
		if (!g_Zustand.bEinrichten) modul::Kopf (&K); else K = "const MODUL={};\n";
		if (!g_Zustand.bEinrichten) K.Append (einstellung::WeltGemalt () ? "window.BASISSTIL='gemalt';\n" : "window.BASISSTIL='frueher';\n");	// vor himmel.js, dort fällt die Wahl
		return Seite (kAnmelden, pZiel, pLaenge, ppArt, K);
	}
	char Zugang[33] = "";
	Feld (pParams, "s", Zugang, sizeof Zugang);
	const boolean bDaten = !strcmp (pPfad, "/stand") || !strcmp (pPfad, "/update-stand") || !strcmp (pPfad, "/hinweise-stand") || !strcmp (pPfad, "/lernen-stand") || !strcmp (pPfad, "/lernen-blatt") || !strcmp (pPfad, "/mesh") || !strcmp (pPfad, "/mesh-statistik") || !strcmp (pPfad, "/mesh-schirm") || !strcmp (pPfad, "/mesh-ping-stand") || !strcmp (pPfad, "/aprs-stand") || !strcmp (pPfad, "/sprache-stand") || !strcmp (pPfad, "/module-stand") || !strcmp (pPfad, "/galaxie-stand") || !strcmp (pPfad, "/espnow-stand") || !strcmp (pPfad, "/geraete") || !strncmp (pPfad, "/monitor-", 9) || !strcmp (pPfad, "/system-stand") || !strcmp (pPfad, "/abgleich-stand") || !strcmp (pPfad, "/protokoll") || !strcmp (pPfad, "/welt-stand") || !strcmp (pPfad, "/welt-heimat") || !strcmp (pPfad, "/himmel-stand") || !strcmp (pPfad, "/flug-stand") || !strncmp (pPfad, "/musik-", 7) || !strncmp (pPfad, "/kino-", 6) || !strcmp (pPfad, "/fern-stand") || !strcmp (pPfad, "/stammbaum-stand") || !strcmp (pPfad, "/chronik-stand") || !strcmp (pPfad, "/zuhoeren-stand") || !strcmp (pPfad, "/post-stand") || !strcmp (pPfad, "/matrixuhr-stand") || !strcmp (pPfad, "/badge-stand");
	if (bDaten && !g_Zustand.bEinrichten && !anmeldung::Gilt (Zugang)) return Antwort (anmeldung::Gesetzt () ? "{\"anmelden\":0}" : "{\"anmelden\":1}", pZiel, pLaenge, ppArt, Json);
	if (!strcmp (pPfad, "/zuhoeren-stand"))
	{
		CString A;
		zuhoeren::Json (&A);
		return Antwort (A, pZiel, pLaenge, ppArt, Json);
	}
	if (!strcmp (pPfad, "/post-stand"))
	{
		if (!postdienst::Json ((char *) pZiel, pLaenge)) return HTTPInternalServerError;
		*ppArt = Json;
		return HTTPOK;
	}
	if (!strcmp (pPfad, "/geraete"))
	{
		CString A;
		anmeldung::Json (&A, Zugang);
		return Antwort (A, pZiel, pLaenge, ppArt, Json);
	}
	if (CSprachDienst::Get ())
	{
		if (!strcmp (pPfad, "/sprache-stand"))
		{
			CString A;
			char Suche[2];
			CSprachDienst::Get ()->Json (&A, Feld (pParams, "suche", Suche, sizeof Suche));
			return Antwort (A, pZiel, pLaenge, ppArt, Json);
		}
		if (!strcmp (pPfad, "/sprache") && modul::An (modul::Sprache)) return Seite (kSprachseite, pZiel, pLaenge, ppArt);
	}
	if (!g_Zustand.bEinrichten && !strcmp (pPfad, "/einstellungen")) return Seite (kSystemseite, pZiel, pLaenge, ppArt);
	if (!g_Zustand.bEinrichten && !strcmp (pPfad, "/protokoll"))
	{
		char Davor[2] = "";
		Feld (pParams, "davor", Davor, sizeof Davor);
		*pLaenge = datenbank::ProtokollLesen (*Davor == '1' ? 1 : 0, (char *) pZiel, *pLaenge);
		if (!*pLaenge) return HTTPNotFound;
		*ppArt = "text/plain; charset=utf-8";
		return HTTPOK;
	}
	if (!g_Zustand.bEinrichten && !strcmp (pPfad, "/hinweise-stand"))
	{
		CString A;
		hinweise::Json (&A);
		return Antwort (A, pZiel, pLaenge, ppArt, Json);
	}
	if (!g_Zustand.bEinrichten && !strcmp (pPfad, "/update-stand"))
	{
		CString A;
		updateliste::Json (&A);
		return Antwort (A, pZiel, pLaenge, ppArt, Json);
	}
	if (!g_Zustand.bEinrichten && !strcmp (pPfad, "/badge-stand"))
	{
		CString A;
		badgedienst::Json (&A);
		return Antwort (A, pZiel, pLaenge, ppArt, Json);
	}
	if (!g_Zustand.bEinrichten && !strcmp (pPfad, "/matrixuhr-stand"))
	{
		CString A;
		matrixdienst::Json (&A);
		return Antwort (A, pZiel, pLaenge, ppArt, Json);
	}
	if (!g_Zustand.bEinrichten && !strcmp (pPfad, "/abgleich-stand"))
	{
		CString A ("{\"tafflyns\":");
		lager::Json (&A);
		if (CModulDienst::Get ()) A.Append (",\"einstellungen\":"), CModulDienst::Get ()->AbgleichJson (&A), CModulDienst::Get ()->GleichJson (&A);
		if (CMiniBasis::Get ()) A.Append (",\"mini\":"), CMiniBasis::Get ()->Angaben (&A);
		if (CFernabgleich::Get ()) A.Append (",\"basen\":"), CFernabgleich::Get ()->Angaben (&A);
		A.Append ("}");
		return Antwort (A, pZiel, pLaenge, ppArt, Json);
	}
	if (!g_Zustand.bEinrichten && !strcmp (pPfad, "/system-stand"))
	{
		CString A ("{"), T;
		if (CSpeicher::Get ()) CSpeicher::Get ()->Json (&A);
		const unsigned p1 = datenbank::ProtokollLesen (0, 0, 0), p2 = datenbank::ProtokollLesen (1, 0, 0);
		T.Format (",\"version\":\"" TAFFLYN_VERSION "\",\"weltgemalt\":%s,\"auto\":%s,\"zeitserver\":\"%s\",\"zeit\":%u,\"ip\":\"%s\",\"kabel\":%s,\"protokoll\":[%u,%u],\"wlan\":", einstellung::WeltGemalt () ? "true" : "false", einstellung::Auto () ? "true" : "false",
			  einstellung::Zeitserver (), CTimer::Get ()->GetUniversalTime (), g_Zustand.IP, g_Zustand.bKabel ? "true" : "false", p1, p2);
		A.Append (T);
		JsonText (&A, g_Zustand.Zuletzt);
		if (CAktualisierung::Get ()) CAktualisierung::Get ()->Json (&A);
		A.Append (",\"hardware\":");
		takt::Json (&A);
		A.Append (",\"datenbank\":");
		datenbank::Json (&A);
		A.Append (",\"tafflyns\":");
		lager::Json (&A);
		A.Append (",\"vorrat\":");
		CAktualisierung::VorratJson (&A);
		A.Append (",\"geraete\":");
		anmeldung::Json (&A, Zugang);
		A.Append (",\"uhr\":"), uhr::Json (&A);
		A.Append ("}");
		return Antwort (A, pZiel, pLaenge, ppArt, Json);
	}
	if (CMonitor *pMo = CMonitor::Get ())
	{
		if (!strcmp (pPfad, "/monitor")) return Seite (kMonitorseite, pZiel, pLaenge, ppArt);
		const boolean bTag = !strcmp (pPfad, "/monitor-tag");
		const boolean bBruecke = !strcmp (pPfad, "/monitor-bruecke");
		if (bTag || bBruecke || !strcmp (pPfad, "/monitor-stand"))
		{
			char Ab[12] = "";
			Feld (pParams, "ab", Ab, sizeof Ab);
			char Tage[5] = "1", Kurz[2];
			if (bTag) Feld (pParams, "tage", Tage, sizeof Tage);
			const unsigned nTage = atoi (Tage);
			if (!(*pLaenge = bTag ? pMo->Verlauf ((char *) pZiel, *pLaenge, nTage && nTage < 400 ? nTage : 1, Feld (pParams, "bruecke", Kurz, sizeof Kurz))
				: bBruecke ? pMo->Bruecke ((char *) pZiel, *pLaenge, strtoul (Ab, 0, 10)) : pMo->Stand ((char *) pZiel, *pLaenge, strtoul (Ab, 0, 10), Feld (pParams, "kurz", Kurz, sizeof Kurz)))) return HTTPInternalServerError;
			*ppArt = Json;
			return HTTPOK;
		}
	}
	if (CModulDienst::Get () && !strcmp (pPfad, "/module")) return Seite (kModulseite, pZiel, pLaenge, ppArt);
#ifndef TAFFLYN_OHNE_ESPNOW
	if (!g_Zustand.bEinrichten && !strcmp (pPfad, "/espnow-stand"))
	{
		CString A;
		espnow::Json (&A);
		return Antwort (A, pZiel, pLaenge, ppArt, Json);
	}
#endif
	if (CModulDienst::Get () && !strcmp (pPfad, "/galaxie-stand"))
	{
		char t[800];
		Schreiber s = {t, sizeof t};
		CModulDienst::Get ()->DieGalaxie ().json (s);
		return s.passt () ? Antwort (t, pZiel, pLaenge, ppArt, Json) : HTTPInternalServerError;
	}
	if (CModulDienst::Get () && !strcmp (pPfad, "/module-stand"))
	{
		if (!(*pLaenge = CModulDienst::Get ()->Json ((char *) pZiel, *pLaenge))) return HTTPInternalServerError;
		*ppArt = Json;
		return HTTPOK;
	}
	if (!strcmp (pPfad, "/stand"))
	{
		CString A;
		A.Format ("{\"einrichten\":%s,\"gescheitert\":%s,\"version\":\"" TAFFLYN_VERSION "\",\"modell\":\"%s\",\"kabel\":%s,\"ip\":\"%s\",\"seit\":%u,\"warm\":%u,\"speicher\":%u",
			  g_Zustand.bEinrichten ? "true" : "false", g_Zustand.bGescheitert ? "true" : "false", CMachineInfo::Get ()->GetMachineName (), g_Zustand.bKabel ? "true" : "false", g_Zustand.IP, CTimer::Get ()->GetUptime (),
			  CCPUThrottle::Get ()->GetTemperature (), (unsigned) (CMemorySystem::Get ()->GetHeapFreeSpace (HEAP_ANY) / 1048576));
		if (g_Zustand.bEinrichten)
		{
			CString T;
			T.Format (",\"land\":\"%s\",\"grund\":%u,\"nah\":%s,\"zuletzt\":", g_Zustand.Land, g_Zustand.nGrund, wlansuche::Dabei (g_Zustand.Zuletzt) ? "true" : "false");
			A.Append (T);
			JsonText (&A, g_Zustand.Zuletzt);
			A.Append (",\"wlans\":");
			wlansuche::Json (&A);
			char Tage[8][11];
			const unsigned nTage = datenbank::Sicherungen (Tage, 7);
			A.Append (",\"sicherungen\":[");
			for (unsigned i = 0; i < nTage; i++) T.Format ("%s\"%s\"", i ? "," : "", Tage[i]), A.Append (T);
			A.Append ("]");
		}
		if (CAktualisierung::Get ()) CAktualisierung::Get ()->Json (&A);
		if (CBruecke::Get ()) { A.Append (","); CBruecke::Get ()->Json (&A); }
		if (CEinzug::Get ()) CEinzug::Get ()->Json (&A);
		if (!g_Zustand.bEinrichten) A.Append (",\"uhr\":"), uhr::Json (&A);
		A.Append ("}");
		return Antwort (A, pZiel, pLaenge, ppArt, Json);
	}
	if (CBruecke::Get () && !strcmp (pPfad, "/fern-stand"))
	{
		char Nr[8] = "";
		CString A;
		Feld (pParams, "nr", Nr, sizeof Nr);
		if (atoi (Nr) > badgedienst::FernAb) badgedienst::FernJson (atoi (Nr), &A);
		else if (atoi (Nr) > CBesuch::PflegeAb && CBesuch::Get ()) CBesuch::Get ()->PflegeJson (atoi (Nr), &A);
		else CBruecke::Get ()->FernJson (atoi (Nr), &A);
		return Antwort (A, pZiel, pLaenge, ppArt, Json);
	}
	CMeshDienst *pM = CMeshDienst::Get ();
	if (pM && !strcmp (pPfad, "/mesh"))
	{
		CString A ("{\"dienst\":");
		pM->Json (&A);
		A.Append (",\"mesh\":");
		unsigned n = A.GetLength ();
		if (n + 8 > *pLaenge) return HTTPInternalServerError;
		memcpy (pZiel, (const char *) A, n);
		const unsigned k = pM->Laeuft () ? tafflynmesh::json ((char *) pZiel + n, *pLaenge - n - 1) : 0;
		if (k) n += k; else memcpy (pZiel + n, "null", 4), n += 4;
		pZiel[n++] = '}';
		*pLaenge = n;
		*ppArt = Json;
		return HTTPOK;
	}
	if (pM && !strcmp (pPfad, "/mesh-statistik"))
	{
		if (!pM->Laeuft () || !(*pLaenge = tafflynmesh::statistik ((char *) pZiel, *pLaenge))) return HTTPNotFound;
		*ppArt = Json;
		return HTTPOK;
	}
	if (pM && !strcmp (pPfad, "/mesh-ping-stand"))
	{
		if (!pM->Laeuft () || !(*pLaenge = tafflynmesh::pingJson ((char *) pZiel, *pLaenge))) return HTTPNotFound;
		*ppArt = Json;
		return HTTPOK;
	}
	if (pM && !strcmp (pPfad, "/aprs-stand"))
	{
		const Aprs *pA = pM->AprsStand ();
		if (!pA) return HTTPNotFound;
		*pLaenge = pA->json ((char *) pZiel, *pLaenge);
		*ppArt = Json;
		return HTTPOK;
	}
	if (pM && !strcmp (pPfad, "/mesh-schirm"))
	{
		if (!pM->Laeuft () || !(*pLaenge = tafflynmesh::schirm (pZiel, *pLaenge))) return HTTPNotFound;
		*ppArt = "application/octet-stream";
		return HTTPOK;
	}
	if (pM && !strcmp (pPfad, "/funkland")) return Seite (kFunkland, pZiel, pLaenge, ppArt);
	if (!g_Zustand.bEinrichten && !strcmp (pPfad, "/musik")) return Seite (kMusikseite, pZiel, pLaenge, ppArt);
	const boolean bListe = !strcmp (pPfad, "/musik-liste");
	if (!g_Zustand.bEinrichten && !strncmp (pPfad, "/musik-", 7))
	{
		CMusikDienst *pD = CMusikDienst::Get ();
		if (!pD || !modul::An (modul::Musik)) return Antwort ("{\"an\":false}", pZiel, pLaenge, ppArt, Json);
		char Ab[8] = "";
		unsigned nAb = 0;
		if (bListe && Feld (pParams, "ab", Ab, sizeof Ab)) for (const char *p = Ab; *p >= '0' && *p <= '9'; p++) nAb = nAb * 10 + *p - '0';
		const boolean bStand = !strcmp (pPfad, "/musik-stand");
		if (!(*pLaenge = bListe ? pD->Liste (nAb, (char *) pZiel, *pLaenge) : bStand ? pD->Stand ((char *) pZiel, *pLaenge) : pD->Auskunft (pPfad + 7, pParams, Feld, (char *) pZiel, *pLaenge))) return bListe || bStand ? HTTPInternalServerError : HTTPNotFound;
		*ppArt = Json;
		return HTTPOK;
	}
	if (!g_Zustand.bEinrichten && !strcmp (pPfad, "/kino")) return Seite (kKinoseite, pZiel, pLaenge, ppArt);
	if (!g_Zustand.bEinrichten && !strncmp (pPfad, "/kino-", 6))
	{
		CKinoDienst *pD = CKinoDienst::Get ();
		if (!pD || !modul::An (modul::Kino)) return Antwort ("{\"an\":false}", pZiel, pLaenge, ppArt, Json);
		if (!(*pLaenge = pD->Auskunft (pPfad + 6, pParams, Feld, (char *) pZiel, *pLaenge))) return HTTPNotFound;
		*ppArt = Json;
		return HTTPOK;
	}
	if (!g_Zustand.bEinrichten && !strcmp (pPfad, "/welt-stand"))
	{
		FILINFO I;
		const boolean bDa = f_stat (WELT, &I) == FR_OK;
		CString A;
		A.Format ("{\"stil\":\"%s\",\"da\":%s,\"seit\":%u,\"uhr\":%u,\"bruecke\":%s,\"bewohner\":", einstellung::WeltGemalt () ? "gemalt" : "frueher", bDa ? "true" : "false", bDa ? WeltSeit () : 0, CTimer::Get ()->GetUniversalTime (), CBruecke::Get () && CBruecke::Get ()->Offen () ? "true" : "false");
		if (CBruecke::Get ()) CBruecke::Get ()->BewohnerJson (&A); else A.Append ("[]");
		if (CEinzug::Get ()) CEinzug::Get ()->Json (&A);
		if (CModulDienst::Get () && CModulDienst::Get ()->DerOrt ().da ())	// auf 0,01 Grad gerundet, für Himmel und Landschaft
		{
			const Wetter::Ort &o = CModulDienst::Get ()->DerOrt ();
			char b[16], l[16];
			Wetter::grob (b, sizeof b, o.breite), Wetter::grob (l, sizeof l, o.laenge);
			A.Append (",\"ort\":{\"breite\":"), A.Append (b), A.Append (",\"laenge\":"), A.Append (l), A.Append ("},");
			static char u[6000];
			Schreiber U = {u, sizeof u};
			CModulDienst::Get ()->DieUmgebung ().json (U);
			A.Append (U.passt () ? u : "\"maerkte\":[],\"feste\":[]");
		}
		A.Append ("}");
		return Antwort (A, pZiel, pLaenge, ppArt, Json);
	}
	if (!g_Zustand.bEinrichten && !strcmp (pPfad, "/himmel-stand") && CModulDienst::Get ())
	{
		if (!(*pLaenge = CModulDienst::Get ()->HimmelJson ((char *) pZiel, *pLaenge))) return HTTPInternalServerError;
		*ppArt = Json;
		return HTTPOK;
	}
	if (!g_Zustand.bEinrichten && !strcmp (pPfad, "/flug-stand") && CModulDienst::Get ())
	{
		if (!(*pLaenge = CModulDienst::Get ()->FlugJson ((char *) pZiel, *pLaenge))) return HTTPInternalServerError;
		*ppArt = Json;
		return HTTPOK;
	}
	if (!g_Zustand.bEinrichten && !strcmp (pPfad, "/welt-heimat")) return Dateistueck (HEIMAT, pParams, pZiel, pLaenge, ppArt);
	if (!strcmp (pPfad, "/himmel.js")) return Datei ("SD:/wesen/himmel.js", Skript, pZiel, pLaenge, ppArt);	// Sterne, Mond, Planeten und Satelliten, gehört zu Tafflyns Welt
	if (!g_Zustand.bEinrichten && !strcmp (pPfad, "/welt"))
	{
		unsigned n = *pLaenge;
		if (Datei (WELT, Html, pZiel, &n, ppArt) == HTTPOK) return *pLaenge = n, HTTPOK;
		return Seite (kWeltseite, pZiel, pLaenge, ppArt);
	}
	if (!g_Zustand.bEinrichten && !strcmp (pPfad, "/stammbaum")) return Seite (kStammbaum, pZiel, pLaenge, ppArt);
	if (!g_Zustand.bEinrichten && !strcmp (pPfad, "/tafflyns")) return Seite (kTafflyns, pZiel, pLaenge, ppArt);
	if (!g_Zustand.bEinrichten && !strcmp (pPfad, "/lernen-stand"))
	{
		if (!(*pLaenge = lernen::Json ((char *) pZiel, *pLaenge))) return HTTPInternalServerError;
		*ppArt = Json;
		return HTTPOK;
	}
	if (!g_Zustand.bEinrichten && !strcmp (pPfad, "/lernen-blatt"))
	{
		char ID[12] = "", Tag[8] = "";
		Feld (pParams, "id", ID, sizeof ID), Feld (pParams, "tag", Tag, sizeof Tag);
		*ppArt = "application/octet-stream";
		return (*pLaenge = lernen::Blatt (strtoul (ID, 0, 10), strtoul (Tag, 0, 10), pZiel, *pLaenge)) ? HTTPOK : HTTPNotFound;
	}
	if (!g_Zustand.bEinrichten && !strcmp (pPfad, "/post")) return Seite (kPostseite, pZiel, pLaenge, ppArt);
	if (!g_Zustand.bEinrichten && !strcmp (pPfad, "/stammbaum-stand"))	// Zeilen, siehe stammbaum.h
	{
		char Ab[8] = "";
		Feld (pParams, "ab", Ab, sizeof Ab);
		if (!(*pLaenge = stammbaum::Lesen (strtoul (Ab, 0, 10), (char *) pZiel, *pLaenge))) return HTTPInternalServerError;
		*ppArt = "text/plain; charset=utf-8";
		return HTTPOK;
	}
	if (!g_Zustand.bEinrichten && !strcmp (pPfad, "/chronik-stand"))	// für das Museum
	{
		CString A;
		chronik::Json (&A);
		return Antwort (A, pZiel, pLaenge, ppArt, Json);
	}
	if (!strcmp (pPfad, "/kapsel.js")) return Datei ("SD:/wesen/kapsel.js", Skript, pZiel, pLaenge, ppArt);	// das Display der Tafflyns zum Bedienen, gehört zu Tafflyns Welt
	if (!strcmp (pPfad, "/lernen.js")) return Datei ("SD:/wesen/lernen.js", Skript, pZiel, pLaenge, ppArt);	// Tagebuch, Lernkurve, Üben, Spielen: die Seiten der App
	if (!strcmp (pPfad, "/lernen.css")) return Datei ("SD:/wesen/lernen.css", "text/css; charset=utf-8", pZiel, pLaenge, ppArt);
	if (!strcmp (pPfad, "/lernen.wasm")) return Dateistueck ("SD:/wesen/lernen.wasm", pParams, pZiel, pLaenge, ppArt);
	if (!strcmp (pPfad, "/wesen.js")) return Datei ("SD:/wesen/wesen.js", Skript, pZiel, pLaenge, ppArt);
	if (!strcmp (pPfad, "/figuren.wasm")) return Dateistueck ("SD:/wesen/figuren.wasm", pParams, pZiel, pLaenge, ppArt);
	if (!strcmp (pPfad, "/wesen.svg")) return Datei ("SD:/wesen/basis.svg", "image/svg+xml", pZiel, pLaenge, ppArt);
	if (g_Zustand.bEinrichten) CLogger::Get ()->Write ("web", LogNotice, "Seite %.60s", pPfad);
	// Im Einrichtungs-WLAN jede Adresse beantworten: So merkt das Handy, dass es sich anmelden soll
	if (!g_Zustand.bEinrichten && strcmp (pPfad, "/") && strcmp (pPfad, "/index.html")) return HTTPNotFound;
	return Seite (kSeite, pZiel, pLaenge, ppArt);
}
