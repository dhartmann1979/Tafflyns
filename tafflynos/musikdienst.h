// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
// Musik im ganzen Haus ohne Cloud: Die Lieder liegen auf der SD-Karte im Ordner musik, die Sonos-Lautsprecher holen sie sich dort ab.
// Seite /musik, Stand /musik-stand, Liste /musik-liste, Befehle /musik-…
#pragma once
#include "module/boxen.h"
#include "moduldienst.h"

class CMusikDienst : public CTask
{
public:
	static void Starten (CNetSubSystem *pNetz) { s_pNetz = pNetz; Nachstarten (); }
	static void Nachstarten (void);			// sobald das Modul an ist
	static CMusikDienst *Get (void) { return s_pIch; }
	void Run (void) override;

	const char *Befehl (const char *pWas, const char *pForm, TFeld *pFeld);	// was hinter „/musik-“ steht. Leer = angenommen
	const char *Teil (const char *pName, unsigned nAb, boolean bLetztes, const u8 *p, unsigned n);	// ein Stück einer neuen Datei
	unsigned Stand (char *pZiel, unsigned nMax);	// 0 = passt nicht
	unsigned Liste (unsigned nAb, char *pZiel, unsigned nMax);
	boolean Fertig (void) const { return m_Boxen.n != 0; }

private:
	friend class CMusikServer;
	CMusikDienst (CNetSubSystem *pNetz);
	struct TTitel { char Pfad[140], Titel[80], Kuenstler[64], Album[64]; u32 nMarke, nOrdner, nBildAb, nBildLen, nGroesse; u16 nNr, nDauer; boolean bPng; };	// Pfad: ab dem Ordner musik
	enum { Hoechstens = 2000, Schlange = 8 };
	struct TAuftrag { char Was[12], Box[40], Ziel[40], Text[16]; int nWert; };
	void Suchen (void);
	void Lesen (const char *pOrdner, unsigned nTiefe);
	boolean Aufnehmen (const char *pPfad, u32 nGroesse);
	void Ordnen (void);
	int Finde (u32 nMarke) const;
	void Merken (void);
	void Ausfuehren (const TAuftrag &a);
	void Spielen (int nChef, const TAuftrag &a);
	boolean Vor (const TTitel &a, const TTitel &b) const;

	CNetSubSystem *m_pNetz;
	CModemLeitung m_Leitung;
	Http m_Http;
	char *m_pPuffer;
	Boxen m_Boxen;
	Radio m_Radio;
	TTitel *m_pTitel;
	unsigned m_nTitel;
	boolean m_bLiest, m_bSucht, m_bGesucht;
	volatile boolean m_bNeuLesen, m_bNeuSuchen;
	unsigned m_nFassung;		// zählt mit jeder Änderung der Liste
	TAuftrag m_Auftrag[Schlange];
	unsigned m_nEin, m_nAus;
	unsigned m_nGesehen;
	char m_IP[24], m_Fehler[160];
	static CMusikDienst *s_pIch;
	static CNetSubSystem *s_pNetz;
};
