// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
// Der Hardware-Monitor: misst zweimal je Sekunde Prozessor, Temperatur, Speicher, Netz und Funk und merkt sich fünf Minuten davon,
// die im Arbeitsspeicher bleiben. Ein Wert je Minute geht in die Datenbank. Die Seite /monitor zeichnet daraus den Verlauf.
#pragma once
#include "datenbank.h"
#include <circle/net/netsubsystem.h>
#include <circle/sched/task.h>
#include <circle/string.h>

class CMonitor : public CTask
{
public:
	static void Starten (CNetSubSystem *pNetz, boolean bWLAN);
	static void Arbeit (u64 *pArbeit, u64 *pJetzt);	// Rechenzeit aller Aufgaben seit dem Start und die Uhr dazu, für takt.cpp
	void Jetzt (int *pLast, int *pGrad, int *pFrei, int *pEmpfang) const;	// Promille, Zehntelgrad, KB, dBm. Noch nichts gemessen: bleibt, wie es ist
	unsigned Speicher (void) const;		// belegt, in Prozent
	static CMonitor *Get (void) { return s_pIch; }
	void Run (void) override;
	unsigned Stand (char *pZiel, unsigned nMax, unsigned nAb, boolean bKurz = FALSE);	// bKurz: höchstens zwei Minuten	// JSON mit allen Messungen ab Nummer nAb. 0 = passt nicht
	unsigned Bruecke (char *pZiel, unsigned nMax, unsigned nAb);	// dasselbe für die Funkbrücke
	unsigned Verlauf (char *pZiel, unsigned nMax, unsigned nTage, boolean bBruecke = FALSE);	// JSON aus der Datenbank: je Tag feiner oder gröber gemittelt

private:
	enum { TaktMs = 500, Platz = 610, Buendel = 10, Aufgaben = 12 };
	struct TWert { u16 nLast, nGrad, nMHz; s8 nEmpfang; u8 nPakete; u32 nFrei, nRein, nRaus; };	// Last in Promille, Grad in Zehntel, KB, Bytes je Sekunde
	CMonitor (CNetSubSystem *pNetz, boolean bWLAN);
	void Messen (void);
	// Die Funkbrücke schickt alle zwei Sekunden Werte, im selben Abstand wandern sie in einen eigenen Ring
	enum { BTakt = 4 };
	struct TBWert { s16 w[6]; };	// Last in Promille, Zehntelgrad, KB frei, Empfang in dBm, gehört und gesendet je zehn Sekunden
	void BrueckeMessen (void);
	TBWert *m_pB;
	unsigned m_nB, m_nBErster, m_nBWarte, m_nBInMinute;
	u32 m_nBGehoert, m_nBGesendet;
	u64 m_nBLetzt;			// 0 = gerade keine Brücke da
	int m_nBSumme[6];
	datenbank::TMinute m_BWarte[Buendel];
	void Merken (void);
	datenbank::TMinute m_Warte[Buendel];	// alle zehn Minuten auf einmal in die Datenbank, das schont die Karte

	CNetSubSystem *m_pNetz;
	boolean m_bWLAN;
	TWert *m_pWert;
	unsigned m_nWerte, m_nMinuten, m_nWarte;		// so viele gab es schon, der Ring behält die letzten
	struct { char Name[20]; unsigned nPromille; } m_Aufgabe[Aufgaben];
	unsigned m_nAufgaben;
	unsigned m_nSumme[6], m_nInMinute;
	u64 m_nLetzt;
	u32 m_nRein, m_nRaus, m_nPakete;
	unsigned m_nStrom;			// Bits der Firmware: 0 zu wenig Spannung, 1 Takt begrenzt, 2 gedrosselt, 3 zu warm. Ab 16 dasselbe seit dem Start
	unsigned m_nKarte, m_nKarteFrei;	// MB
	int m_nEmpfang;
	static CMonitor *s_pIch;
};
