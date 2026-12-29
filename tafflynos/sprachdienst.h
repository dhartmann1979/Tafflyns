// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
// Die Sprache als Aufgabe in TafflynOS: Fragen aus Webinterface, App und Mikrofon, Antworten auf den Lautsprecher
#pragma once
#include "meshdienst.h"
#include "modulschalter.h"
#include "sprache/ohr.h"
#include "sprache/sprache.h"
#include <circle/interrupt.h>

class CSprachDienst : public CTask
{
public:
	static void Starten (CNetSubSystem *pNetz, CInterruptSystem *pInterrupt) { s_pIch = new CSprachDienst (pNetz, pInterrupt); }
	static CSprachDienst *Get (void) { return s_pIch; }
	void Run (void) override;

	void Json (CString *pZiel, boolean bSuche);
	const char *Setzen (const char *pTeil, const char *pUrl, const char *pModell, const char *pSchluessel);	// Schlüssel „-“ = behalten
	const char *Fragen (const char *pText, boolean bLaut);
	const char *Mikrofon (boolean bAn);
	const char *Zuhoeren (void);			// den nächsten Satz nehmen, auch ohne Namen
	const char *Lernen (void);			// die nächsten drei Sätze sind der Name
	boolean NimmtBefehle (void) const { return modul::An (modul::Ruf) && m_pS->wahl.hoeren.da () && (m_pS->mitHaus () || m_pS->mitDenken () || m_pS->mitGoogle ()); }
	boolean Haus (const char **ppAdresse, const char **ppSchluessel) const { *ppAdresse = m_pS->wahl.haus, *ppSchluessel = m_pS->wahl.hausSchluessel; return m_pS->mitHaus (); }
	const char *Sonos (void) const { return m_pS->wahl.sonos; }	// der gewählte Lautsprecher: IP eines Sonos oder Kennung aus CMusikDienst, leer = keiner
	boolean Fertig (modul::TModul m) const;	// eingerichtet?
	boolean Frei (void) const { return !m_bNeu && !m_bTon && !m_pGast && (m_pS->lage == Sprache::Lage::Ruhe || m_pS->lage == Sprache::Lage::Fehler); }
	void Gast (class CTafflynRuf *p) { m_pGast = p; }	// Befehl eines Tafflyns: Ton holen, Antwort zurückgeben
	const char *GoogleCode (const char *pCode);	// nach der Anmeldung im Browser
	void Stop (void) { m_Hoer = m_bMikro ? Wacht : Taub; }

private:
	enum THoer { Taub, Wacht, Lernt, Horcht };
	CSprachDienst (CNetSubSystem *pNetz, CInterruptSystem *pInterrupt);
	void Laden (void);
	boolean Sichern (void);
	void Schalter (void);		// was gerade an und aus ist
	void Bearbeiten (void);
	void Suchen (void);
	friend class CMikrofon;
	friend class CAnsage;
	void Satz (const s16 *pTon, unsigned n);	// vom Mikrofon
	static CSprachDienst *s_pIch;
	CNetSubSystem *m_pNetz;
	CInterruptSystem *m_pInterrupt;
	CModemLeitung m_Leitung;
	Sprache *m_pS;
	char m_GoogleCode[300];
	volatile boolean m_bGoogle;
	class CTafflynRuf *volatile m_pGast;
	boolean Stimme (const char *pText, u8 *pZiel, size_t nMax, size_t *pLaenge);	// aus dem Vorrat auf der Karte oder frisch
	void GastBearbeiten (void);
	boolean m_bMikro, m_bMikroStumm, m_bMikroAufgabe, m_bMikroDa, m_bLaut, m_bNeu, m_bTon, m_bSuche;
	volatile THoer m_Hoer;
	unsigned m_nHorchtBis;
	char m_Frage[400], m_Antwort[900];
	unsigned m_nNr;				// zählt Antworten, damit die Seite Neues erkennt
	s16 *m_pTon;				// die Aufnahme, 16 kHz
	unsigned m_nTon;
	u8 *Ansage (void);
	boolean Puffer (void);			// holt den für die Dienste, wenn er fehlt
	void Aufraeumen (void);			// gibt alles Große zurück, sobald es niemand mehr braucht
	char *m_pPuffer;
	unsigned m_nGebraucht, m_nHoeren;	// Sekunde der letzten Arbeit; so viele Lautsprecher holen gerade die Ansage
	u8 *m_pAnsage;				// die letzte Antwort als WAV
	size_t m_nAnsage;
	char m_Pfad[24];			// unter diesem geheimen Namen holt der Sonos sie ab
	Ohr m_Ohr;
	Ohr::Muster m_Name[Ohr::kMuster];
	unsigned m_nGelernt;
	struct { char IP[16], Name[33]; } m_Sonos[8];
	unsigned m_nSonos;
	struct { unsigned nQuelle, nStaerke, nStreng, nPause; } m_Mikro;	// Quelle: 0 von selbst, 1 I2S, 2 USB
	unsigned m_nMikroArt;
	boolean UsbDa (void);
};
