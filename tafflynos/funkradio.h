// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
// Radio auf den Tafflyns: holt einen gemerkten Sender (MP3) aus dem Internet und funkt ihn über die Brücke per ESP-NOW (funkton.h).
// Nur solange ein Tafflyn zuhört. Zwei Aufgaben: eine wartet auf das Netz, die andere hält den Takt
#pragma once
#include "funkton.h"
#include "meshdienst.h"
#include "module/wetter.h"

class CFunkRadio : public CTask
{
public:
	static void Starten (CNetSubSystem *pNetz);
	static CFunkRadio *Get (void) { return s_pIch; }
	void Run (void) override;

	boolean Bietet (void) const;		// Tafflyns dürfen einschalten
	boolean Funk (const u8 *p, unsigned n);	// ein Paket aus dem Funk. TRUE = gehörte hierher
	const char *Setzen (boolean bAn, int nSender);	// nSender < 0: unverändert
	void Json (Schreiber &s);

private:
	friend class CFunkTakt;
	enum { Vorrat = 1 << 18, Vorlauf = 1500 };
	CFunkRadio (CNetSubSystem *pNetz);
	void Takt (void);			// eigene Aufgabe
	boolean Hoert (void) const;
	boolean Spielen (const char *pUrl);	// FALSE = der Sender geht nicht
	void Titel (const char *p);
	void Laden (void);
	boolean Sichern (void);
	static CFunkRadio *s_pIch;
	CModemLeitung m_Netz;
	Tls m_Tls;
	funkton::Wandler m_Wandler;
	funkton::Sender m_Sender;
	u8 *m_pVorrat;
	volatile unsigned m_nEin, m_nAus;	// laufen durch, Platz ist der Rest
	volatile unsigned m_nAuftrag;		// zählt mit jedem Senderwechsel
	unsigned m_nStrom;			// für diesen Auftrag wurde der Vorrat geleert
	boolean m_bAn, m_bSpielt;
	char m_Url[256];			// der gewählte Sender, leer = der erste der Liste
	unsigned m_nKbit;
	const char *m_pFehler;
	char m_Titel[100];
};
