// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
#include "espnow.h"
#include "bruecke.h"
#include "kernel.h"
#include "zustand.h"
#include "tafflyn/draht.hpp"
#include <circle/logger.h>
#include <circle/sched/scheduler.h>
#include <circle/sched/task.h>
#include <circle/timer.h>
#include <circle/util.h>
#include <fatfs/ff.h>
#ifdef TAFFLYN_H616
	#include "h3/uwe.h"
#elif !defined TAFFLYN_EMULATOR && !defined TAFFLYN_OHNE_ESPNOW
// aus circle.patch, addon/wlan/bcm4343.cpp
int TafflynAktion (void);
int TafflynAktionHorche (int nKanal);
int TafflynAktionSuche (void);
unsigned TafflynAktionSende (const void *p, unsigned n);
int TafflynAktionFertig (unsigned *pNummer);
unsigned TafflynAktionLies (void *p, unsigned n, int *pStaerke);
void TafflynAktionMac (unsigned char *p);
#endif

namespace d = tafflyn::draht;
static const char Von[] = "espnow";

namespace espnow
{
#define MERK "SD:/espnow-eingebaut.txt"		// liegt sie da, ist der Versuch eingeschaltet
constexpr unsigned kRunden = 50;
static const u8 kAlle[6] = {255, 255, 255, 255, 255, 255};
static const char kMarke[] = "TAFFLYN-PROBE";	// danach Art, Richtung, Nummer der Messung (2) und des Pakets

// Diese Zahlen kennt einstellungen.html
enum TLage { Nie, Laeuft, Fertig, Gescheitert };
static boolean s_bBereit, s_bBitte;
static int s_nKanal;
static u8 s_MAC[6], s_Bruecke[6];
static u32 s_nGehoert;				// ESP-NOW-Pakete von anderen als der Messung
static struct { u8 MAC[6]; int nStark; u32 nPakete; } s_Wer[16];
static unsigned s_nWer;
static struct { TLage Lage; u16 nNr; unsigned nRein[2], nRaus[2], nJa, nGesendet, nStark, nKanal; boolean bAntwort, bErgebnis; const char *pText; } s_M = {Nie, 0, {0, 0}, {0, 0}, 0, 0, 0, 0, FALSE, FALSE, ""};

static u32 Ms (void) { return CTimer::GetClockTicks64 () / 1000; }

// ---------------------------------------------------------------- der Treiber
#ifdef TAFFLYN_H616
static boolean Beginne (void) { uwe_adresse (s_MAC); return lx_aktion (g_Zustand.bKabel ? 1 : 0) != 0; }
static int Horche (int nWill) { static int nIst = 1; if (g_Zustand.bKabel && nWill && nWill != nIst) lx_aktion (nIst = nWill); return uwe_aktion_kanal (); }
static void Suche (void) {}
static unsigned Sende (const void *p, unsigned n) { return uwe_aktion_senden (p, n); }
static int Quittung (unsigned *p) { return uwe_aktion_fertig (p); }
static unsigned Hole (void *p, unsigned n, int *pStark) { return uwe_aktion_lesen (p, n, pStark); }
#elif defined TAFFLYN_EMULATOR || defined TAFFLYN_OHNE_ESPNOW
static boolean Beginne (void) { return FALSE; }
static int Horche (int) { return 0; }
static void Suche (void) {}
static unsigned Sende (const void *, unsigned) { return 0; }
static int Quittung (unsigned *) { return -1; }
static unsigned Hole (void *, unsigned, int *) { return 0; }
#else
static boolean Beginne (void) { TafflynAktionMac (s_MAC); return s_bBereit; }
static int Horche (int nWill) { return TafflynAktionHorche (nWill); }
static void Suche (void) { TafflynAktionSuche (); }
static unsigned Sende (const void *p, unsigned n) { return TafflynAktionSende (p, n); }
static int Quittung (unsigned *p) { return TafflynAktionFertig (p); }
static unsigned Hole (void *p, unsigned n, int *pStark) { return TafflynAktionLies (p, n, pStark); }
#endif

boolean An (void)
{
	static int nAn = -1;
	FILINFO F;
	if (nAn < 0) nAn = f_stat (MERK, &F) == FR_OK;
	return nAn;
}
void Vorbereiten (void)
{
#if !defined TAFFLYN_H616 && !defined TAFFLYN_EMULATOR && !defined TAFFLYN_OHNE_ESPNOW
	if (An ()) s_bBereit = TafflynAktion () != 0;	// später ginge das Heimnetz dabei kurz verloren
#endif
}
const char *Schalten (boolean bAn)
{
	if (bAn == An ()) return "";
	if (bAn && !DateiSchreiben (MERK, "1", 1)) return "Die SD-Karte nimmt gerade nichts an.";
	if (!bAn) f_unlink (MERK);
	g_Zustand.bNeustart = TRUE;
	return "";
}

// ---------------------------------------------------------------- Messen
const char *Messen (void)
{
	if (!s_bBereit) return "Der eingebaute Funkchip ist dafür nicht bereit.";
	if (s_M.Lage == Laeuft || s_bBitte) return "";
	if (!CBruecke::Get () || !CBruecke::Get ()->Offen ()) return "Zum Messen muss eine Funkbrücke verbunden sein.";
	s_bBitte = TRUE;
	return "";
}
void Ergebnis (const u8 *p, unsigned n)		// siehe Inhalt::Probe
{
	if (n < 14 || (p[0] | p[1] << 8) != s_M.nNr || s_M.Lage != Laeuft) return;
	memcpy (s_Bruecke, p + 3, 6);
	s_M.nKanal = p[9], s_M.bAntwort = TRUE;
	if (p[2]) s_M.nRaus[0] = p[11], s_M.nRaus[1] = p[12], s_M.bErgebnis = TRUE;
}

class CEspNow : public CTask
{
public:
	CEspNow (void) { SetName ("espnow"); }
	void Run (void) override;
private:
	void Lesen (void);
	void Messung (void);
	boolean Schicke (const u8 *pAn, unsigned nArt, unsigned nPaket);
	void Warte (unsigned nMs) { for (const u32 t = Ms (); Ms () - t < nMs;) Lesen (), CScheduler::Get ()->MsSleep (5); }
};
void CEspNow::Lesen (void)
{
	static u8 r[1600], p[kNutzlast];
	int nStark = 0;
	const int nWill = g_Zustand.bKabel ? CBruecke::Get () && CBruecke::Get ()->Kanal () ? CBruecke::Get ()->Kanal () : 1 : 0;
	const int nKanal = Horche (nWill);
	if (nKanal != s_nKanal && nKanal) CLogger::Get ()->Write (Von, LogNotice, "Horche auf Kanal %d", nKanal);
	s_nKanal = nKanal;
	for (unsigned i = 0, n; i < 32 && (n = Hole (r, sizeof r, &nStark)); i++)
	{
		const unsigned l = Lies (r, n, p);
		constexpr unsigned kM = sizeof kMarke - 1;
		if (!l) continue;
		if (l >= kM + 5 && !memcmp (p, kMarke, kM))
		{
			if (p[kM + 1] == 1 && s_M.Lage == Laeuft && (p[kM + 2] | p[kM + 3] << 8) == s_M.nNr) s_M.nRein[p[kM] & 1]++, s_M.nStark = -nStark;
			continue;
		}
		if (!s_nGehoert++) CLogger::Get ()->Write (Von, LogNotice, "Erstes ESP-NOW-Paket ueber den eingebauten Funk, %d dBm", nStark);
		unsigned w = 0;
		while (w < s_nWer && memcmp (s_Wer[w].MAC, r + 10, 6)) w++;
		if (w == s_nWer) { if (w == 16) continue; s_nWer++, memcpy (s_Wer[w].MAC, r + 10, 6), s_Wer[w].nPakete = 0; }
		s_Wer[w].nStark = nStark, s_Wer[w].nPakete++;
	}
}
boolean CEspNow::Schicke (const u8 *pAn, unsigned nArt, unsigned nPaket)	// TRUE = bestätigt
{
	u8 p[64] = {0}, r[kRahmenMax];
	constexpr unsigned kM = sizeof kMarke - 1;
	memcpy (p, kMarke, kM);
	p[kM] = nArt, p[kM + 1] = 0, p[kM + 2] = s_M.nNr, p[kM + 3] = s_M.nNr >> 8, p[kM + 4] = nPaket;
	const unsigned n = Baue (r, s_MAC, pAn, p, sizeof p);
	unsigned nIst, nNr = 0;
	while (Quittung (&nIst) >= 0) {}		// Reste
	for (const u32 t = Ms (); !(nNr = Sende (r, n)) && Ms () - t < 100;) Warte (5);
	if (!nNr) return FALSE;
	s_M.nGesendet++;
	for (const u32 t = Ms (); Ms () - t < 150;)
	{
		const int nJa = Quittung (&nIst);
		if (nJa >= 0 && nIst == nNr) return nJa == 1;
		Lesen ();
		CScheduler::Get ()->MsSleep (2);
	}
	return FALSE;
}
void CEspNow::Messung (void)
{
	const u16 nNr = s_M.nNr + 1 + (Ms () & 0xFF);
	memset (&s_M, 0, sizeof s_M);
	s_M.nNr = nNr, s_M.pText = "", s_M.Lage = Laeuft;
	const auto Schluss = [] (const char *pText) { s_M.pText = pText, s_M.Lage = Gescheitert; };
	if (!CBruecke::Get ()) return Schluss ("Die Funkbrücke ist nicht verbunden.");
	for (unsigned i = 0; i < 3 && !s_M.bAntwort; i++)
	{
		CBruecke::Get ()->Probe (nNr, s_MAC, kRunden);
		for (const u32 t = Ms (); !s_M.bAntwort && Ms () - t < 1000;) Warte (20);
	}
	if (!s_M.bAntwort) return Schluss ("Die Funkbrücke kennt diese Messung noch nicht. Sie braucht erst die neue Firmware.");
	if (!s_nKanal) return Schluss ("Dein WLAN läuft auf 5 GHz. ESP-NOW gibt es nur auf 2,4 GHz.");
	if (s_M.nKanal != (unsigned) s_nKanal) return Schluss ("TafflynOS und die Funkbrücke sind auf verschiedenen Kanälen.");
	const u32 t = Ms ();
	for (unsigned i = 0; i < kRunden && Ms () - t < 9000; i++)
	{
		if (Schicke (s_Bruecke, 0, i)) s_M.nJa++;
		Schicke (kAlle, 1, i);
		Warte (10);
	}
	while (!s_M.bErgebnis && Ms () - t < 14000) Warte (20);
	if (!s_M.bErgebnis) return Schluss ("Die Funkbrücke hat ihr Ergebnis nicht geschickt.");
	s_M.Lage = Fertig;
	CLogger::Get ()->Write (Von, LogNotice, "Messung auf Kanal %d: gehoert direkt %u, Rundruf %u, gesendet direkt %u, Rundruf %u, bestaetigt %u, je von %u", s_nKanal, s_M.nRein[0], s_M.nRein[1], s_M.nRaus[0], s_M.nRaus[1], s_M.nJa, kRunden);
}
void CEspNow::Run (void)
{
	CScheduler::Get ()->Sleep (3);
	if (!(s_bBereit = Beginne ())) { CLogger::Get ()->Write (Von, LogWarning, "Der eingebaute Funkchip kann es nicht"); return; }
	u32 nSuche = Ms ();
	unsigned nSuchen = 0;
	while (1)
	{
		Lesen ();
		// Der Zero 2 W hört nach dem Einschalten erst nach einer vollen Suche. Bleibt es still, noch zweimal
		if (s_nKanal && nSuchen < 3 && (!nSuchen || (!s_nGehoert && Ms () - nSuche > 60000))) nSuchen++, nSuche = Ms (), Suche ();
		if (s_bBitte) Messung (), s_bBitte = FALSE;
		CScheduler::Get ()->MsSleep (10);
	}
}
void Starten (void) { if (An ()) new CEspNow; }

void Json (CString *pZiel)
{
	CString T;
	T.Format ("{\"an\":%s,\"bereit\":%s,\"kanal\":%d,\"mac\":\"%02X:%02X:%02X:%02X:%02X:%02X\",\"gehoert\":%u,\"wer\":[", An () ? "true" : "false", s_bBereit ? "true" : "false", s_nKanal,
		s_MAC[0], s_MAC[1], s_MAC[2], s_MAC[3], s_MAC[4], s_MAC[5], s_nGehoert);
	pZiel->Append (T);
	for (unsigned i = 0; i < s_nWer; i++) T.Format ("%s[%u,%d]", i ? "," : "", s_Wer[i].nPakete, s_Wer[i].nStark), pZiel->Append (T);
	T.Format ("],\"messung\":{\"lage\":%u,\"von\":%u,\"rein\":[%u,%u],\"raus\":[%u,%u],\"ja\":%u,\"stark\":%d,\"text\":\"%s\"}}", (unsigned) s_M.Lage, kRunden, s_M.nRein[0], s_M.nRein[1], s_M.nRaus[0], s_M.nRaus[1], s_M.nJa,
		-(int) s_M.nStark, s_M.pText);
	pZiel->Append (T);
}
}
