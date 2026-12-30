// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
// TafflynMesh als Aufgabe in TafflynOS: sucht das Funkmodem im Heimnetz, hält die Verbindung und lässt den Repeater laufen
#pragma once
#include "mesh/aprs.h"
#include "mesh/mqttnetz.h"
#include "modulschalter.h"
#include <circle/net/ipaddress.h>
#include <circle/net/netsubsystem.h>
#include <circle/net/socket.h>
#include <circle/sched/task.h>
#include <circle/string.h>

boolean IPLesen (const char *p, u8 *pZiel);	// „192.168.178.1“ in vier Byte

class CModemLeitung : public Netzleitung
{
public:
	CModemLeitung (CNetSubSystem *pNetz) : m_pNetz (pNetz), m_pSocket (0), m_nDa (0), m_nAb (0) {}
	~CModemLeitung (void) override { delete m_pSocket; }
	boolean Verbinden (const CIPAddress &rIP, u16 nPort);	// wartet, andere Aufgaben laufen weiter
	bool verbinde (const char *pHost, uint16_t nPort) override;	// ebenso, Name oder IP
	bool verbunden () override { return m_pSocket != 0; }
	int lies (uint8_t *pZiel, int nMax) override;
	bool schreibe (const uint8_t *p, int n) override;
	void trenne () override;
private:
	CNetSubSystem *m_pNetz;
	CSocket *m_pSocket;
	u8 m_Puffer[1700];
	int m_nDa, m_nAb;
};

// Meldet gehörte Pakete an einen MQTT-Server. Eigene Aufgabe, damit der Repeater nie auf fremde Server wartet
class CObserverDienst : public CTask
{
public:
	CObserverDienst (CNetSubSystem *pNetz, const Observer::Wahl &rWahl);
	~CObserverDienst (void) { delete m_pObserver; }
	void Run (void) override;
	void Beenden (void) { m_bEnde = TRUE; }		// danach nicht mehr anfassen
	const Observer &Stand (void) const { return *m_pObserver; }
private:
	CModemLeitung m_Leitung;
	Observer *m_pObserver;
	volatile boolean m_bEnde;
};

// APRS: ebenfalls eine eigene Aufgabe
class CAprsDienst : public CTask
{
public:
	CAprsDienst (CNetSubSystem *pNetz, const Aprs::Wahl &rWahl);
	~CAprsDienst (void) { delete m_pAprs; }
	void Run (void) override;
	void Beenden (void) { m_bEnde = TRUE; }		// danach nicht mehr anfassen
	const Aprs &Stand (void) const { return *m_pAprs; }
private:
	CModemLeitung m_Leitung;
	Aprs *m_pAprs;
	volatile boolean m_bEnde;
};

class CMeshDienst : public CTask
{
public:
	static void Starten (CNetSubSystem *pNetz) { s_pNetz = pNetz; Nachstarten (); }
	static void Nachstarten (void) { if (!s_pIch && s_pNetz && modul::An (modul::Mesh)) s_pIch = new CMeshDienst (s_pNetz); }
	static CMeshDienst *Get (void) { return modul::An (modul::Mesh) ? s_pIch : 0; }	// ausgeschaltet gibt es ihn für niemanden
	void Run (void) override;

	boolean Laeuft (void) const { return m_bLaeuft; }
	boolean Modem (const char *pIP, unsigned nPort, const char *pToken);	// merken und verbinden. Leere IP: vergessen
	// Eine Frage an ein TafflynOS Mini an derselben MQTT-Brücke. Gehört dem Fragenden, 0 = nicht mehr warten
	struct TMiniFrage { char Mini[9]; const u8 *pHin; unsigned nHin; u8 *pHer; unsigned nMax, nHer; unsigned nStatus; boolean bUnterwegs; };	// nStatus: 0, bis die Antwort da ist
	void MiniFragen (TMiniFrage *p) { m_pFrage = p; }
	boolean MiniWeg (void) const { return m_pModul && m_pModul->da (); }		// der Server ist da
	boolean MiniFund (int i, char *pKennung, char *pName, boolean *pTaugt) const;	// FALSE = so viele gibt es nicht
	const MqttZiel &ModulZiel (void) const { return m_Modul.ziel; }
	boolean ModulSetzen (const MqttModul::Wahl &rWahl);		// MQTT-Modul. Leerer Host: aus
	static const unsigned Observers = 4;
	boolean ObserverSetzen (unsigned nNr, const Observer::Wahl &rWahl);	// Leerer Host: weg
	const char *FunklandSetzen (const char *pOwner, const char *pMail, unsigned nTage);	// "" = gut. Ohne Besitzer: leer. 0 Tage: stille Stationen bleiben
	boolean AprsSetzen (Aprs::Wahl w);			// Leeres Passcode-Feld „*“: der alte bleibt
	boolean OrtSetzen (boolean bDa, int nLat, int nLon, boolean bZeigen);	// Millionstel Grad. bZeigen: grob im eigenen Hallo
	boolean Ort (int *pLat, int *pLon) const { return m_Aprs.ort ? *pLat = m_Aprs.lat, *pLon = m_Aprs.lon, TRUE : FALSE; }	// nur fürs Heimnetz
	const Aprs *AprsStand (void) const { return m_pAprs ? &m_pAprs->Stand () : 0; }
	boolean Fertig (modul::TModul m) const { if (m == modul::Aprs) return m_Aprs.ruf[0] != 0; boolean b = FALSE; for (const auto &w : m_Wahl) b |= w.ziel.host[0] != 0; return m == modul::Mesh ? m_IP[0] != 0 : m == modul::Luecke ? m_Modul.ziel.host[0] != 0 : b; }
	void Json (CString *pZiel);	// Einstellungen und gefundene Modems
	void UpdateJson (CString *pZiel);	// für updateliste.h, siehe modemupdate.cpp
	void Erwarten (void);		// gleich kommt ein neues Modem ins WLAN
	const char *ModemErneuern (const char *pPasswort, const char *pIP);	// neue Firmware übers WLAN. pPasswort: nur für openHop, das von dessen Webseite. pIP: ein gefundenes openHop-Modem, leer = das verbundene

private:
	CMeshDienst (CNetSubSystem *pNetz);
	void Suchen (void);
	void Laden (void);
	void MqttLaden (void);
	boolean MqttSpeichern (void);
	void FunklandLaden (void);
	void Schalter (void);
	static CMeshDienst *s_pIch;
	static CNetSubSystem *s_pNetz;
	CNetSubSystem *m_pNetz;
	CModemLeitung m_Leitung;
	CSocket *m_pSuche;
	struct TFund { char IP[16], Name[33], Version[24]; u16 nPort; boolean bToken, bOpenHop; unsigned nGesehen; } m_Fund[8];
	unsigned m_nFunde;
	TFund *Fund (const char *pIP);				// gefunden oder neu, 0 = kein Platz
	void OpenHopFund (const u8 *p, unsigned n, const char *pIP);	// Antwort per mDNS (mesh/openhopsuche.h)
	Observer::Wahl m_Wahl[Observers];
	CObserverDienst *m_pObserver[Observers];
	MqttModul::Wahl m_Modul;
	CModemLeitung m_ModulLeitung;
	MqttModul *m_pModul;
	TMiniFrage *m_pFrage;
	u32 m_nLauf;
	void MiniTakt (void);
	static void MiniAntwort (void *pIch, const char *pMini, const uint8_t *p, size_t n);
	boolean m_bModulNeu, m_bLuecke;
	char m_IP[16], m_Token[33];
	unsigned m_nPort;
	char m_Owner[65], m_Mail[64];
	unsigned m_nTage;
	Aprs::Wahl m_Aprs;		// samt dem eigenen Ort
	boolean m_bZeigen;
	CAprsDienst *m_pAprs;
	void OrtLaden (void);
	void AprsNeu (void);
	boolean m_bLaeuft, m_bNeu;
	unsigned m_nGleich;		// bis dahin verbindet sich ein eben aufgenommenes Modem von selbst
	// Firmware des Modems (modemupdate.cpp)
	boolean Rahmen (u8 nBefehl, const void *p, unsigned n, u8 nAntwort, u8 *pZiel, unsigned *pLang, unsigned nFrist = 5000);
	const char *Schicken (u8 nWas, const u8 *p, unsigned n);
	const char *Erneuern (const char *pIP, unsigned nPort, const char *pToken);
	void WeitereErneuern (void);		// auch die Modems im Heimnetz, die gerade niemand benutzt
	const char *OpenHop (void);
	boolean NeueFassung (void) const;	// für das verbundene Modem liegt etwas Neueres im Vorrat
	void ErneuernTakt (void);
	struct TWerte { char IP[16], Board[24]; int nAkku, nGrad, nFrei, nRSSI, nSeit; unsigned nUm, nWieder; } m_Werte[4];	// aus /stand der Modems, nUm 0 = noch keine
	void WerteHolen (void);
	char m_WeiterIP[16];		// dieses andere Modem bekommt gerade seine Firmware
	enum TNeu { NeuNichts, NeuWartet, NeuLaeuft, NeuFertig, NeuFehler } m_Neu;
	unsigned m_nNeuProzent, m_nNeuVersuch;
	const char *m_pNeuFehler;
	char m_Passwort[65], m_NeuIP[16];	// m_NeuIP: openHop-Modem, das gerade übernommen wird
};
