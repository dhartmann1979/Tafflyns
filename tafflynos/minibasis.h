// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
// Abgleich mit TafflynOS Mini (docs/65-abgleich.md): Sicherungen von dort holen, Ort und Zeitungen auf beiden Seiten gleich halten.
// TafflynOS meldet sich dort an wie eine Smartwatch (docs/49), ein Mensch vergleicht die Zahl. Gegenstück: firmware/basis/main/abgleich.cpp
#pragma once
#include <circle/net/netsubsystem.h>
#include <circle/net/socket.h>
#include <circle/sched/task.h>
#include <circle/string.h>
#include "meshdienst.h"
#include "moduldienst.h"
#include "sprache/http.h"

class CMiniBasis : public CTask
{
public:
	static void Starten (CNetSubSystem *pNetz) { s_pIch = new CMiniBasis (pNetz); }
	static CMiniBasis *Get (void) { return s_pIch; }
	void Run (void) override;

	const char *Befehl (const char *pWas, const char *pForm, TFeld *pFeld);	// suchen, koppeln (ip), nein, weg (k), jetzt. Leer = hat geklappt
	static const char *Uebernimm (const char *pStand, CString *pHin);	// Ort und Zeitungen einer anderen Basis: {"ort":{…},"zeitungen":{…}}, der Ort darf fehlen
	void Angaben (CString *pZiel) const;		// {"liste":[…],"funde":[…],"sucht":…,"zahl":"1234","fehler":"…"}

private:
	enum { Plaetze = 4, Funde = 8, Puffer = 24576 };
	struct TMini { char k[9], Name[33], IP[16]; u8 Schluessel[32]; };	// so auf der Karte, neue Felder nur hinten
	struct TLage { char Frage[33]; u32 z; unsigned nWieder, nUm; char Fehler[100]; };	// nWieder: Laufzeit. nUm: Uhrzeit des letzten Abgleichs
	struct TFund { char Name[33], IP[16]; };

	CMiniBasis (CNetSubSystem *pNetz);
	void Laden (void);
	boolean Sichern (void);
	void Suche (void);
	int Post (const char *pIP, const char *pText);		// HTTP-Status, Antwort in m_pAntwort
	void Koppeln (void);
	void Warten (void);
	const char *Frage (int i, const char *pWas);		// Antwort in m_pText. Leer = gut
	const char *Abgleich (int i);
	const char *Hole (int i, const char *pK, u32 nNr, unsigned nBytes, u32 nZeit);
	const char *Einstellungen (int i);
	void Finde (int i);					// hat der Router ihr eine andere Adresse gegeben?

	static CMiniBasis *s_pIch;
	CNetSubSystem *m_pNetz;
	CModemLeitung m_Leitung;
	Http m_Http;
	char *m_pAntwort, *m_pText, *m_pBau;
	TMini m_Mini[Plaetze];
	TLage m_Lage[Plaetze];
	unsigned m_nMini;
	TFund m_Fund[Funde];
	unsigned m_nFunde;
	boolean m_bSucht;
	char m_ZielIP[16], m_Zahl[5], m_Fehler[120];
	TMini m_Neu;						// wartet auf das Ja, solange m_Zahl steht
	unsigned m_nNeuSeit;
	unsigned m_nWeg;					// Bit je Mini: wird entfernt
};
