// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
// Ausgewachsene Tafflyns ziehen vom Gerät in Tafflyns Welt (tafflyn/einzug.hpp). Ihr ganzes Gedächtnis liegt danach in der Datenbank
#pragma once
#include <circle/sched/task.h>
#include <circle/string.h>
#include "tafflyn/einzug.hpp"

class CEinzug : public CTask, private tafflyn::IEinzugHaus
{
public:
	static void Starten (void) { s_pIch = new CEinzug; }
	static CEinzug *Get (void) { return s_pIch; }
	void Run (void) override;

	const char *Bitte (u32 nTafflyn);			// der Mensch lässt es einziehen. Leer = es geht los
	const char *Klaere (u32 nKennung, boolean bAusgezogen);	// er hat am Gerät nachgesehen
	boolean Bietet (void) const { return m_bBereit && m_Einzug.anzahl () < tafflyn::Einzug::kPlaetze; }
	void Json (CString *pZiel);				// für /welt-stand: ,"einzug":{…}
	unsigned BewohnerJson (CString *pZiel, boolean bErster);	// Rückgabe: wie viele
	boolean GeradeEingezogen (u32 nTafflyn, unsigned nUhr) const;

private:
	CEinzug (void) : m_Einzug (*this), m_bBereit (FALSE), m_nBitte (0), m_nKlaeren (0), m_bKlaerenWeg (FALSE), m_nFrage (0), m_nWieder (0) { SetName ("einzug"); }
	void Laden (void);
	// IEinzugHaus
	unsigned frage (uint32_t id, uint8_t was, const uint8_t *d, size_t n) override;
	bool legeKoffer (uint32_t kennung, const uint8_t *d, size_t n) override;
	bool loescheKoffer (uint32_t kennung) override;
	bool merke (const tafflyn::EinzugEintrag *l, size_t n) override;
	void aussehen (uint32_t id, tafflyn::EinzugEintrag &e) override;
	uint32_t uhr () override;

	static CEinzug *s_pIch;
	tafflyn::Einzug m_Einzug;
	boolean m_bBereit;
	// Wünsche aus dem Browser erledigt unsere eigene Aufgabe, damit nie zwei zugleich daran arbeiten
	u32 m_nBitte, m_nKlaeren;
	boolean m_bKlaerenWeg;
	unsigned m_nFrage, m_nWieder;
};
