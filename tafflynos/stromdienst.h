// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
// Spotify und YouTube Music für die Musikanlage. Die Aufrufe ins Internet laufen in einer eigenen Aufgabe, die Seite wartet darauf
#pragma once
#include "module/streaming.h"
#include "moduldienst.h"

class CStromDienst : public CTask
{
public:
	static CStromDienst *Get (void) { return s_pIch; }
	CStromDienst (CNetSubSystem *pNetz);
	void Run (void) override;
	const char *Befehl (const char *pWas, const char *pForm, TFeld *pFeld, char *pAntwort);	// „sp-…“ und „yt-…“
	unsigned Auskunft (const char *pWas, const char *pSuche, char *pZiel, unsigned nMax);	// „sp-listen“, „sp-suche“, „sp-geraete“
	void Stand (Schreiber &s);	// hängt "sp" und "yt" an

private:
	const char *Rufe (const char *pWas, const char *pA, const char *pB, char *pZiel, unsigned nMax);
	void Tun (void);
	void Merken (void);
	boolean Puffer (void);		// holt sie bei Bedarf. Run gibt sie zurück, wenn eine Weile niemand etwas will
	CModemLeitung m_Leitung;
	Http m_Http;
	char *m_pPuffer;
	Spotify m_Spotify;
	YouTube m_YouTube;
	enum { Frei, Belegt, Wartet, Fertig };
	volatile int m_nLage;
	char m_Was[12], m_A[1400], m_B[80], m_Fehler[200], m_Verloren[200];
	char *m_pAus;
	unsigned m_nAus, m_nGesehen, m_nGebraucht;
	static CStromDienst *s_pIch;
};
