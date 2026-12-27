// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
// Wetter, Radio und Sicherungen als Aufgaben in TafflynOS. Seite /module, Zustand /module-stand, Befehle /modul-…
#pragma once
#include "meshdienst.h"
#include "module/radio.h"
#include "module/tresor.h"

typedef boolean TFeld (const char *pForm, const char *pName, char *pZiel, unsigned nMax);

namespace sicherung
{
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
	// Verschlüsselte Sicherung nach pZiel. Leer = hat geklappt
	const char *Sichern (const char *pPasswort, u8 *pZiel, unsigned *pLaenge);
	const char *Einspielen (const char *pPasswort, const u8 *pDaten, unsigned n);	// danach startet die Basis neu

private:
	friend class CRadioDienst;
	CModulDienst (CNetSubSystem *pNetz);
	void Laden (void);
	boolean SenderSichern (void);
	void Radiolauf (void);			// eigene Aufgabe, damit Tasten nicht auf das Internet warten
	void Nachts (void);
	void Liste (void);
	static CModulDienst *s_pIch;
	CModemLeitung m_Netz, m_Heim;
	Http m_HttpNetz, m_HttpHeim;
	char *m_pNetzPuffer, *m_pHeimPuffer;
	Wetter m_Wetter;
	Radio m_Radio;
	boolean m_bWetterNeu;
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
	char m_Kopie[7][11];			// „2026-12-26“, neueste zuerst
	unsigned m_nKopien;
	boolean m_bKopieFehler, m_bPackt;
};
