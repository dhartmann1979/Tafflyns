// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
// Nur im Einrichtungs-WLAN: vergibt Adressen (DHCP) und schickt jede Namensfrage hierher, damit das Handy die Seite von selbst öffnet
#pragma once
#include <circle/net/netsubsystem.h>
#include <circle/sched/task.h>

class CDhcpDienst : public CTask
{
public:
	CDhcpDienst (CNetSubSystem *pNetz) : m_pNetz (pNetz) { SetName ("dhcp"); }
	void Run (void) override;
private:
	u8 Adresse (const u8 *pMAC, const u8 *pWunsch);
	CNetSubSystem *m_pNetz;
	struct { u8 MAC[6]; boolean bBelegt; } m_Platz[40] = {};
	unsigned m_nNaechster = 0;
};

class CNamenDienst : public CTask
{
public:
	CNamenDienst (CNetSubSystem *pNetz) : m_pNetz (pNetz) { SetName ("dns"); }
	void Run (void) override;
private:
	CNetSubSystem *m_pNetz;
};
