// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
// Sucht Funkbrücken (ESP32, WLAN zu ESP-NOW) im Heimnetz, koppelt sich mit einer und hält die Leitung (tafflyn/draht.hpp)
#pragma once
#include <circle/net/ipaddress.h>
#include <circle/net/netsubsystem.h>
#include <circle/net/socket.h>
#include <circle/sched/task.h>
#include <circle/string.h>
#include "uhrdienst.h"
#include "tafflyn/chronik.hpp"
#include "tafflyn/draht.hpp"
#include "tafflyn/einzug.hpp"

struct Lernwesen;	// module/lernplan.h

class CBruecke : public CTask
{
public:
	static void Starten (CNetSubSystem *pNetz) { s_pIch = new CBruecke (pNetz); }
	// für den Monitor
	boolean Offen (void) const { return m_Sitzung.offen (); }
	unsigned Weg (void) const;	// so viele Sekunden fehlt die gekoppelte Brücke, sonst 0
	void Hinweise (void) const;	// Anfragen und leere Akkus für hinweise.cpp
	u32 Frei (void) const { return m_nFrei; }
	u32 Kleinster (void) const { return m_nKleinster; }
	u32 Laufzeit (void) const { return m_nLaufzeit; }
	u32 Pakete (void) const { return m_nPakete; }
	const tafflyn::draht::HardwareWerte *Werte (void) const { return m_bWerte && Offen () ? &m_Werte : 0; }	// 0 = noch nichts gemessen oder ältere Firmware
	void WerteJson (CString *pZiel);	// alles über sie außer den Verläufen, ohne die äußeren Klammern
	unsigned Kanal (void) const { return m_nKanal; }
	static CBruecke *Get (void) { return s_pIch; }	// 0 im Einrichtungs-WLAN
	void Run (void) override;
	boolean Empfangen (const u8 *p, unsigned n, const CIPAddress &rVon);	// TRUE = ein Paket von einer Brücke. Vom Netz oder vom Kabel (kabeldienst.h)
	void Suche (const CIPAddress &rAn);

	void Json (CString *pZiel);
	void BewohnerJson (CString *pZiel);	// für Tafflyns Welt
	unsigned Wer (tafflyn::ChronikWer *pZiel, unsigned nMax);	// alle auf ihren Geräten, für die Chronik
	boolean Koppeln (const char *pKennung);		// 12 Hexziffern aus Json()
	boolean Bestaetigen (void);			// der Mensch sagt: beide Zahlen sind gleich
	const char *Holen (const char *pName, const char *pPasswort);	// eine Funkbrücke suchen, notfalls ins WLAN holen, und verbinden. Leerer Name: das eigene WLAN
	void Trennen (void);				// bricht auch ein laufendes Koppeln ab
	void Bekannt (u32 nTafflyn, unsigned nZahl, boolean bJa);	// Antwort für ein Tafflyn, das sich bekannt machen möchte
	// Fernwartung (NestFern in nest.hpp): Nummer des Auftrags, 0 = geht gerade nicht. FernJson: Lage und Antwort dazu
	unsigned Fern (u32 nTafflyn, u8 nWas, const void *pAngaben, unsigned nAngaben);
	void FernJson (unsigned nNr, CString *pZiel);
	boolean FernFertig (unsigned nNr, u8 *pLage, const u8 **ppDaten, unsigned *pn);	// FALSE = läuft noch. Die Daten gelten bis zum nächsten Fern()
	boolean FunkFrei (void) const;		// kein Auftrag unterwegs, kein Update: Platz für etwas, das Zeit hat
	unsigned FuersLernen (Lernwesen *pZiel, unsigned nMax) const;	// bekannte Tafflyns auf Geräten, die gerade da sind
	void UpdateJson (CString *pZiel);	// Brücke und Tafflyns für die Update-Liste (updateliste.h)
	void Nachsehen (void);		// die Brücke soll nach einer neuen Fassung sehen
	boolean Neustart (boolean bWerk);	// bWerk: auf Werkseinstellungen, danach muss sie neu gekoppelt werden
	boolean Licht (const u8 Wahl[3], u8 nProbe);	// Animationen auf ihren LEDs (Inhalt::Licht). FALSE = nicht verbunden
	boolean Meldung (const char *pText);
	u32 Kennung (void) const;		// unter der die Brücke funkt, 0 = keine gekoppelt
	const char *Gruppe (void) const { return m_Gruppe; }	// Passwort der Tafflyn-Gruppe, von der Brücke
	const char *NameVon (u32 nTafflyn) const;
	unsigned Hier (unsigned i, u32 *pID, const char **ppName, boolean *pDa) const;	// alle bekannten Tafflyns der Reihe nach, liefert ihre Zahl. pDa: gerade in Reichweite
	unsigned FuerUhr (TUhrWesen *pZiel, unsigned nMax) const;	// bekannte Tafflyns, die gerade da sind. Rückgabe: wie viele
	void Aussehen (u32 nTafflyn, tafflyn::EinzugEintrag *pZiel) const;	// für den Einzug, lässt sonst alles stehen
	u32 Fassung (u32 nTafflyn) const;	// Firmware seines Geräts, wie versionAusText. 0 = noch nicht gemeldet
	boolean Hoert (u32 nTafflyn) const;	// eben erst selbst gefunkt
	u32 MoechteAusziehen (void) const;	// am Gerät wurde Ja gesagt. 0 = niemand
	void Ausgezogen (u32 nTafflyn, u8 nAbStufe);	// auf dem Gerät lebt es nicht mehr. Ein neues Ei dort darf bleiben
	boolean Funk (const u8 *p, unsigned n);		// ein Paket über die Brücke in den Funk
	void Rueckweg (const tafflyn::draht::Rueckweg *r);	// wer aus Tafflyns Welt auf ein leeres Gerät möchte, 0 = niemand
	void Koffer (u32 nKennung, u32 nStelle, u32 nFassung, const u8 *p, unsigned n);
	void Probe (u16 nNr, const u8 *pMAC, u8 nRunden);	// Messung für ESP-NOW ohne Brücke, Antwort an espnow::Ergebnis()
	const char *Aufnehmen (u32 nID);		// ein neues Gerät ohne WLAN, die Brücke gibt ihm ihres
	void SchluesselBitte (u32 nTafflyn);		// Antwort kommt an CTafflynRuf::Schluessel()

private:
	enum TKopplung { Ruhe, WartetPubB, Vergleich };
	struct TFund { u8 ID[6]; CIPAddress IP; unsigned nGesehen; tafflyn::draht::Hier Hier; };
	struct TBewohner { u32 nID, nSeit, nErwachsen, nZuletzt; char Name[25]; u8 nStufe, nForm, nTon, nSatt, nHell, nAnhang, nBeruf, nLehrling, bAussehen, nBild, Bild[64], bZieht, bGross; };	// Zeiten in Unix-Sekunden, 0 = noch nicht. bZieht: möchte ausziehen, bGross: ausgewachsen, beides steht nicht im Buch
	struct TNachbar { s8 rssi; unsigned nGehoert, nSeit; char Name[25]; u8 nAkku, nMerkmal, nArt; char Tut[61], Gedanke[161]; u32 nID; u8 nBild, Bild[64]; };	// Zeiten in Sekunden seit dem Start
	struct TRegung { u32 nID; char Was[24]; u16 nNr; u64 nAb, nTutAb; };	// Zeiten in µs seit dem Start

	CBruecke (CNetSubSystem *pNetz);
	void Daten (tafflyn::draht::Inhalt i, const u8 *p, unsigned n);
	void Senden (const u8 *p, unsigned n, const CIPAddress &rAn);
	void Takt (unsigned nJetzt);
	void PruefeFertig (void);

	static CBruecke *s_pIch;
	CNetSubSystem *m_pNetz;
	CSocket *m_pSocket;
	u8 m_ID[6];
	TFund m_Fund[8];
	unsigned m_nFunde;

	// gemerkt auf der SD-Karte
	boolean m_bGekoppelt;
	u8 m_Partner[6];
	char m_PartnerName[25];
	tafflyn::draht::Schluessel m_Schluessel;

	TKopplung m_Kopplung;
	// „Funkbrücke suchen und einrichten“. Die Zahlen kennt seite.html (HOLT)
	enum THolen { HolenNicht, HolenHeim, HolenWeg, HolenVerbinden } m_Holen;
	unsigned m_nHolenSeit, m_nBestaetigt;
	boolean m_bZiel;
	u8 m_Ziel[6];				// diese haben wir gerade ins WLAN geholt
	const char *m_pHolenText;		// warum es nicht ging
	char m_HolenName[33], m_HolenWort[64];
	void HolenTakt (unsigned t);
	void HolenEnde (const char *pText);
	const TFund *Holbar (unsigned *pn) const;
	void Verknuepfen (const TFund &F);
	unsigned m_nKopplungSeit;
	const char *m_pHinweis;
	u8 m_NeuID[6];
	CIPAddress m_NeuIP;
	u8 m_Geheim[32], m_Pub[32];
	tafflyn::draht::Schluessel m_Neu;
	boolean m_bMenschJa, m_bBrueckeJa;

	tafflyn::draht::Sitzung m_Sitzung;
	CIPAddress m_IP, m_WlanIP;		// m_IP: der Weg, der gerade gilt, das Kabel vor dem WLAN
	unsigned m_nKabel;			// zuletzt über das Kabel gehört
	void KabelTakt (unsigned t);
	unsigned m_nGehoert, m_nLetzteSuche, m_nLetzterGruss, m_nLetzterTakt;
	u32 m_nFrei, m_nKleinster, m_nLaufzeit, m_nPakete;
	tafflyn::draht::HardwareWerte m_Werte;	// ihre letzte Messung
	boolean m_bWerte;
	unsigned m_nVerbunden;			// seit wann, Sekunden seit dem Start
	boolean m_bOhneDisplay;	// die Brücke sagt es im Bericht
	char m_Version[17];		// ihrer Firmware, erst ab 0.2.0
	u8 m_nKanal;
	TNachbar m_Nachbar[24];
	TRegung m_Regung[24];
	unsigned m_nNachbarn, m_nGemeldet;	// die ersten m_nGemeldet nennt die Brücke, in ihrer Reihenfolge. Dahinter: eben noch gehört
	boolean m_bListeDa;			// zu diesem Bericht kam die Liste an, ihre Nummern gelten
	void Nachbarn (const u8 *p, unsigned n);
	void NachbarnAltern (unsigned nJetzt);
	static boolean Zeigbar (const TNachbar &N, unsigned nJetzt) { return N.nID || nJetzt - N.nSeit > 5; }	// wer es ist, kommt gleich hinterher
	struct TGeraet { u32 nID, nVersion, nNeu; u8 nLage, nProzent; char Board[25]; unsigned nGesehen; } m_Geraet[24];	// Firmware je Tafflyn, siehe draht.hpp
	unsigned m_nGeraete;
	struct TNeuling { u32 nID; s8 nRSSI; u16 nZahl; char Art[16], Name[25]; unsigned nGesehen, nAufnahme; } m_Neuling[8];	// bitten um Aufnahme
	u32 m_nNeueste, m_nGeprueftVor;		// neueste Firmware der Tafflyns im Netz, 0 = noch nichts gefunden
	char m_Gruppe[65];
	struct TAnfrage { u32 nID; unsigned nZahl; char Name[25]; } m_Anfrage[8];
	unsigned m_nAnfragen;
	TBewohner m_Bewohner[40];	// alle Tafflyns, die diese Basis kennt, auch wenn sie gerade unterwegs sind
	unsigned m_nBewohner, m_nBuchAlt;
	boolean m_bBuchGelesen;
	enum { FernMax = 40000, KofferMax = 160 * 1024, Auftraege = 6 };	// KofferMax wie kSicherungMax
	static unsigned FernGrenze (u8 nWas) { return nWas == 7 ? KofferMax : FernMax; }
	struct TFern { u32 nID; unsigned nNr, nSeit, n; u8 nWas, nLage; boolean bFertig; char *p; } m_Fern[Auftraege];	// Lage wie in draht.hpp
	unsigned m_nFern;
	void FernDaten (const u8 *p, unsigned n);
	unsigned m_nAhnenNr;		// laufende Frage nach der Familie (stammbaum.h), 0 = keine
	struct TAhnen { u32 nID; unsigned nWieder; } m_Ahnen[40];	// wann wieder gefragt wird, Sekunden seit dem Start
	void Ahnen (unsigned nJetzt);
	unsigned m_nSicherNr;		// laufende Bitte um eine Vollsicherung (lager.h), 0 = keine
	struct TPause { u32 nID; unsigned nWieder; } m_SicherPause[40];	// klappte es nicht, erst danach wieder
	void Sichern (unsigned nJetzt);
	unsigned m_nWerteNr;		// laufende Frage nach den Messwerten eines Tafflyns, 0 = keine
	struct TWerte { u32 nID; unsigned nUm, nWieder; int nLast, nGrad, nFrei, nRSSI, nSeit; } m_TWerte[24];	// nUm: Sekunden seit dem Start, 0 = noch keine
	void WerteHolen (unsigned nJetzt);
	void Buch (void);
	void BuchSichern (unsigned nUhr);
	void Bewohner (const u8 *p, unsigned n);
};

// Text für JSON: Anführungszeichen, Schrägstriche und Steuerzeichen entschärft
void JsonText (CString *pZiel, const char *pText);
void BildText (CString *pZiel, const u8 *p, unsigned n);	// Aussehen in Hex
