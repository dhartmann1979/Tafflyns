// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
#include "netzdienste.h"
#include <circle/net/in.h>
#include <circle/net/socket.h>
#include <circle/netdevice.h>
#include <circle/util.h>
#include <circle/logger.h>

static const u8 kIch[] = {192, 168, 4, 1};
static const u8 kKeks[] = {0x63, 0x82, 0x53, 0x63};

// Handys merken sich ihre Adresse vom letzten Mal und bestehen darauf. Ist sie frei, bekommen sie sie wieder: Ein Nein wirft manche erst einmal aus dem WLAN
u8 CDhcpDienst::Adresse (const u8 *pMAC, const u8 *pWunsch)
{
	const unsigned n = sizeof m_Platz / sizeof m_Platz[0];
	for (unsigned i = 0; i < n; i++) if (m_Platz[i].bBelegt && !memcmp (m_Platz[i].MAC, pMAC, 6)) return 10 + i;
	unsigned i = n;
	if (pWunsch && !memcmp (pWunsch, kIch, 3) && pWunsch[3] >= 10 && pWunsch[3] < 10 + n && !m_Platz[pWunsch[3] - 10].bBelegt) i = pWunsch[3] - 10;
	for (unsigned k = 0; i == n && k < n; k++) if (!m_Platz[(m_nNaechster + k) % n].bBelegt) i = (m_nNaechster + k) % n;
	if (i == n) i = m_nNaechster % n;		// volle Liste: der älteste Platz
	m_nNaechster = i + 1;
	m_Platz[i].bBelegt = TRUE;
	memcpy (m_Platz[i].MAC, pMAC, 6);
	return 10 + i;
}

void CDhcpDienst::Run (void)
{
	CSocket S (m_pNetz, IPPROTO_UDP);
	if (S.Bind (67) < 0 || S.SetOptionBroadcast (TRUE) < 0) return;
	static u8 p[FRAME_BUFFER_SIZE], a[300];
	while (1)
	{
		CIPAddress Quelle;
		u16 nPort;
		const int n = S.ReceiveFrom (p, sizeof p, 0, &Quelle, &nPort);
		if (n < 241 || p[0] != 1 || p[1] != 1 || p[2] != 6 || memcmp (p + 236, kKeks, 4)) continue;
		u8 nArt = 0;
		boolean bAndere = FALSE;
		const u8 *pWunsch = 0;
		for (int i = 240; i < n && p[i] != 255;)
		{
			if (p[i] == 0) { i++; continue; }
			if (i + 1 >= n || i + 2 + p[i+1] > n) break;
			if (p[i] == 53 && p[i+1] == 1) nArt = p[i+2];
			if (p[i] == 50 && p[i+1] == 4) pWunsch = p + i + 2;
			if (p[i] == 54 && p[i+1] == 4) bAndere = memcmp (p + i + 2, kIch, 4) != 0;
			i += 2 + p[i+1];
		}
		if ((nArt != 1 && nArt != 3) || bAndere) continue;
		memset (a, 0, sizeof a);
		a[0] = 2; a[1] = 1; a[2] = 6;
		memcpy (a + 4, p + 4, 4);
		a[10] = 0x80;				// Antwort als Rundruf: Das Handy hat noch keine Adresse
		memcpy (a + 16, kIch, 4);
		a[19] = Adresse (p + 28, pWunsch);
		const u8 nPlatz = a[19];
		memcpy (a + 20, kIch, 4);
		memcpy (a + 28, p + 28, 16);
		memcpy (a + 236, kKeks, 4);
		u8 *o = a + 240;
		// Wer eine fremde Adresse behalten will, bekommt ein Nein und fragt neu
		boolean bNein = FALSE;
		if (nArt == 3 && pWunsch) bNein = memcmp (pWunsch, a + 16, 4) != 0;
		*o++ = 53; *o++ = 1; *o++ = nArt == 1 ? 2 : bNein ? 6 : 5;
		*o++ = 54; *o++ = 4; memcpy (o, kIch, 4); o += 4;
		if (bNein) memset (a + 16, 0, 4);
		else
		{
			static const u8 kRest[] = {51, 4, 0, 0, 0x0E, 0x10, 1, 4, 255, 255, 255, 0, 3, 4, 192, 168, 4, 1, 6, 4, 192, 168, 4, 1};
			memcpy (o, kRest, sizeof kRest);
			o += sizeof kRest;
			static const char kSeite[] = "http://192.168.4.1/";
			*o++ = 114; *o++ = sizeof kSeite - 1; memcpy (o, kSeite, sizeof kSeite - 1); o += sizeof kSeite - 1;	// Einrichtungsseite (RFC 8910)
		}
		*o++ = 255;
		CLogger::Get ()->Write ("dhcp", LogNotice, "Geraet ..:%02x:%02x %s, Antwort %s 192.168.4.%u", p[32], p[33], nArt == 1 ? "sucht" : "bestellt", bNein ? "nein," : "", (unsigned) nPlatz);
		CIPAddress Alle;
		Alle.SetBroadcast ();
		S.SendTo (a, sizeof a, 0, Alle, 68);
	}
}

void CNamenDienst::Run (void)
{
	CSocket S (m_pNetz, IPPROTO_UDP);
	if (S.Bind (53) < 0) return;
	static u8 p[FRAME_BUFFER_SIZE + 16];
	while (1)
	{
		CIPAddress Quelle;
		u16 nPort;
		const int n = S.ReceiveFrom (p, FRAME_BUFFER_SIZE, 0, &Quelle, &nPort);
		if (n < 17 || (p[2] & 0xF8) || p[4] || p[5] != 1) continue;	// genau eine Frage
		int i = 12;
		while (i < n && p[i] && p[i] < 64) i += p[i] + 1;
		if (i + 5 > n || p[i]) continue;
		const boolean bA = p[i+1] == 0 && p[i+2] == 1;
		i += 5;
		p[2] = 0x84 | (p[2] & 1); p[3] = 0;
		memset (p + 6, 0, 6);
		if (n < 300)
		{
			char Name[64];		// nur zum Nachsehen: wonach fragt das Handy?
			unsigned k = 0;
			for (int j = 13; j < n && p[j] && k < sizeof Name - 1; j++) Name[k++] = p[j] < 32 ? '.' : (char) p[j];
			Name[k] = 0;
			CLogger::Get ()->Write ("dns", LogNotice, "%s", Name);
		}
		if (bA)
		{
			static const u8 kAntwort[] = {0xC0, 12, 0, 1, 0, 1, 0, 0, 0, 5, 0, 4, 192, 168, 4, 1};
			p[7] = 1;
			memcpy (p + i, kAntwort, sizeof kAntwort);
			i += sizeof kAntwort;
		}
		S.SendTo (p, i, 0, Quelle, nPort);
	}
}
