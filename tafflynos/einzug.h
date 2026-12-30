// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
// Ausgewachsene Tafflyns ziehen vom Gerät in Tafflyns Welt (tafflyn/einzug.hpp). Ihr ganzes Gedächtnis liegt danach in der Datenbank.
// Zurück geht es auf ein leeres Gerät oder in die App: Der Koffer geht in Stücken hinaus, gestrichen wird erst, wenn er dort ankam
#pragma once
#include <circle/net/ipaddress.h>
#include <circle/sched/task.h>
#include <circle/string.h>
#include "tafflyn/besuch.hpp"
#include "tafflyn/chronik.hpp"
#include "tafflyn/einzug.hpp"

class CEinzug : public CTask, private tafflyn::IEinzugHaus
{
public:
	static void Starten (void) { s_pIch = new CEinzug; }
	static CEinzug *Get (void) { return s_pIch; }
	void Run (void) override;

	const char *Bitte (u32 nTafflyn);			// der Mensch lässt es einziehen. Leer = es geht los
	const char *Klaere (u32 nKennung, boolean bAusgezogen);	// er hat am Gerät nachgesehen
	const char *Zurueck (u32 nKennung);			// er holt es zurück
	const char *BleibtDoch (u32 nKennung);
	// Bitten vom Empfänger des Rückwegs, von der Brücke (pIP = 0) oder aus einer App. Erledigt sie unsere eigene Aufgabe
	void KofferBitte (u32 nKennung, u32 nAn, u32 nStelle, unsigned n, const CIPAddress *pIP = 0, u16 nPort = 0, const tafflyn::besuch::Frage *pFrage = 0);
	void Angekommen (u32 nKennung, u32 nAn, u32 nFassung, const CIPAddress *pIP = 0, u16 nPort = 0, const tafflyn::besuch::Frage *pFrage = 0);
	boolean Angebot (tafflyn::draht::Rueckweg *r, u32 nFuer);	// was die App hören soll. FALSE = niemand möchte zurück oder ein anderer bekommt es
	boolean Bietet (void) const { return m_bBereit && m_Einzug.anzahl () < tafflyn::Einzug::kPlaetze; }
	void Json (CString *pZiel);				// für /welt-stand: ,"einzug":{…}
	void Hinweise (void) const;				// offene Umzugsfragen für hinweise.cpp
	unsigned BewohnerJson (CString *pZiel, boolean bErster);	// Rückgabe: wie viele
	unsigned Wer (tafflyn::ChronikWer *pZiel, unsigned nMax) const;	// alle Bewohner für die Chronik
	boolean GeradeEingezogen (u32 nTafflyn, unsigned nUhr) const;

private:
	CEinzug (void) : m_Einzug (*this), m_bBereit (FALSE), m_nBitte (0), m_nKlaeren (0), m_bKlaerenWeg (FALSE), m_nFrage (0), m_nWieder (0), m_nDoppelt (0), m_nPause (600), m_nZurueck (0), m_nBleibt (0), m_pRueckMeldung (""), m_pKoffer (0), m_nKoffer (0), m_nAngebot (0), m_bLeer (FALSE), m_nBitten (0) { SetName ("einzug"); }
	void Rueckweg (unsigned nJetzt);
	const char *Hindernis (u32 nTafflyn) const;	// warum sein Gerät es noch nicht ausziehen lassen kann, leer = nichts
	boolean Doppelt (const tafflyn::EinzugEintrag &e) const;	// wohnt hier und lebt auf seinem Gerät weiter
	void KofferWeg (void);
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
	unsigned m_nDoppelt, m_nPause;		// wann ein halber Umzug wieder nachgeholt wird, danach doppelt so lange warten
	// Rückweg
	u32 m_nZurueck, m_nBleibt;
	const char *m_pRueckMeldung;
	u8 *m_pKoffer;			// der ganze Koffer, solange jemand zurück möchte
	unsigned m_nKoffer;
	tafflyn::draht::Rueckweg m_Angebot;
	unsigned m_nAngebot;		// wann die Brücke es zuletzt hörte
	boolean m_bLeer;		// sie weiß, dass niemand zurück möchte
	struct TBitte { u8 nWas; u32 nKennung, nAn, nWert; unsigned n; boolean bApp; CIPAddress IP {(u32) 0}; u16 nPort; tafflyn::besuch::Frage Frage; } m_Bitte[16];	// nWert: Stelle oder Fassung. IP nie leer, Circle hält sonst beim Kopieren an
	unsigned m_nBitten;
};
