// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
// Wetter, Radio und Sicherungen als Aufgaben in TafflynOS. Seite /module, Zustand /module-stand, Befehle /modul-…
#pragma once
#include "meshdienst.h"
#include "module/flugzeuge.h"
#include "module/galaxie.h"
#include "module/radio.h"
#include "module/tresor.h"
#include "module/umgebung.h"
#include "module/warnung.h"
#include "module/zeitung.h"

typedef boolean TFeld (const char *pForm, const char *pName, char *pZiel, unsigned nMax);

namespace sicherung
{
const char *Verschliessen (const char *pPasswort, u8 *pZiel, unsigned *pLaenge);	// alle Einstellungen, mit Passwort. Leer = hat geklappt
const char *Annehmen (const char *pPasswort, u8 *pDaten, unsigned n);			// danach startet die Basis neu. pDaten wird dabei überschrieben
void Vollenden (void);		// beim Start, bevor jemand Einstellungen liest: eine angenommene Sicherung einspielen
}

class CModulDienst : public CTask
{
public:
	static void Starten (CNetSubSystem *pNetz) { s_pIch = new CModulDienst (pNetz); }
	static CModulDienst *Get (void) { return s_pIch; }
	void Run (void) override;

	const char *Befehl (const char *pWas, const char *pForm, TFeld *pFeld);	// was hinter „/modul-“ steht. Leer = hat geklappt
	const Radio &DasRadio (void) const { return m_Radio; }
	unsigned Json (char *pZiel, unsigned nMax);				// 0 = passt nicht
	unsigned HimmelJson (char *pZiel, unsigned nMax) const;			// {"kp":"2.33","zeit":"2026-…","satelliten":"…"}, 0 = passt nicht
	const Wetter::Ort &DerOrt (void) const { return m_Wetter.ort; }
	const Wetter &DasWetter (void) const { return m_Wetter; }
	const Zeitung &DieZeitung (void) const { return m_Zeitung; }
	unsigned OrtSeit (void) const { return m_nOrtSeit; }
	unsigned ZeitungSeit (void) const { return m_nZeitungSeit; }
	void AbgleichJson (CString *pZiel, boolean bOrt = TRUE) const;			// {"ort":{…,"seit":…},"zeitungen":{"seit":…,"liste":[…]}}, docs/65-abgleich.md
	// Was auch auf TafflynOS Mini gilt: Schalter und Radiosender. Seit: wann ein Mensch das zuletzt geändert hat, 0 = vor dem Abgleich
	enum TGleich { GZeitung, GNachschlagen, GFlug, GUpdates, GSender, Gleiche };
	static const char *GleichName (unsigned i);
	unsigned GleichSeit (unsigned i) const { return m_nGleichSeit[i]; }
	boolean GleichAn (unsigned i) const;
	const char *GleichSetzen (unsigned i, boolean bAn, unsigned nSeit);	// von dort. Leer = hat geklappt
	const char *SenderVonMini (const ::Json &rListe, unsigned nPlatz, unsigned nSeit);	// nSeit 0: beim ersten Mal kommt zusammen, was beide haben
	void GleichJson (CString *pZiel) const;		// ,"gleich":{"zeitung":true,…}
	void Geschaltet (const char *pName);		// ein Mensch hat hier einen Schalter umgelegt
	unsigned Wandel (void) const { return m_nWandel; }	// steigt mit jeder Änderung, die andere Basen angeht
	const Galaxie &DieGalaxie (void) const { return m_Galaxie; }
	unsigned FlugJson (char *pZiel, unsigned nMax);				// merkt sich, dass jemand hinsieht: Nur dann wird geholt
	const Umgebung &DieUmgebung (void) const { return m_Umgebung; }		// Märkte und Feste rund um den Ort
	int Warnungsliste (tafflyn::UhrWarnung *pZiel, int nMax) const;		// für die LED-Matrix-Uhr und hinweise.cpp. -1 = unbekannt
	unsigned Himmel (u8 *pZiel) const;					// für die Tafflyns, tafflyn::Himmel::packe. 0 = nichts da

private:
	friend class CRadioDienst;
	CModulDienst (CNetSubSystem *pNetz);
	void Laden (void);
	boolean SenderSichern (void);
	void Zeitungslauf (unsigned t);
	void Himmelslauf (unsigned t);
	void Umgebungslauf (unsigned t);
	void FeedsEintragen (void);
	void Galaxielauf (void);
	void Fluglauf (unsigned t);
	boolean FlugSichern (void);
	boolean GalaxieSichern (void);
	boolean ZeitungSichern (void);
	void Geaendert (unsigned *pSeit, const char *pForm, TFeld *pFeld);
	void Gemerkt (unsigned *pSeit, unsigned nDort);
	const char *Schalten (const char *pName, boolean bAn);
	void Radiolauf (void);			// eigene Aufgabe, damit Tasten nicht auf das Internet warten
	static CModulDienst *s_pIch;
	CModemLeitung m_Netz, m_Heim;
	Http m_HttpNetz, m_HttpHeim;
	char *m_pNetzPuffer, *m_pHeimPuffer;
	Wetter m_Wetter;
	Warnungen m_Warnungen;
	Radio m_Radio;
	boolean m_bWetterNeu;
	Zeitung m_Zeitung;
	Umgebung m_Umgebung;
	Galaxie m_Galaxie;			// Stern auf der Galaxiekarte, ab Werk aus
	Flugzeuge m_Flug;
	unsigned m_nFlug, m_nFlugGesehen;	// Laufzeit: nächster Abruf, letzter Blick (0 = nie)
	unsigned m_nUmgebung;			// Laufzeit, wann die Liste wieder dran ist
	unsigned m_nOrtSeit, m_nZeitungSeit;	// wann ein Mensch das zuletzt geändert hat, Uhrzeit. 0 = vor dem Abgleich
	unsigned m_nGleichSeit[Gleiche], m_nWandel;
	boolean m_bFeeds;			// Vorschläge aus der Umgebung noch nicht geprüft
	unsigned m_nZeitung[Zeitung::kQuellen];	// wann die Quelle wieder dran ist, Laufzeit in s
	char *m_pSat;				// Satellitenbahnen von CelesTrak als CSV, 0 = keine
	unsigned m_nSat, m_nKp;			// Sat: Uhrzeit des Abrufs. Kp: Laufzeit, wann er wieder dran ist
	unsigned m_nSatPause;
	char m_Kp[8], m_KpZeit[24];
	enum TSuche { Nichts, Orte, Sender } m_Suche;	// was m_Funde enthält
	boolean m_bSucht;
	char m_SuchText[64], m_SuchFehler[120];
	int m_nFunde;
	Wetter::Ort m_Ort[6];
	Radio::Fund m_Fund[8];
	enum TTaste { Keine, Spiele, Pause, Weiter };
	volatile TTaste m_Taste;
	volatile int m_nLaut;			// gewünschte Lautstärke, -1 = keine
	int m_nTaste;
	unsigned m_nGesehen;			// zuletzt fragte jemand nach dem Stand
};
