// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
// TafflynOS hält sich selbst aktuell und stellt die Uhr.
//
// Zu jeder vollen Stunde liest es bei GitHub tafflynos-kanal.txt. Steht dort eine neuere Nummer, holt es den Kernel für dieses Modell,
// prüft Unterschrift und Prüfsumme und legt ihn neben den alten: kernel8.img und kernel8.neu wechseln sich ab. Dann startet es ihn zur Probe
// („tryboot“: Der Pi liest einmal tryboot.txt statt config.txt). Erst nach drei Minuten im Heimnetz trägt sich die neue Fassung in config.txt ein.
// Hängt sie vorher, startet der Wächter neu, und der Pi nimmt von selbst wieder die alte.
//
// Auf der SD-Karte bleiben immer nur zwei Fassungen: die laufende und die davor. Zurück zur Vorversion geht es auf demselben Weg wie vorwärts, auch ohne
// Internet, solange ihr Kernel noch neben dem laufenden liegt.
#pragma once
#include "meshdienst.h"
#include "sprache/http.h"
#include <circle/sched/task.h>

class CAktualisierung : public CTask
{
public:
	static void Anfang (void);			// ganz am Anfang des Starts, sobald die SD-Karte da ist
	static void Kartentempo (void);			// misst einmal je Start, wie schnell die SD-Karte liest, für das Protokoll
	static boolean Probe (void);			// läuft diese Fassung zur Probe?
	static void Lebt (void);			// aus den Hauptschleifen: Es geht voran
	static void Starten (CNetSubSystem *pNetz);	// im Heimnetz
	static CAktualisierung *Get (void) { return s_pIch; }

	void Run (void) override;
	void Nachsehen (void) { m_bSofort = TRUE; }
	boolean Beschaeftigt (void) const { return m_Lage == Laedt || m_Lage == Neustart; }
	const char *Trotzdem (void);			// der Mensch will die neue Fassung auch ohne Probe
	const char *Zurueck (void);			// zur Vorversion. Leer = es geht los
	void Raeume (void) { m_bRaeumen = TRUE; }	// alles außer der laufenden Fassung und der davor
	void Json (CString *pZiel);
	int Prozent (void) const;			// so viel vom neuen TafflynOS ist geladen, -1 = lädt gerade nicht
	boolean StartetNeu (void) const { return m_Lage == Neustart; }
	boolean AmLaden (void) const { return m_Lage == Laedt; }
	boolean Gescheitert (void) const { return m_Lage == Fehler || m_Lage == Unecht; }
	const char *Neueste (CString *pText) const;	// leer = diese hier ist die neueste
	static boolean GeraeteOrdner (CString *pOrdner, CString *pFassung);	// neueste Firmware der Geräte, die ganz auf der SD-Karte liegt
	// Firmware fürs runde Badge, immer frisch aus dem neuesten Release, nie von der SD-Karte. Für badgedienst.cpp
	static void BadgeSuchen (void) { if (s_pIch && s_pIch->m_Badge == BadgeRuht) s_pIch->m_Badge = BadgeSucht; }	// nur nachsehen, welche es gibt
	static const char *BadgeHolen (u8 *pZiel, unsigned nMax, unsigned *pn);	// wartet, bis sie da und geprüft ist. Rückgabe: Fehler oder ""
	static int BadgeProzent (void);		// so viel ist geladen, -1 = lädt gerade nicht
	static const char *BadgeFassung (void) { return s_BadgeFassung; }	// etwa 4.4, leer = noch nicht nachgesehen
	static boolean ArchivDatei (const char *pName, CString *pPfad);	// aus dem Archiv dieser Fassung, Unterschrift und Prüfsumme stimmen
	static const char Texte[];			// Changelog für die Update-Seite, Datei auf der SD-Karte. Fehlt, bis das erste Mal nachgesehen ist
	static void VorratJson (CString *pZiel);	// was auf der SD-Karte liegt, neueste Fassung zuerst

private:
	CAktualisierung (CNetSubSystem *pNetz);
	enum TLage { Wartet, Sucht, Laedt, Neustart, Fehler, Unecht, OhneProbe, NichtZurueck };
	boolean Pruefen (void);				// FALSE = GitHub nicht erreichbar
	boolean TexteHolen (void);
	int Holen (const char *pUrl, unsigned nFrist);	// folgt Weiterleitungen
	boolean Einspielen (const char *pNeu, unsigned nVersion, boolean bZurueck = FALSE);
	void Zurueckgehen (void);
	boolean SummenVomVorrat (const char *pFassung);	// dasselbe wie Summen, von der SD-Karte
	boolean Summen (const char *pOrt, const char *pListe = "");		// SHA256SUMS.txt nach m_p, geprüft. FALSE: nicht da oder unecht
	boolean VorratHolen (void);			// Firmware und Welt zu dieser Fassung auf die SD-Karte
	boolean NachtraegeHolen (void);			// für den Bluetooth-Teil des Funkchips, siehe bluetoothchip.h
	boolean NachtragHolen (const char *pPfad, const char *pUrl, const char *pSumme);
	boolean BadgeAuftrag (void);
	boolean BadgeZeile (char *pDatei, unsigned nMax, u8 *pSoll);	// Name und Prüfsumme aus der Liste in m_p
	boolean TafflynsHolen (void);			// dasselbe für die Tafflyn-Geräte und TafflynOS Mini, die ein eigenes Release haben
	boolean ArchivHolen (void);			// die Vorversion dazu, wenn sie fehlt
	boolean ArchivTeil (boolean bGeraete);
	boolean FassungLaden (const char *pOrdner, const char *pOrt, boolean bAlles, unsigned *pDa);
	unsigned Davor (unsigned v, const char *pVorn, boolean *pbNetz);
	boolean KernelSumme (const char *pFassung, u8 *pSoll);
	static void TafflynsRaeumen (unsigned nBleibt);
	boolean VonFrueher (const char *pName, const char *pOrdner, const u8 *pSoll);
	boolean Laden (const char *pOrdner, const char *pOrt, boolean (*Will) (const char *), unsigned *pDa, const char *pName = "/pruefsummen.txt");
	boolean MitPuffer (boolean (CAktualisierung::*Arbeit) (void));
	void Aufraeumen (boolean bEng);			// nach jedem Update: Es bleiben die laufende Fassung und die davor. bEng: von der davor nur, was der Rückweg braucht

	CModemLeitung m_Leitung;
	Http m_Http;
	char *m_p;					// Puffer, m_nMax Bytes
	char m_Sig[129];				// Unterschrift zu den zuletzt geholten Prüfsummen
	size_t m_n;
	volatile boolean m_bSofort, m_bZurueck, m_bRaeumen;
	TLage m_Lage;
	unsigned m_nGeprueft, m_nNeueste, m_nMax;
	enum TVorrat { Fehlt, Holt, Da } m_Vorrat;
	unsigned m_nVoll;				// für diese Fassung der Geräte war kein Platz, nur einmal melden
	CString m_Ordner;				// Anzeige: Datei m_nNr von m_nVon für diesen Ordner, m_nVon 0 = lädt gerade nichts
	unsigned m_nNr, m_nVon;
	volatile boolean m_bKern;
	enum TBadge { BadgeRuht, BadgeSucht, BadgeWill, BadgeLaedt, BadgeDa, BadgeFehlt };
	volatile TBadge m_Badge;
	u8 *m_pBadge;					// dorthin, m_nBadgeMax Bytes
	unsigned m_nBadge, m_nBadgeMax;
	const char *m_pBadgeFehler;
	static char s_BadgeFassung[4];
	static CAktualisierung *s_pIch;
};

// Stellt die Uhr nach dem Start und dann alle zwölf Stunden. Geht es nicht, nach einer, dann alle fünf Minuten wieder
class CZeitDienst : public CTask
{
public:
	CZeitDienst (CNetSubSystem *pNetz) : m_pNetz (pNetz) { SetName ("uhr"); }
	void Run (void) override;
	static void Sofort (void) { s_bSofort = TRUE; }
	static unsigned Gestellt (void) { return s_nGestellt; }	// Laufzeit in s beim letzten Mal, 0 = noch nie
private:
	CNetSubSystem *m_pNetz;
	static unsigned s_nGestellt;
	static volatile boolean s_bSofort;
};
