// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
#include "wlansuche.h"
#include "bruecke.h"
#include <circle/logger.h>
#include <circle/sched/scheduler.h>
#include <circle/timer.h>
#include <circle/util.h>
#ifndef TAFFLYN_EMULATOR
#include <wlan/bcm4343.h>
#endif

#ifdef TAFFLYN_LINUX
#include "linux/system.h"
#endif

namespace wlansuche
{
static struct { char Name[33]; int nStark; TArt Art; } s_Netz[24];
static unsigned s_n;

static unsigned Zwei (const u8 *p) { return p[0] | p[1] << 8; }
static unsigned Vier (const u8 *p) { return Zwei (p) | Zwei (p + 2) << 16; }

// Ein Name darf beliebige Bytes enthalten, die Seite versteht aber nur UTF-8
static boolean Lesbar (const u8 *p, unsigned n)
{
	for (unsigned i = 0; i < n;)
	{
		const u8 c = p[i++];
		if (c < 32 || c == 127) return FALSE;
		if (c < 128) continue;
		unsigned k = c >= 0xC2 && c < 0xE0 ? 1 : c >= 0xE0 && c < 0xF0 ? 2 : c >= 0xF0 && c < 0xF5 ? 3 : 0;
		if (!k || i + k > n) return FALSE;
		while (k--) if ((p[i++] & 0xC0) != 0x80) return FALSE;
	}
	return n > 0;
}

// Welche Anmeldung steht in den Angaben des Routers? (RSN, IEEE 802.11 9.4.2.24)
static TArt Art (const u8 *p, unsigned n, boolean bSchutz)
{
	boolean bWPA1 = FALSE;
	for (unsigned i = 0; i + 2 <= n && i + 2 + p[i + 1] <= n; i += 2 + p[i + 1])
	{
		const u8 *d = p + i + 2;
		const unsigned l = p[i + 1];
		if (p[i] == 221 && l >= 4 && !memcmp (d, "\x00\x50\xF2\x01", 4)) bWPA1 = TRUE;
		if (p[i] != 48 || l < 8) continue;
		const unsigned nPaar = Zwei (d + 6);
		if (nPaar > 16 || 10 + 4 * nPaar > l) continue;
		const unsigned nArt = Zwei (d + 8 + 4 * nPaar);
		boolean bPSK = FALSE, bNeu = FALSE, bCCMP = FALSE;
		for (unsigned k = 0; k < nPaar; k++) if (d[11 + 4 * k] == 4) bCCMP = TRUE;
		for (unsigned k = 0; k < nArt && 14 + 4 * (nPaar + k) <= l; k++)
		{
			const u8 *a = d + 10 + 4 * (nPaar + k);
			if (memcmp (a, "\x00\x0F\xAC", 3)) continue;
			if (a[3] == 2) bPSK = TRUE;
			if (a[3] == 6 || a[3] == 8 || a[3] == 18 || a[3] == 24) bNeu = TRUE;
		}
		return bPSK ? bCCMP ? WPA2 : Alt : bNeu ? NurWPA3 : Firma;
	}
	return bWPA1 || bSchutz ? Alt : Offen;
}

static void Dazu (const char *pName, unsigned n, int nStark, TArt A)
{
	unsigned i = 0;
	while (i < s_n && (strlen (s_Netz[i].Name) != n || memcmp (s_Netz[i].Name, pName, n))) i++;
	if (i < s_n)
	{
		if (A == WPA2) s_Netz[i].Art = WPA2;	// mehrere Geräte mit demselben Namen: Eines reicht
		if (nStark <= s_Netz[i].nStark) return;
	}
	else
	{
		const unsigned nMax = sizeof s_Netz / sizeof s_Netz[0];
		if (s_n == nMax) { if (s_Netz[nMax - 1].nStark >= nStark) return; i = nMax - 1; }
		else s_n++;
		memcpy (s_Netz[i].Name, pName, n);
		s_Netz[i].Name[n] = 0;
		s_Netz[i].Art = A;
	}
	s_Netz[i].nStark = nStark;
	for (; i > 0 && s_Netz[i - 1].nStark < nStark; i--) { const auto t = s_Netz[i]; s_Netz[i] = s_Netz[i - 1]; s_Netz[i - 1] = t; }
}

// Aufbau: struct brcmf_escan_result_le und brcmf_bss_info_le. Byte für Byte gelesen, denn der Zero W verträgt keine schiefen Zugriffe
void Auswerten (const u8 *p, unsigned n)
{
	if (n < 12) return;
	unsigned nAnzahl = Zwei (p + 10);
	for (p += 12, n -= 12; nAnzahl-- && n >= 126;)
	{
		const unsigned l = Vier (p + 4), nName = p[18], ab = Zwei (p + 116), nTeile = Vier (p + 120);
		if (l < 126 || l > n || Vier (p) != 109) return;
		if (nName <= 32 && Lesbar (p + 19, nName) && ab <= l && nTeile <= l - ab)
			Dazu ((const char *) p + 19, nName, (s16) Zwei (p + 78), Art (p + ab, nTeile, p[16] & 0x10));
		p += l;
		n -= l;
	}
}

void Suchen (CBcm4343Device *pFunk)
{
	s_n = 0;
#ifdef TAFFLYN_EMULATOR
	Dazu ("Nachbar 5", 9, -71, WPA2); Dazu ("FRITZ!Box 7590 <Büro>", 22, -48, WPA2); Dazu ("Gast", 4, -80, Offen); Dazu ("Neuer Router", 12, -60, NurWPA3); Dazu ("Weit weg", 8, -89, WPA2);
#elif defined TAFFLYN_LINUX && !defined TAFFLYN_NATIV
	lx_wlan_suchen ([] (const char *p, unsigned n, int nStark, int nArt, void *) { if (Lesbar ((const u8 *) p, n)) Dazu (p, n, nStark, (TArt) nArt); }, 0, [] (unsigned n) { CScheduler::Get ()->MsSleep (n); });
#else
	static u8 s_Puffer[FRAME_BUFFER_SIZE];
	unsigned n;
	if (pFunk->Control ("escan 9"))
	{
		for (unsigned i = 0; i < 45; i++)
		{
			CScheduler::Get ()->MsSleep (100);
			while (pFunk->ReceiveScanResult (s_Puffer, &n)) Auswerten (s_Puffer, n);
		}
		pFunk->Control ("escan 0");
		CScheduler::Get ()->MsSleep (300);
		while (pFunk->ReceiveScanResult (s_Puffer, &n)) Auswerten (s_Puffer, n);
	}
#endif
	CLogger::Get ()->Write ("wlan", LogNotice, "%u WLANs gefunden", s_n);
	for (unsigned i = 0; i < s_n; i++) CLogger::Get ()->Write ("wlan", LogNotice, "%d dBm, Art %u, %s", s_Netz[i].nStark, (unsigned) s_Netz[i].Art, s_Netz[i].Name);
}

boolean Dabei (const char *pName)
{
	for (unsigned i = 0; i < s_n; i++) if (!strcmp (s_Netz[i].Name, pName)) return TRUE;
	return FALSE;
}

int ArtVon (const char *pName)
{
	for (unsigned i = 0; i < s_n; i++) if (!strcmp (s_Netz[i].Name, pName)) return s_Netz[i].Art;
	return -1;
}

void Json (CString *pZiel)
{
	pZiel->Append ("[");
	for (unsigned i = 0; i < s_n; i++)
	{
		CString T;
		T.Format (",\"stark\":%d,\"art\":%u}", s_Netz[i].nStark, (unsigned) s_Netz[i].Art);
		pZiel->Append (i ? ",{\"name\":" : "{\"name\":");
		JsonText (pZiel, s_Netz[i].Name);
		pZiel->Append (T);
	}
	pZiel->Append ("]");
}
}
