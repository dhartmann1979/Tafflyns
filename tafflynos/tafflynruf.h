// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
// Sprachbefehle der Tafflyns: nimmt sie über die Funkbrücke entgegen und schickt die Antwort an genau den, der gefragt hat
#pragma once
#include "sprachdienst.h"
#include "tafflyn/sprachfunk.hpp"

class CTafflynRuf : public CTask
{
public:
	CTafflynRuf (CSprachDienst *pDienst);
	static CTafflynRuf *Get (void) { return s_pIch; }
	void Run (void) override;

	void Funk (const u8 *p, unsigned n);		// von der Brücke
	void Schluessel (u32 nTafflyn, u32 nBruecke, const u8 *pKey, const char *pName, unsigned nName);

	// Für CSprachDienst
	unsigned Ton (s16 *pZiel, unsigned nMax);
	const char *Name (void) const { return m_Name; }
	void Antwort (const s16 *p, unsigned n, boolean bGut, const char *pText);

private:
	struct TBekannt { u32 nTafflyn, nBruecke, nUm; u8 Key[32]; char Name[25]; };
	static CTafflynRuf *s_pIch;
	CSprachDienst *m_pDienst;
	tafflyn::sprachfunk::Gespraech m_G;
	TBekannt m_Bekannt[24];
	unsigned m_nBekannt, m_nBitte;
	u32 m_nBitteFuer;
	char m_Name[25];
	const s16 *volatile m_pAntwort;
	unsigned m_nAntwort, m_nWeg;
	boolean m_bGut;
	volatile boolean m_bAntwort;
	char m_Text[900];
};
