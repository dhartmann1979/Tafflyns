// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
// Abgleich mit TafflynOS Mini (docs/65-abgleich.md): Sicherungen von dort holen, Einstellungen auf beiden Seiten gleich halten. Im Heimnetz
// über HTTP, sonst über den MQTT-Server der Brücke im Funkland, dann ohne Ort und Sicherungen.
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

	const char *Befehl (const char *pWas, const char *pForm, TFeld *pFeld);	// suchen, koppeln (ip: Adresse oder Kennung im Funkland), nein, weg (k), jetzt. Leer = hat geklappt
	static const char *Uebernimm (const char *pStand, CString *pHin);	// Ort und Zeitungen einer anderen Basis: {"ort":{…},"zeitungen":{…}}, der Ort darf fehlen
	void UpdateJson (CString *pZiel) const;		// für updateliste.h
	const char *Nachsehen (const char *pK);		// diese Mini soll nach einer neuen Fassung sehen
	void Angaben (CString *pZiel) const;		// {"liste":[…],"funde":[…],"sucht":…,"zahl":"1234","fehler":"…"}

private:
	enum { Plaetze = 4, Funde = 8, Puffer = 24576 };
	struct TMini { char k[9], Name[33], IP[16]; u8 Schluessel[32]; };	// so auf der Karte, neue Felder nur hinten
	struct TLage { char Frage[33]; u32 z; unsigned nWieder, nUm; char Fehler[100]; boolean bFern, bZuletztFern; };	// nWieder: Laufzeit. nUm: Uhrzeit des letzten Abgleichs
	struct TNetz { char k[9], Netz[9]; };		// Kennung im Funkland, eigene Datei: So lesen auch ältere Fassungen die Liste noch
	struct TFund { char Name[33], IP[16]; };
	struct TWerte { char Fassung[16], Neu[16], Board[32], Ging[120]; int nProzent, nLast, nGrad, nFrei, nRSSI, nSeit; unsigned nUm, nWieder; boolean bWeg; };	// nUm: Sekunden seit dem Start, 0 = noch keine. bWeg: antwortet gerade nicht

	CMiniBasis (CNetSubSystem *pNetz);
	void Laden (void);
	boolean Sichern (void);
	void Suche (void);
	int Post (const char *pWo, const char *pText, const TMini *pMini = 0);	// pWo: IP oder Kennung im Funkland. pMini: dessen Schlüssel. HTTP-Status, Antwort in m_pAntwort
	int PostFern (const char *pNetz, const char *pText, const TMini *pMini);
	void Koppeln (void);
	void Warten (void);
	const char *Frage (int i, const char *pWas);		// Antwort in m_pText. Leer = gut
	const char *Abgleich (int i);
	const char *Hole (int i, const char *pK, u32 nNr, unsigned nBytes, u32 nZeit);
	const char *Einstellungen (int i);
	const char *Gleiches (CString *pHin);			// Schalter und Radiosender aus m_pText, pHin wie bei Uebernimm
	void NetzMerken (int i, const char *pNetz);
	void Werte (int i);					// Fassung, Fortschritt und Messwerte für die Update-Liste
	// Funkland (docs/65-abgleich.md): Freunde, Stationen, Funkwege und Briefe von hier, solange dort jemand hinsieht. Briefe von dort gehen hier hinaus
	void Funkland (int i);
	const char *Schicken (int i, char cWas, const char *pText, u32 nMarke);
	unsigned Stationen (char *pZiel, unsigned nMax, boolean bOrt);
	void Finde (int i);					// hat der Router ihr eine andere Adresse gegeben?

	static CMiniBasis *s_pIch;
	CNetSubSystem *m_pNetz;
	CModemLeitung m_Leitung;
	Http m_Http;
	char *m_pAntwort, *m_pText, *m_pBau;
	u8 *m_pHin;
	TMini m_Mini[Plaetze];
	TLage m_Lage[Plaetze];
	char m_Netz[Plaetze][9], m_NeuNetz[9];
	unsigned m_nMini;
	TFund m_Fund[Funde];
	unsigned m_nFunde;
	boolean m_bSucht;
	char m_ZielIP[16], m_Zahl[5], m_Fehler[120];
	TMini m_Neu;						// wartet auf das Ja, solange m_Zahl steht
	unsigned m_nNeuSeit;
	TWerte m_Werte[Plaetze];
	struct TFunk { unsigned nWieder, nStationen, nFertig; u32 Fertig[8]; boolean bWar; } m_Funk[Plaetze];	// nStationen: Laufzeit, seit der sie dort liegen. Fertig: schon verschickte Briefe
	char *m_pFunk;
	unsigned m_nNachsehen;					// Bit je Mini
	unsigned m_nWeg;					// Bit je Mini: wird entfernt
};
