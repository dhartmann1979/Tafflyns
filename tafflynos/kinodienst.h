// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
// Das Kino: liest den Filmordner einer NAS einmal ganz ein und danach jede Nacht, was sich geändert hat. Das Programm samt Plakaten steht in SD:/filme.db,
// die Filme bleiben auf der NAS. Dazu YouTube-Highlights. TafflynOS schreibt nie auf die NAS
#pragma once
#include "module/filmleser.h"
#include "module/highlights.h"
#include "moduldienst.h"

class CKinoDienst : public CTask
{
public:
	static void Starten (CNetSubSystem *pNetz) { s_pNetz = pNetz; Nachstarten (); }
	static void Nachstarten (void);			// sobald das Modul an ist
	static CKinoDienst *Get (void) { return s_pIch; }
	void Run (void) override;

	const char *Befehl (const char *pWas, const char *pForm, TFeld *pFeld);	// „nas“ prüft den Zugang gleich, das dauert ein paar Sekunden
	unsigned Auskunft (const char *pWas, const char *pParams, TFeld *pFeld, char *pZiel, unsigned nMax);	// „stand“, „filme“, „film“
	boolean Fertig (void) const { return m_bAn || m_Highlights.n; }

private:
	friend class CKinoServer;
	friend class CKinoNetz;
	CKinoDienst (void);
	void Oeffnen (void);
	void Leeren (void);
	void Zaehlen (void);
	boolean Merken (void);
	void Anhalten (void);
	void Stelle (boolean bSofort);			// wie weit der laufende Film ist, auf die Karte
	const char *Verbinden (const char *pForm, TFeld *pFeld);
	void Stand (Schreiber &s);
	Filmrolle *Oeffne (u32 nId, char *pArt);	// eigene Verbindung. 0 = geht nicht, sonst mit delete schließen
	u8 *Plakat (u32 nId, unsigned *pLaenge, boolean *pPng);	// mit delete [] freigeben
	CModemLeitung m_Leitung;
	Smb m_Smb;
	Filmliste m_Liste;
	FilmLeser m_Leser;
	Highlights m_Highlights;
	char m_Pfad[340];
	SmbZiel m_Ziel;
	boolean m_bAn, m_bLiest;
	volatile boolean m_bJetzt;
	unsigned m_nFassung, m_nFilme, m_nWeg, m_nNaechste;	// nWeg: aus dem Programm genommen, nNaechste: Uptime
	char m_Fehler[160], m_Plakate[100];
	struct { u32 nId; char Titel[120]; unsigned nStelle, nSeit, nGeschrieben; boolean bAn, bOffen; } m_Laeuft;	// nSeit: Uptime der letzten Meldung
	static CNetSubSystem *s_pNetz;
	static CKinoDienst *s_pIch;
};
