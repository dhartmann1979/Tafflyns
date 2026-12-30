// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
// Tafflyns aus der Tafflyns-App zu Besuch: Die App findet die Basis von selbst und meldet, wer da ist (tafflyn/besuch.hpp).
// Über die Funkbrücke treffen sie die Tafflyns auf den Geräten. Keine Anmeldung, dafür geht auch nur durch, was Tafflyns einander sagen
#pragma once
#include <circle/net/ipaddress.h>
#include <circle/net/netsubsystem.h>
#include <circle/net/socket.h>
#include <circle/sched/task.h>
#include <circle/string.h>
#include "tafflyn/besuch.hpp"
#include "tafflyn/einzug.hpp"

class CBesuch : public CTask
{
public:
	static void Starten (CNetSubSystem *pNetz) { s_pIch = new CBesuch (pNetz); }
	static CBesuch *Get (void) { return s_pIch; }
	void Run (void) override;
	void Funk (const u8 *p, unsigned n);		// von der Brücke gehört, weiter an die Gäste
	void Hinweise (void) const;	// leere Akkus für hinweise.cpp
	void NachbarnJson (CString *pZiel, boolean bErster);	// wie die Tafflyns an der Brücke, dazu „besuch“
	void BewohnerJson (CString *pZiel, boolean bErster);	// für Tafflyns Welt
	// Auszug aus der App (tafflyn/einzug.hpp), Lagen wie CBruecke::FernFertig
	u32 MoechteAusziehen (void) const;		// in der App wurde Ja gesagt. 0 = niemand
	boolean Kennt (u32 nTafflyn) const;		// ein Gast, der ausziehen darf, oder der laufende Umzug
	unsigned Frage (u32 nTafflyn, u8 nWas, const u8 *d, unsigned n);	// 0 = nicht mehr da. Unbekannte: reihum die Apps im Netz, eine davon weiß es vielleicht
	boolean Fertig (unsigned nNr, u8 *pLage, const u8 **ppDaten, unsigned *pn);
	boolean Aussehen (u32 nTafflyn, tafflyn::EinzugEintrag *e) const;
	// Pflegen wie am runden Display (tafflyn/gast_pflege.hpp), was: 1 Zustand, 6 Tun wie NestFern. Die Nummern beginnen über denen von CBruecke::Fern
	enum { PflegeAb = 100000, AngabenMax = tafflyn::besuch::kFrageDaten };
	boolean Pflegbar (u32 nTafflyn) const { return GastMit (nTafflyn, tafflyn::besuch::kPflegbar) >= 0; }
	unsigned Pflege (u32 nTafflyn, u8 nWas, const void *pAngaben, unsigned n);	// 0 = gerade ist zu viel los
	void PflegeJson (unsigned nNr, CString *pZiel);	// wie CBruecke::FernJson
	// Rückweg in die App: ein Stück von p an die, die gefragt hat
	void Antworte (const tafflyn::besuch::Frage &f, const CIPAddress &rIP, u16 nPort, const u8 *p, unsigned nGesamt, u32 nAb);

private:
	enum { Hoechstens = 24, Frist = 20 };
	struct TGast { tafflyn::besuch::Gast g; CIPAddress IP; u16 nPort; unsigned nZuletzt, nSekunde, nPakete; u64 nAb; };
	CBesuch (CNetSubSystem *pNetz) : m_pNetz (pNetz), m_pSocket (0), m_nGaeste (0), m_App {}, m_nZugPort (0), m_nZugNr (0), m_nZugSeit (0), m_nHimmel (0), m_nHimmelNr (0), m_Auftrag (), m_nAuftrag (0), m_nPflegeNr (0), m_nPflegePort (0) { SetName ("besuch"); }
	void Empfangen (u8 *p, unsigned n, const CIPAddress &rVon, u16 nPort);
	void Himmel (void);	// Wetter und Ort für die Gäste, wie die Tafflyns auf den Geräten sie von der Brücke bekommen
	void Weiter (const u8 *p, unsigned n, const char *pGruppe, const CIPAddress *pAusser, u16 nAusser);
	static CBesuch *s_pIch;
	CNetSubSystem *m_pNetz;
	CSocket *m_pSocket;
	TGast m_Gast[Hoechstens];
	unsigned m_nGaeste;
	void Bitte (void);
	struct TApp { CIPAddress IP; u16 nPort; unsigned nZuletzt; } m_App[4];	// zuletzt gesehen, auch ohne Gäste
	tafflyn::besuch::Holer m_Holer;
	CIPAddress m_ZugIP;	// dorthin geht es weiter, auch wenn es kein Gast mehr ist
	u16 m_nZugPort;
	unsigned m_nZugNr, m_nZugSeit;
	unsigned m_nHimmel, m_nHimmelNr;	// wann wieder, Laufnummer
	u8 m_Geheim[32];
	tafflyn::besuch::Geber m_Geber;
	int GastMit (u32 nTafflyn, u8 nMerkmal) const;	// -1 = nicht da
	// Aufträge fürs Pflegen, immer einer nach dem anderen: erst der Gruß für den Schlüssel, dann die Frage selbst
	struct TAuftrag { u32 nID; unsigned nNr, n, nLaenge; u8 nWas, nLage, d[AngabenMax]; boolean bFertig, bLaeuft, bGruss; u64 nSeit, nGefragt; char *p; } m_Auftrag[6];	// nSeit: das letzte Lebenszeichen, µs
	unsigned m_nAuftrag;
	tafflyn::besuch::Holer m_Pflege;
	CIPAddress m_PflegeIP;
	u16 m_nPflegeNr, m_nPflegePort;
	TAuftrag *Dran (void);
	void PflegeFrage (TAuftrag &A, boolean bNeu);
	void PflegeTakt (void);
	static void PflegeEnde (TAuftrag &A, u8 nLage, const void *p, unsigned n);
};
