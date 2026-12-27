// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
#include "takt.h"
#include "einstellung.h"
#include "zustand.h"
#include <circle/bcmpropertytags.h>
#include <circle/machineinfo.h>
#include <circle/netdevice.h>
#include <circle/logger.h>
#include <circle/util.h>

namespace takt
{
static unsigned s_nKleinster, s_nGroesster, s_nJetzt, s_nRuhig;	// MHz
static boolean s_bHeiss;

static unsigned Frage (u32 nMarke, u32 nUhr)
{
	CBcmPropertyTags Tags;
	TPropertyTagClockRate T;
	T.nClockId = nUhr, T.nRate = 0;
	return Tags.GetTag (nMarke, &T, sizeof T, 4) ? T.nRate : 0;
}
static boolean Stelle (unsigned nMHz)
{
	if (nMHz == s_nJetzt) return TRUE;
	CBcmPropertyTags Tags;
	TPropertyTagSetClockRate T;
	T.nClockId = CLOCK_ID_ARM, T.nRate = nMHz * 1000000, T.nSkipSettingTurbo = SKIP_SETTING_TURBO;
	if (!Tags.GetTag (PROPTAG_SET_CLOCK_RATE, &T, sizeof T, 12)) return FALSE;
	s_nJetzt = nMHz;
	return TRUE;
}
static void Grenzen (unsigned *pVon, unsigned *pBis)
{
	*pVon = einstellung::TaktVon (), *pBis = einstellung::TaktBis ();
	if (!*pBis || *pBis > s_nGroesster) *pBis = s_nGroesster;
	if (*pVon < s_nKleinster) *pVon = s_nKleinster;
	if (*pBis < *pVon) *pBis = *pVon > s_nGroesster ? s_nGroesster : *pVon;
	if (*pVon > *pBis) *pVon = *pBis;
}
void Starten (void)
{
	s_nKleinster = Frage (PROPTAG_GET_MIN_CLOCK_RATE, CLOCK_ID_ARM) / 1000000;
	s_nGroesster = Frage (PROPTAG_GET_MAX_CLOCK_RATE, CLOCK_ID_ARM) / 1000000;
#ifdef TAFFLYN_EMULATOR
	s_nKleinster = 600, s_nGroesster = 1500;
#endif
	if (s_nGroesster < s_nKleinster) s_nGroesster = s_nKleinster;
	CLogger::Get ()->Write ("takt", LogNotice, "Prozessor kann %u bis %u MHz", s_nKleinster, s_nGroesster);
}
void Regeln (unsigned nLast, unsigned nGrad)
{
	if (s_nGroesster <= s_nKleinster || !s_nKleinster) return;
	unsigned nVon, nBis;
	Grenzen (&nVon, &nBis);
	// Zu warm geht vor: herunter, bis fünf Grad fehlen. Erst ab 80 Grad bremst die Firmware des Pi selbst
	if (nGrad >= 720) s_bHeiss = TRUE; else if (nGrad < 670) s_bHeiss = FALSE;
	if (s_bHeiss) { Stelle (s_nKleinster); return; }
	unsigned nZiel = s_nJetzt ? s_nJetzt : nBis;
	if (nLast > 450) nZiel = nBis, s_nRuhig = 0;		// Arbeit: sofort ganz hinauf
	else if (nLast < 200) { if (++s_nRuhig >= 6) nZiel = nZiel > nVon + 200 ? nZiel - 200 : nVon; }	// drei Sekunden Ruhe: stufenweise hinunter
	else s_nRuhig = 0;
	if (nZiel < nVon) nZiel = nVon;
	if (nZiel > nBis) nZiel = nBis;
	Stelle (nZiel);
}
const char *Setzen (unsigned nVon, unsigned nBis)
{
	if (s_nGroesster <= s_nKleinster) return "Dieser Raspberry Pi hat nur einen festen Takt.";
	if (nVon > nBis || nVon < s_nKleinster || nBis > s_nGroesster) return "So weit geht dieser Raspberry Pi nicht.";
	s_nRuhig = 0;
	return einstellung::SetzeTakt (nVon == s_nKleinster ? 0 : nVon, nBis == s_nGroesster ? 0 : nBis);
}
void Json (CString *pZiel)
{
	unsigned nVon = 0, nBis = 0;
	Grenzen (&nVon, &nBis);
	const CMachineInfo *M = CMachineInfo::Get ();
	CString T, Mac;
	if (CNetDevice *pN = CNetDevice::GetNetDevice (g_Zustand.bKabel ? NetDeviceTypeEthernet : NetDeviceTypeWLAN)) pN->GetMACAddress ()->Format (&Mac);
	CBcmPropertyTags Tags;
	TPropertyTagSimple F;
	F.nValue = 0;
	Tags.GetTag (PROPTAG_GET_FIRMWARE_REVISION, &F, sizeof F);
	T.Format ("{\"modell\":\"%s\",\"chip\":\"%s\",\"bit\":%u,\"ram\":%u,\"platine\":\"%x\",\"mac\":\"%s\",\"firmware\":%u,\"kann\":[%u,%u],\"takt\":[%u,%u],\"jetzt\":%u,\"warm\":%s}",
		  M->GetMachineName (), M->GetSoCName (), (unsigned) AARCH, M->GetRAMSize (), M->GetRevisionRaw (), (const char *) Mac, F.nValue, s_nKleinster, s_nGroesster, nVon, nBis, s_nJetzt, s_bHeiss ? "true" : "false");
	pZiel->Append (T);
}
}
