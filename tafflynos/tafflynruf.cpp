// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
#include "tafflynruf.h"
#include "bruecke.h"
#include "zustand.h"
#include <circle/logger.h>
#include <circle/sched/scheduler.h>
#include <circle/timer.h>
#include <circle/util.h>

namespace f = tafflyn::sprachfunk;
static const char Von[] = "tafflynruf";
CTafflynRuf *CTafflynRuf::s_pIch = 0;
static u32 Ms (void) { return CTimer::GetClockTicks64 () / 1000; }

CTafflynRuf::CTafflynRuf (CSprachDienst *pDienst)
:	CTask (0x8000), m_pDienst (pDienst), m_G ([] (void *, const u8 *d, size_t n) { return (bool) (CBruecke::Get () && CBruecke::Get ()->Funk (d, n)); }, 0),
	m_nBekannt (0), m_nBitte (0), m_nBitteFuer (0), m_Name (), m_pAntwort (0), m_nAntwort (0), m_nWeg (0), m_bGut (TRUE), m_bAntwort (FALSE), m_Text ()
{
	SetName (Von);
	m_G.speicher (new u8[f::kSpeicher]);
	s_pIch = this;
}

void CTafflynRuf::Schluessel (u32 nTafflyn, u32 nBruecke, const u8 *pKey, const char *pName, unsigned nName)
{
	unsigned i = 0;
	while (i < m_nBekannt && m_Bekannt[i].nTafflyn != nTafflyn) i++;
	if (i == sizeof m_Bekannt / sizeof m_Bekannt[0]) i = nTafflyn % i;	// voll: Der Schlüssel lässt sich jederzeit neu holen
	else if (i == m_nBekannt) m_nBekannt++;
	TBekannt &B = m_Bekannt[i];
	B.nTafflyn = nTafflyn; B.nBruecke = nBruecke; B.nUm = Ms ();
	memcpy (B.Key, pKey, 32);
	if (nName > 24) nName = 24;
	memcpy (B.Name, pName, nName);
	B.Name[nName] = 0;
}

void CTafflynRuf::Funk (const u8 *p, unsigned n)
{
	uint32_t nVon, nAn;
	bool bRuf;
	if (!f::lies (p, n, nVon, nAn, bRuf)) return;
	const u32 ms = Ms ();
	if (!bRuf) { m_G.empfang (p, n, ms); return; }
	if (!m_pDienst->NimmtBefehle ()) return;
	const TBekannt *B = 0;	// nach einer Minute neu fragen: Wen die Brücke vergessen hat, der darf nichts mehr
	for (unsigned i = 0; i < m_nBekannt; i++) if (m_Bekannt[i].nTafflyn == nVon && ms - m_Bekannt[i].nUm < 60000) B = &m_Bekannt[i];
	u8 z[8];
	ZufallsBytes (z, sizeof z);
	// Rechnet der Dienst noch an einem abgerissenen Gespräch, ginge dessen Antwort sonst an den Nächsten
	const f::Lage l = m_G.lage ();
	const boolean bBeschaeftigt = (l == f::Lage::Ruhe || l == f::Lage::Fertig || l == f::Lage::Fehler) && !m_pDienst->Frei ();
	if (B && !bBeschaeftigt && m_G.nimmAn (p, n, B->nBruecke, nVon, B->Key, z, ms)) { strcpy (m_Name, B->Name); return; }
	// Unbekannt, oder neu bekannt gemacht und der Schlüssel ist veraltet
	if ((!B || ms - B->nUm > 3000) && (m_nBitteFuer != nVon || ms - m_nBitte > 250)) m_nBitteFuer = nVon, m_nBitte = ms, CBruecke::Get ()->SchluesselBitte (nVon);
}

unsigned CTafflynRuf::Ton (s16 *pZiel, unsigned nMax)
{
	unsigned n = 0;
	while (n + f::kWerte <= nMax && m_G.hole (pZiel + n) > 0) n += f::kWerte;
	return n;
}

void CTafflynRuf::Antwort (const s16 *p, unsigned n, boolean bGut, const char *pText)
{
	m_pAntwort = p; m_nAntwort = n; m_nWeg = 0; m_bGut = bGut;
	strncpy (m_Text, pText, sizeof m_Text - 1);
	m_bAntwort = TRUE;
	while (m_bAntwort) CScheduler::Get ()->MsSleep (5);	// p gehört dem Aufrufer
}

void CTafflynRuf::Run (void)
{
	f::Lage Alt = f::Lage::Ruhe;
	while (1)
	{
		const u32 ms = Ms ();
		m_G.tick (ms);
		const f::Lage l = m_G.lage ();
		if (l == f::Lage::Denkt && Alt != l) CLogger::Get ()->Write (Von, LogNotice, "Befehl von %s", m_Name[0] ? m_Name : "einem Tafflyn"), m_pDienst->Gast (this);
		Alt = l;
		if (m_bAntwort)
		{
			s16 s[f::kWerte];
			while (m_nWeg < m_nAntwort)
			{
				const unsigned k = m_nAntwort - m_nWeg < (unsigned) f::kWerte ? m_nAntwort - m_nWeg : f::kWerte;
				memset (s, 0, sizeof s);
				memcpy (s, m_pAntwort + m_nWeg, k * sizeof (s16));
				if (!m_G.ton (s)) break;
				m_nWeg += k;
			}
			m_G.ende (m_bGut, m_Text);
			m_bAntwort = FALSE;
		}
		else if ((l == f::Lage::Fertig || l == f::Lage::Fehler) && m_pDienst->Frei ()) m_G.schluss ();
		CScheduler::Get ()->MsSleep (l == f::Lage::Ruhe ? 20 : 8);
	}
}
