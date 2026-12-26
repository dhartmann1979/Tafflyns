// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
// Sucht Funkbrücken (ESP32, WLAN zu ESP-NOW) im Heimnetz, koppelt sich mit einer und hält die Leitung (tafflyn/draht.hpp)
#pragma once
#include <circle/net/ipaddress.h>
#include <circle/net/netsubsystem.h>
#include <circle/net/socket.h>
#include <circle/sched/task.h>
#include <circle/string.h>
#include "tafflyn/draht.hpp"

class CBruecke : public CTask
{
public:
	static void Starten (CNetSubSystem *pNetz) { s_pIch = new CBruecke (pNetz); }
	static CBruecke *Get (void) { return s_pIch; }	// 0 im Einrichtungs-WLAN
	void Run (void) override;

	void Json (CString *pZiel);
	boolean Koppeln (const char *pKennung);		// 12 Hexziffern aus Json()
	boolean Bestaetigen (void);			// der Mensch sagt: beide Zahlen sind gleich
	void Trennen (void);				// bricht auch ein laufendes Koppeln ab
	boolean Meldung (const char *pText);

private:
	enum TKopplung { Ruhe, WartetPubB, Vergleich };
	struct TFund { u8 ID[6]; CIPAddress IP; unsigned nGesehen; tafflyn::draht::Hier Hier; };
	struct TNachbar { s8 rssi; u8 nHer; char Name[25]; };

	CBruecke (CNetSubSystem *pNetz);
	void Empfangen (const u8 *p, unsigned n, const CIPAddress &rVon);
	void Daten (tafflyn::draht::Inhalt i, const u8 *p, unsigned n);
	void Senden (const u8 *p, unsigned n, const CIPAddress &rAn);
	void Takt (unsigned nJetzt);
	void PruefeFertig (void);

	static CBruecke *s_pIch;
	CNetSubSystem *m_pNetz;
	CSocket *m_pSocket;
	u8 m_ID[6];
	TFund m_Fund[8];
	unsigned m_nFunde;

	// gemerkt auf der SD-Karte
	boolean m_bGekoppelt;
	u8 m_Partner[6];
	char m_PartnerName[25];
	tafflyn::draht::Schluessel m_Schluessel;

	TKopplung m_Kopplung;
	unsigned m_nKopplungSeit;
	const char *m_pHinweis;
	u8 m_NeuID[6];
	CIPAddress m_NeuIP;
	u8 m_Geheim[32], m_Pub[32];
	tafflyn::draht::Schluessel m_Neu;
	boolean m_bMenschJa, m_bBrueckeJa;

	tafflyn::draht::Sitzung m_Sitzung;
	CIPAddress m_IP;
	unsigned m_nGehoert, m_nLetzteSuche, m_nLetzterGruss, m_nLetzterTakt;
	u32 m_nFrei, m_nKleinster, m_nLaufzeit, m_nPakete;
	u8 m_nKanal;
	TNachbar m_Nachbar[24];
	unsigned m_nNachbarn;
};

// Text für JSON: Anführungszeichen, Schrägstriche und Steuerzeichen entschärft
void JsonText (CString *pZiel, const char *pText);
