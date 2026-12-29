// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
// Musik von einer NAS: liest die Freigabe einmal ganz ein und danach jede Nacht, was sich geändert hat. Das Verzeichnis samt Covern steht in SD:/musik.db,
// die Musik selbst bleibt auf der NAS. TafflynOS schreibt dort nie etwas
#pragma once
#include "module/nasleser.h"
#include "moduldienst.h"

class CNasDienst : public CTask
{
public:
	static CNasDienst *Get (void) { return s_pIch; }
	CNasDienst (CNetSubSystem *pNetz);
	void Run (void) override;

	const char *Befehl (const char *pWas, const char *pForm, TFeld *pFeld);	// „nas“ prüft den Zugang gleich, das dauert ein paar Sekunden
	void Stand (Schreiber &s);
	unsigned Alben (u32 nAb, char *pZiel, unsigned nMax);
	unsigned Lieder (const char *pSuche, u32 nAlbum, char *pZiel, unsigned nMax);	// pSuche oder ein Album

	boolean Lied (u32 nId, Sammlung::Lied *pZiel);
	unsigned Album (u32 nAlbum, u32 *pZiel, unsigned nMax);
	unsigned Zufall (u32 *pZiel, unsigned nMax);
	unsigned Zahl (void) const { return m_nLieder; }
	u8 *Cover (u32 nAlbum, unsigned *pLaenge, boolean *pPng);	// mit delete [] freigeben
	Quelle *Oeffne (const Sammlung::Lied &rLied);			// eigene Verbindung. 0 = geht nicht, sonst mit delete schließen

private:
	void Oeffnen (void);
	void Leeren (void);
	void Zaehlen (void);
	boolean Merken (void);
	void Anhalten (void);
	CNetSubSystem *m_pNetz;
	CModemLeitung m_Leitung;
	Smb m_Smb;
	Sammlung m_Sammlung;
	NasLeser m_Leser;
	char m_Pfad[340];
	SmbZiel m_Ziel;
	boolean m_bAn, m_bLiest;
	volatile boolean m_bJetzt;
	unsigned m_nFassung, m_nLieder, m_nAlben, m_nWeg, m_nNaechste;	// nWeg: aus der Sammlung genommen, nNaechste: Uptime
	char m_Fehler[160];
	static CNasDienst *s_pIch;
};
