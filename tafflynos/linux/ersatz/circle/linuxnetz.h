// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (c) 2026 Daniel (GitHub: dhartmann1979). Ersatz für die gleichnamige Datei von Circle, wenn TafflynOS auf einem Linux-Kern läuft
// Netzwerkkarte des Kerns als CNetDevice. TafflynOS behält seine eigene Netzwerkschicht und liest und schreibt ganze Pakete
#pragma once
#include <circle/macaddress.h>
#include <circle/netdevice.h>
class CLinuxNetz : public CNetDevice
{
public:
	CLinuxNetz (TNetDeviceType Typ) : m_Typ (Typ), m_nNr (-1) {}
	boolean Initialize (void);			// FALSE: So eine Karte gibt es hier nicht
	TNetDeviceType GetType (void) override { return m_Typ; }
	const CMACAddress *GetMACAddress (void) const override { return &m_MAC; }
	boolean SendFrame (const void *pBuffer, unsigned nLength) override;
	boolean ReceiveFrame (void *pBuffer, unsigned *pResultLength) override;
	boolean IsLinkUp (void) override;
	boolean UpdatePHY (void) override { return TRUE; }
	boolean SetMulticastFilter (const u8 Groups[][MAC_ADDRESS_SIZE]) override { return TRUE; }	// die Karte nimmt alles für Gruppen an
private:
	TNetDeviceType m_Typ;
	int m_nNr;
	CMACAddress m_MAC;
};
