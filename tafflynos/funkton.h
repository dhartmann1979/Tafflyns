// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
// Radio für die Tafflyns, der Teil ohne Netz: MP3 zu 16 kHz mono, IMA-ADPCM, Pakete über die Brücke per ESP-NOW als Rundruf.
// Je Paket 25 ms Ton. Rundrufe bestätigt niemand: Wer zuhört, nennt seine Lücken, nur die gehen noch einmal hinaus.
// Ohne Zuhörer geht nichts hinaus. Ohne Standardbibliothek, läuft auch am PC (Prüfung)
#pragma once
#include <stddef.h>
#include <stdint.h>
#include "tafflyn/adpcm.hpp"

namespace funkton
{
enum { Werte = 400, Hoerer = 16, Ring = 48, Schluessel = 96 };
enum class Lage : uint8_t { Aus, Verbindet, Laeuft, Pause, KeinSender, Fehler };

// MP3 beliebiger Rate zu 16 kHz mono
class Wandler
{
public:
	Wandler (void);
	~Wandler (void);
	void Leeren (void);
	size_t Platz (void) const { return sizeof m_Ein - m_n; }
	void Nimm (const uint8_t *p, size_t n);
	int Rechne (int16_t *pZiel);		// Werte, höchstens Max. 0 = Rahmen ohne Ton, -1 = braucht mehr Daten
	enum { Max = 2400 };
private:
	enum { Lang = 48, Phasen = 32 };
	void Rate (int nHz);
	struct TInnen *m_p;
	uint8_t m_Ein[12 * 1024];
	size_t m_n;
	int m_nHz, m_nPos;
	uint32_t m_nUhr;
	int16_t m_Filter[Phasen * Lang], m_Alt[2 * Lang];
};

class Sender
{
public:
	typedef bool TRaus (void *pWer, const uint8_t *p, size_t n);
	Sender (uint32_t nID, TRaus *pRaus, void *pWer);
	void Gruppe (const char *pPasswort);
	void NeuerStrom (void);			// vor dem ersten Ton und nach jeder Unterbrechung
	void Ton (const int16_t *pTon, uint32_t ms);
	void Info (Lage l, const char *pSender, const char *pTitel);
	void Takt (uint32_t ms);		// alle paar ms
	bool Empfang (const uint8_t *p, size_t n, uint32_t ms);	// true = gehörte hierher
	bool Weiter (void) { const bool b = m_bWeiter; m_bWeiter = false; return b; }	// ein Tafflyn wünscht den nächsten Sender
	unsigned Zuhoerer (uint32_t ms, uint32_t *pID = nullptr) const;	// pID: Platz für Hoerer
	Lage GetLage (void) const { return m_Lage; }
	uint32_t nGesendet, nNochmal;
private:
	struct TStueck { uint32_t nNr, nZuletzt; bool bDa, bOffen; uint8_t d[Werte / 2 + 3]; };
	bool Sende (uint8_t nArt, const uint8_t *p, size_t n);
	bool SendeTon (const TStueck &s);
	void Zeichen (uint8_t *pMac, const uint8_t *p, size_t n) const;
	uint32_t m_nID;
	TRaus *m_pRaus;
	void *m_pWer;
	uint8_t m_Key[Schluessel];
	size_t m_nKey;
	uint16_t m_nLauf;
	TStueck m_Ring[Ring];
	struct { uint32_t nID, ms; } m_Hoerer[Hoerer];
	unsigned m_nHoerer;
	tafflyn::Adpcm m_Adpcm;
	uint8_t m_nStrom;
	uint32_t m_nNr, m_nInfo, m_nGuthabenMs, m_nWeiter;
	float m_fGuthaben;			// Obergrenze fürs Nachsenden, damit der Kanal frei bleibt
	bool m_bInfo, m_bWeiter;
	Lage m_Lage;
	char m_Sender[41], m_Titel[81];
};
}
