// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
// Mehrere TafflynOS halten sich gleich (docs/65-abgleich.md): direkt im Heimnetz und, wenn gewünscht, über einen MQTT-Server. Was hinausgeht, steht in abgleich/fern.h
#pragma once
#include <circle/net/ipaddress.h>
#include <circle/net/netsubsystem.h>
#include <circle/net/socket.h>
#include <circle/sched/task.h>
#include <circle/string.h>
#include "abgleich/fern.h"
#include "meshdienst.h"
#include "moduldienst.h"

class CFernabgleich : public CTask, private Fern::Haus
{
public:
	static void Starten (CNetSubSystem *pNetz) { s_pIch = new CFernabgleich (pNetz); }
	static CFernabgleich *Get (void) { return s_pIch; }
	void Run (void) override;

	const char *Befehl (const char *pWas, const char *pForm, TFeld *pFeld);	// neu, code (code), aus, name (name), weg (art, host …), jetzt. Leer = hat geklappt
	void Angaben (CString *pZiel) const;

private:
	friend class CFernServer;
	enum : u16 { Anschluss = 4292 };
	enum TServer : u8 { Keiner = 0, Modul = 1, Eigener = 2 };		// Modul: derselbe wie beim MQTT-Modul im Funkland
	CFernabgleich (CNetSubSystem *pNetz);
	void Laden (void);
	boolean Sichern (void);
	void Neu (void);			// nach jeder Änderung
	void Serverlauf (void);			// eigene Aufgabe: Das Verbinden darf warten, das Heimnetz läuft weiter
	void Servertakt (u32 ms);
	void ServerNeu (void);
	static void Gekommen (void *pWer, const char *pThema, const uint8_t *p, size_t n);

	int liste (Fern::Eintrag *z, int nMax) override;
	bool lies (uint32_t nKennung, uint32_t nAb, uint8_t *z, size_t n) override;
	bool fehlt (const Fern::Eintrag &e) override;
	void nimm (const Fern::Eintrag &e, const uint8_t *p) override;
	size_t wahl (bool bOrt, uint8_t *z, size_t nMax) override;
	void wahlDa (const uint8_t *p, size_t n, bool bOrt) override;
	void sende (uint8_t nWege, const uint8_t *p, size_t n) override;
	void zufall (uint8_t *z, size_t n) override;

	static CFernabgleich *s_pIch;
	CNetSubSystem *m_pNetz;
	CSocket *m_pSocket;
	CModemLeitung m_Leitung;
	MqttZiel m_Eigen, m_Ziel;		// m_Ziel gilt gerade
	MqttZugang *m_pServer;
	Fern *m_pFern;
	u32 m_ID;
	char m_Code[25], m_Name[33];
	u8 m_nServer;
	boolean m_bNeu, m_bServerNeu, m_bDrin = FALSE;	// drin: Die andere Aufgabe arbeitet gerade mit m_pFern
	struct TWo { u32 nID, nIP; } m_Wo[Fern::kBasen];	// im Heimnetz, so geht nicht alles an alle
	unsigned m_nWo;
	u8 *m_pStand;				// was gerade jemand holt
	unsigned m_nStand, m_nStandSeit;
	u32 m_nStandKennung, m_nStandZeit;
	char m_Fehler[100];
};
