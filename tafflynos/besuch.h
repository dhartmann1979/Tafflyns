// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
// Tafflyns aus der Tafflyns-App zu Besuch: Die App findet die Basis von selbst und meldet, wer da ist (tafflyn/besuch.hpp).
// Über die Funkbrücke treffen sie die Tafflyns auf den Geräten. Keine Anmeldung, dafür geht auch nur durch, was Tafflyns einander sagen
#pragma once
#include <circle/net/ipaddress.h>
#include <circle/net/netsubsystem.h>
#include <circle/net/socket.h>
#include <circle/sched/task.h>
#include <circle/string.h>
#include "tafflyn/besuch.hpp"

class CBesuch : public CTask
{
public:
	static void Starten (CNetSubSystem *pNetz) { s_pIch = new CBesuch (pNetz); }
	static CBesuch *Get (void) { return s_pIch; }
	void Run (void) override;
	void Funk (const u8 *p, unsigned n);		// von der Brücke gehört, weiter an die Gäste
	void NachbarnJson (CString *pZiel, boolean bErster);	// wie die Tafflyns an der Brücke, dazu „besuch“
	void BewohnerJson (CString *pZiel, boolean bErster);	// für Tafflyns Welt

private:
	enum { Hoechstens = 24, Frist = 20 };
	struct TGast { tafflyn::besuch::Gast g; CIPAddress IP; u16 nPort; unsigned nZuletzt, nSekunde, nPakete; u64 nAb; };
	CBesuch (CNetSubSystem *pNetz) : m_pNetz (pNetz), m_pSocket (0), m_nGaeste (0) { SetName ("besuch"); }
	void Empfangen (u8 *p, unsigned n, const CIPAddress &rVon, u16 nPort);
	void Weiter (const u8 *p, unsigned n, const char *pGruppe, const CIPAddress *pAusser, u16 nAusser);
	static CBesuch *s_pIch;
	CNetSubSystem *m_pNetz;
	CSocket *m_pSocket;
	TGast m_Gast[Hoechstens];
	unsigned m_nGaeste;
};
