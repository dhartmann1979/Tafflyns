// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
// Musik im ganzen Haus ohne Cloud: Die Lieder liegen auf der SD-Karte im Ordner musik, die Sonos-Lautsprecher holen sie sich dort ab.
// Google-Lautsprecher spielen sie über Google Cast, Denon, Yamaha, WiiM, Samsung und viele andere über DLNA, den Rest wie HomePods und Echos bedient Home Assistant.
// Wer keine eigene Warteschlange hat (DLNA und Home Assistant), bekommt von hier ein Lied nach dem anderen. Lieder von der NAS (nasdienst) reicht TafflynOS durch,
// ein Equalizer rechnet eigene MP3 beim Abspielen um. Spotify und YouTube Music: stromdienst.
// Seite /musik, Stand /musik-stand, Listen und Befehle /musik-…
#pragma once
#include "module/dlna.h"
#include "module/echo.h"
#include "module/guss.h"
#include "module/klangwerk.h"
#include "moduldienst.h"

class CMusikDienst : public CTask
{
public:
	static void Starten (CNetSubSystem *pNetz) { s_pNetz = pNetz; Nachstarten (); }
	static void Nachstarten (void);			// sobald das Modul an ist
	static CMusikDienst *Get (void) { return s_pIch; }
	void Run (void) override;

	const char *Befehl (const char *pWas, const char *pForm, TFeld *pFeld, char *pAntwort);	// was hinter „/musik-“ steht. Leer = angenommen
	const char *Teil (const char *pName, unsigned nAb, boolean bLetztes, const u8 *p, unsigned n);	// ein Stück einer neuen Datei
	unsigned Stand (char *pZiel, unsigned nMax);	// 0 = passt nicht
	unsigned Liste (unsigned nAb, char *pZiel, unsigned nMax);
	unsigned Auskunft (const char *pWas, const char *pParams, TFeld *pFeld, char *pZiel, unsigned nMax);	// 0 = kenne ich nicht
	boolean Fertig (void) const { return m_Boxen.n || m_nFremd; }

	// Für Ansagen und das Modul Radio. Ein Lautsprecher heißt dort entweder wie seine IP-Adresse (Sonos) oder „g-…“, „u-…“, „h-…“, „e-…“
	static boolean IstFremd (const char *pBox) { return pBox[0] && pBox[1] == '-' && strchr ("guhe", pBox[0]); }
	void Fern (const char *pWas, const char *pBox, int nWert);
	boolean Zeige (const char *pBox, Box *pZiel, BoxStand *pStand);
	boolean Sucht (void) const { return m_bSucht || !m_bGesucht; }
	const char *Fehler (void) const { return m_Fehler; }
	void Funde (CString *pZiel, boolean bKomma, boolean bSuche);	// alle außer Sonos als JSON
	const char *Ansage (const char *pBox, const char *pUrl, const char *pText, unsigned nDauer, unsigned nLaut);	// wartet, bis er ausgeredet hat. Leer = gut

private:
	friend class CMusikServer;
	CMusikDienst (CNetSubSystem *pNetz);
	struct TTitel { char Pfad[140], Titel[80], Kuenstler[64], Album[64]; u32 nMarke, nOrdner, nBildAb, nBildLen, nGroesse; u16 nNr, nDauer; boolean bPng; u8 nStand; };	// Pfad: ab dem Ordner musik
	enum { Hoechstens = 2000, Schlange = 8, Fremde = 40, Reihen = 6, AbFremd = 100, Baender = 12, Bandlang = 60, FavMax = 60 };
	typedef u64 TLied;			// Marke, dazu AufNas
	static const TLied AufNas = 1ull << 32;
	struct TBand { char Name[64]; unsigned n; TLied L[Bandlang]; };	// eine Kassette
	struct TAuftrag { char Was[12], Box[sizeof ::Box::id], Ziel[sizeof ::Box::id], Text[16]; int nWert; TLied nLied; };
	struct TReihe	// Warteschlange für einen Lautsprecher, der selbst keine hat
	{
		char Box[sizeof ::Box::id];
		TLied L[500];
		unsigned n, nNr, nFehler;
		boolean bAn, bLief, bZufall, bWieder;	// bAn: Es soll laufen. bLief: Dieses Lied war schon zu hören
		unsigned nSeit, nGesehen, nRuhe, nGenutzt;	// Uptime: gestartet, zuletzt gehört, bis dahin nichts daraus schließen
		int nStelle, nDauer;
	};
	void Suchen (void);
	boolean SuchenSonos (const char *pHand);	// pHand: von Hand eingetragen oder leer. TRUE = das war ein Sonos
	boolean SuchenGoogle (const char *pHand);
	boolean SuchenDlna (const char *pHand);
	TReihe *Reihe (const char *pBox, boolean bNeu = FALSE);
	void ReiheSpiele (TReihe &r, int nStelle = 0);
	void ReihePruefen (TReihe &r, int k, boolean bAnderes);
	void ReiheMischen (TReihe &r);
	void Schauen (int k);
	void Wieder (int k, const BoxStand &alt);
	void AnsageLauf (void);
	void Echos (void);
	void Eintragen (const Box *p, int n, char nTyp);	// Lautsprecher einer Art austauschen, ihr Stand bleibt
	int Welcher (const char *pId) const;		// Sonos ab 0, die anderen ab AbFremd, -1 = weg
	void Fremd (const TAuftrag &a, int i);
	boolean Karte (TLied nLied, BoxTitel *pZiel) const;
	unsigned Sammeln (const TAuftrag &a, unsigned *pErster);
	void Lesen (const char *pOrdner, unsigned nTiefe);
	boolean Aufnehmen (const char *pPfad, u32 nGroesse);
	void Ordnen (void);
	int Finde (u32 nMarke) const;
	boolean LiedLesen (const char *p, TLied *pZiel) const;	// „00c0ffee“ oder „n00c0ffee“, muss es noch geben
	boolean AbHier (const char *pLied, unsigned *pAnzahl);	// macht aus dem letzten Auftrag den Rest ab diesem Lied. FALSE: gehört nicht dazu
	void BaenderLesen (void);
	boolean BaenderMerken (void);
	const char *Band (const char *pWas, const char *pForm, TFeld *pFeld);
	boolean Flach (void) const { for (s8 v : m_Klang) if (v) return FALSE; return TRUE; }
	void Favoriten (void);
	void Merken (void);
	void Ausfuehren (const TAuftrag &a);
	void Spielen (int nChef, const TAuftrag &a);
	boolean Vor (const TTitel &a, const TTitel &b) const;

	CNetSubSystem *m_pNetz;
	CModemLeitung m_Leitung;
	Http m_Http;
	char *m_pPuffer;
	Boxen m_Boxen;
	Radio m_Radio;
	CModemLeitung m_GussLeitung;
	Guss m_Guss;
	Echo m_Echo;
	Dlna m_Dlna;
	char m_Ort[Dlna::kGeraete][sizeof Dlna::Geraet::ort];	// gemerkte Beschreibungen, auch von Geräten, die gerade aus sind
	unsigned m_nOrt;
	TReihe *m_pReihe;
	struct { enum : unsigned { Frei, Wartet, Laeuft }; volatile unsigned nLage; char Box[sizeof ::Box::id], Url[96]; const char *pText; unsigned nDauer, nLaut; boolean bGut; } m_Ansage;
	Box m_Fremd[Fremde];
	BoxStand m_FremdStand[Fremde];
	int m_nFremd;
	TLied m_Lieder[500];		// Lieder eines Auftrags
	unsigned m_nLieder;		// so viele waren es zuletzt
	s8 m_Klang[Klangwerk::kBaender];
	unsigned m_nKlang;		// zählt mit jeder Änderung am Equalizer
	TBand m_Band[Baender];
	unsigned m_nBaender;
	int m_nLaeuft;			// diese Kassette läuft, -1 = keine
	char m_LaeuftBox[sizeof ::Box::id];
	Boxen::Favorit m_Fav[FavMax];
	int m_nFav;
	unsigned m_nFavAb;		// Uptime der letzten Abfrage, 0 = noch nie
	volatile boolean m_bFavHolen;
	TTitel *m_pTitel;
	unsigned m_nTitel;
	boolean m_bLiest, m_bSucht, m_bGesucht;
	volatile boolean m_bNeuLesen, m_bNeuSuchen;
	unsigned m_nFassung;		// zählt mit jeder Änderung der Liste
	TAuftrag m_Auftrag[Schlange];
	unsigned m_nEin, m_nAus;
	unsigned m_nGesehen;
	char m_IP[24], m_Hand[24], m_Fehler[160];
	static CMusikDienst *s_pIch;
	static CNetSubSystem *s_pNetz;
};
