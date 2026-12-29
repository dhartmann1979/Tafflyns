// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
// Die SD-Karte: wie voll sie ist und wie sie auf volle Größe wächst.
//
// Das Abbild ist nur 95 MB groß. Beim Erweitern entsteht dahinter, im freien Platz, eine neue, große Partition. Alles wird hinüberkopiert und
// verglichen. Erst ganz zum Schluss zeigt der erste Block der Karte auf die neue statt auf die alte. Dieser eine Schreibvorgang gilt ganz oder gar
// nicht, darum startet der Pi nach einem Stromausfall in jedem Moment, entweder von der alten oder von der neuen Partition.
#pragma once
#include <circle/device.h>
#include <circle/sched/task.h>
#include <circle/string.h>
#include <fatfs/ff.h>

class CSpeicher : public CTask
{
public:
	static void Starten (void);
	static CSpeicher *Get (void) { return s_pIch; }
	void Run (void) override;
	const char *Erweitern (void);		// leer = es geht los
	boolean Laeuft (void) const { return m_bLos || (m_Lage != Bereit && m_Lage != Gescheitert); }
	void Json (CString *pZiel);

private:
	enum TLage { Bereit, Anlegen, Kopieren, Vergleichen, Fertig, Gescheitert };
	CSpeicher (void) : m_Lage (Bereit), m_nProzent (0), m_pFehler (""), m_bLos (FALSE), m_nGemessen (0), m_nKB (), m_pKarte (0) { SetName ("speicher"); }
	boolean Lage (void);			// liest die Aufteilung der Karte
	boolean Machen (void);
	boolean Format (u32 nAb, u32 nZahl);
	boolean Null (u32 nAb, u32 nZahl);
	boolean Ordner (const char *pPfad, boolean bNurVergleichen, unsigned *pAnders);
	boolean Datei (const char *pPfad, boolean bNurVergleichen, unsigned *pAnders);
	void Messen (const char *pPfad, int nArt);

	TLage m_Lage;
	unsigned m_nProzent;
	const char *m_pFehler;
	volatile boolean m_bLos;
	unsigned m_nGemessen;
	unsigned m_nKB[4];			// Programm, Daten, Tafflyns, Protokolle
	CDevice *m_pKarte;
	u32 m_nKarte, m_nAb, m_nZahl, m_nEnde;	// in Blöcken zu 512 Byte: Karte, erste Partition, Ende der letzten
	boolean m_bFremd;			// weitere Partitionen, die nicht von uns sind
	u64 m_nBytes, m_nBytesDa;
	u8 *m_pPuffer, *m_pPuffer2;
	static CSpeicher *s_pIch;
};
