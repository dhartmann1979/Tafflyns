// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
#include "matrixdienst.h"
#include "aktualisieren.h"
#include "bruecke.h"
#include "moduldienst.h"
#include "updateliste.h"
#include "zustand.h"
#include "mesh/plattform.h"
#include <circle/logger.h>
#include <circle/sched/scheduler.h>
#include <circle/timer.h>
#include <circle/util.h>
#include <fatfs/ff.h>
#include <tafflyn/matrixfunk.hpp>

#define DATEI "SD:/module/matrixuhr.bin"
namespace matrixdienst
{
static tafflyn::MatrixUhren s_U;
static boolean s_bGeladen;
static u32 Ms (void) { return CTimer::GetClockTicks64 () / 1000; }

static void Laden (void)
{
	if (s_bGeladen) return;
	s_bGeladen = TRUE;
	u8 b[tafflyn::MatrixUhren::kBytes];
	s_U.lade (b, DateiLesen (DATEI, b, sizeof b));
}
static void Sichern (void)
{
	if (!s_U.holeSichern ()) return;
	u8 b[tafflyn::MatrixUhren::kBytes];
	const unsigned n = s_U.packe (b);
	if (!(n ? DateiSchreiben (DATEI, b, n) : DateiWeg (DATEI))) CLogger::Get ()->Write ("matrixuhr", LogWarning, "Die SD-Karte nimmt nichts an");
}
// Die Uhr folgt der Brücke, deren Ruf sie hört. Das Gruppenpasswort kommt ebenfalls von dort
static void Lage (void)
{
	Laden ();
	s_U.setzeId (CBruecke::Get ()->Kennung ());
	s_U.schluessel.setze (CBruecke::Get ()->Gruppe ());
}

// ---------------------------------------------------------------- Firmware für die Uhren, aus dem Firmware-Archiv auf der SD-Karte
static CString s_Datei;
static boolean Stueck (u32 nStelle, u8 *p, unsigned n)
{
	FIL D;
	UINT nDa = 0;
	if (f_open (&D, s_Datei, FA_READ) != FR_OK) return FALSE;
	const boolean bGut = f_lseek (&D, nStelle) == FR_OK && f_read (&D, p, n, &nDa) == FR_OK && nDa == n;
	f_close (&D);
	return bGut;
}
static void Nachsehen (void)
{
	CString Ordner, Fassung;
	FILINFO I;
	u8 k[tafflyn::UhrBildKopf::kBytes];
	tafflyn::UhrBildKopf K;
	if (CAktualisierung::GeraeteOrdner (&Ordner, &Fassung))
	{
		s_Datei = Ordner, s_Datei.Append ("/tafflyns-matrixuhr-esp8266-v"), s_Datei.Append (Fassung), s_Datei.Append ("-update.bin");
		if (f_stat (s_Datei, &I) == FR_OK && Stueck (0, k, sizeof k) && K.lies (k) && K.groesse + sizeof k == I.fsize) return s_U.firmware (K.version, I.fsize);
	}
	s_U.firmware (0, 0);
}
static bool Lies (void *, uint32_t nStelle, uint8_t *p, size_t n)
{
	static u8 b[tafflyn::kUhrBlock];		// ein Block auf einmal, nicht achtmal die Datei öffnen
	static u32 nVon = 0, nFuer = 0;
	static unsigned nDa = 0;
	const u32 nAb = nStelle - nStelle % sizeof b;
	if (nFuer != s_U.neue () || nVon != nAb || !nDa)
	{
		nVon = nAb, nFuer = s_U.neue (), nDa = sizeof b;
		FILINFO I;
		if (f_stat (s_Datei, &I) != FR_OK || I.fsize <= nAb) return nDa = 0, false;
		if (I.fsize - nAb < nDa) nDa = I.fsize - nAb;
		if (!Stueck (nAb, b, nDa)) return nDa = 0, false;
	}
	if (nStelle - nVon + n > nDa) return false;
	memcpy (p, b + nStelle - nVon, n);
	return true;
}

static struct { u32 nID; s8 nRSSI; } s_Empfang[tafflyn::MatrixUhren::kMax];
boolean Funk (const u8 *p, unsigned n, s8 nRSSI)
{
	if (n < 8 || (p[6] | p[7] << 8) != tafflyn::kMatrixNetzId) return FALSE;
	Lage ();
	s_U.paket (p, n, Ms ());
	if (n >= 12)
	{
		const u32 nVon = p[8] | p[9] << 8 | p[10] << 16 | (u32) p[11] << 24;
		for (unsigned i = 0; i < s_U.zahl (); i++) if (s_U.uhr (i).id == nVon) s_Empfang[i] = {nVon, nRSSI};
	}
	Sichern ();
	u8 z[tafflyn::kMatrixTeilPaket];
	while (const unsigned l = s_U.teil (z, Lies, 0, Ms ()))
	{
		CBruecke::Get ()->Funk (z, l);
		CScheduler::Get ()->MsSleep (5);	// so lange braucht der Funk für eins, mehr stauen sich nur in der Brücke und in der Uhr
	}
	return TRUE;
}
void Takt (void)
{
	Lage ();
	static u32 nGesehen = 0;
	if (s_U.zahl () && !s_U.holt (Ms ()) && (!nGesehen || Ms () - nGesehen >= 60000)) nGesehen = Ms () | 1, Nachsehen ();
	{
		tafflyn::UhrWarnung W[tafflyn::UhrWarnungen::kMax];
		const int n = s_U.zahl () ? CModulDienst::Get ()->Warnungsliste (W, tafflyn::UhrWarnungen::kMax) : -1;
		if (n >= 0) s_U.warnungen (W, n, plattform::uhrzeit ());
	}
	u8 z[tafflyn::kMatrixTeilPaket];
	if (const unsigned n = s_U.tick (Ms (), z)) CBruecke::Get ()->Funk (z, n);
}
void UpdateJson (CString *pZiel)
{
	using namespace updateliste;
	Laden ();
	const u32 ms = Ms ();
	for (unsigned i = 0; i < s_U.zahl (); i++)
	{
		const tafflyn::MatrixUhren::Uhr &u = s_U.uhr (i);
		TEintrag E ("matrixuhr", "funk");
		E.ID.Format ("%08X", (unsigned) u.id), E.Name = "Matrix-Uhr", E.Geraet = "LED-Matrix 32 × 8", E.Fassung = u.fw;
		E.nProzent = s_U.prozent (u, ms), E.bDa = u.da (ms) || E.nProzent >= 0;
		if (u.gehoert) E.nVor = (ms - u.ms) / 1000;
		if (s_U.veraltet (u)) updateliste::Fassung (&E.Neu, s_U.neue ()), E.Lage = E.nProzent >= 0 ? Laedt : E.bDa && s_U.holt (ms) ? Wartet : Bereit;
		if (E.bDa && u.frei) E.nFrei = u.frei, E.nSeit = u.laufzeit + (ms - u.ms) / 1000;
		for (const auto &x : s_Empfang) if (E.bDa && x.nID == u.id && x.nRSSI) E.nRSSI = x.nRSSI;
		Dazu (pZiel, E);
	}
}
boolean Da (void) { Laden (); return s_U.zahl () > 0; }

void Json (CString *pZiel)
{
	Laden ();
	const u32 ms = Ms ();
	pZiel->Append ("{\"uhren\":[");
	for (unsigned i = 0; i < s_U.zahl (); i++)
	{
		const tafflyn::MatrixUhren::Uhr &u = s_U.uhr (i);
		CString T;
		T.Format ("%s{\"id\":\"%08X\",\"fw\":", i ? "," : "", (unsigned) u.id);
		pZiel->Append (T);
		JsonText (pZiel, u.fw);
		if (const int k = s_U.prozent (u, ms); k >= 0 || (s_U.veraltet (u) && u.da (ms)))
		{
			const unsigned v = s_U.neue ();
			T.Format (",\"neu\":\"%u.%u.%u\",\"prozent\":%d", v >> 16, v >> 8 & 255, v & 255, k);
			pZiel->Append (T);
		}
		T.Format (",\"da\":%s,\"vor\":%d,\"offen\":%s,\"hell\":%u,\"nacht\":%u,\"von\":%u,\"bis\":%u,\"zeigt\":%u,\"gedreht\":%s,\"spass\":%s", u.da (ms) ? "true" : "false", u.gehoert ? (int) ((ms - u.ms) / 1000) : -1,
			  u.offen ? "true" : "false", u.soll.hell, u.soll.nachtAus ? 1 : 0, u.soll.von, u.soll.bis, u.soll.zeigt, u.soll.gedreht ? "true" : "false", u.soll.ernst ? "false" : "true");
		pZiel->Append (T);
		if (u.ist.neu)
		{
			const tafflyn::UhrMehr &m = u.soll.neu ? u.soll.mehr : u.ist.mehr;
			T.Format (",\"wechsel\":%u,\"szenen\":%u,\"oft\":%u,\"wetter\":%u,\"wetteruhr\":%u,\"stunde\":%u,\"morgen\":%u,\"zeit\":%u,\"sekunden\":%u,\"tempo\":%u,\"warnung\":%u,\"laeufe\":%u,\"warnalle\":%u,\"laufschrift\":%u,\"anderes\":%u,\"nachthell\":%u,\"warnnachts\":%u", (unsigned) m.wechsel, (unsigned) m.spass,
				  m.oft, m.wetter, m.wetterUhr ? 1 : 0, m.stunde ? 1 : 0, m.morgen ? 1 : 0, m.zeit, m.sekunden, m.tempo, m.warnung, m.laeufe, m.warnAlle, m.laufschrift, m.anderes, m.nachtHell, m.warnNachts ? 1 : 0);
			pZiel->Append (T);
		}
		pZiel->Append ("}");
	}
	pZiel->Append ("]}");
}

const char *Befehl (const char *pWas, const char *pForm, TFeld *pFeld)
{
	static const char Nicht[] = "Diese Uhr gibt es hier nicht mehr.";
	char t[12];
	Laden ();
	if (!pFeld (pForm, "id", t, sizeof t)) return Nicht;
	const u32 nID = strtoul (t, 0, 16);
	if (!strcmp (pWas, "weg")) { if (!s_U.entferne (nID)) return Nicht; Sichern (); return ""; }
	if (!strcmp (pWas, "finden")) return s_U.finde (nID, Ms ()) ? "" : "Die Uhr ist gerade nicht erreichbar.";
	if (!strcmp (pWas, "zeigen"))
	{
		const unsigned n = pFeld (pForm, "nr", t, sizeof t) ? strtoul (t, 0, 10) : 0;
		return n < 256 && s_U.zeige (nID, n, Ms ()) ? "" : "Die Uhr ist gerade nicht erreichbar.";
	}
	if (strcmp (pWas, "setze")) return Nicht;
	static const char *const F[] = {"hell", "nacht", "von", "bis", "zeigt", "gedreht", "spass"};
	unsigned w[7];
	for (unsigned i = 0; i < 7; i++)
	{
		if (!pFeld (pForm, F[i], t, sizeof t) || *t < '0' || *t > '9') return "Angaben fehlen.";
		w[i] = strtoul (t, 0, 10);
		if (w[i] > 255) return "Diese Einstellung gibt es nicht.";
	}
	tafflyn::UhrEinstellung e;
	e.hell = w[0], e.nachtAus = w[1], e.von = w[2], e.bis = w[3], e.zeigt = w[4], e.gedreht = w[5], e.ernst = !w[6];
	if (pFeld (pForm, "wechsel", t, sizeof t))		// fehlt bei einer Seite aus einer älteren Fassung: Dann bleibt es, wie es ist
	{
		static const char *const M[] = {"wechsel", "szenen", "oft", "wetter", "wetteruhr", "stunde", "morgen", "zeit", "sekunden", "tempo", "warnung", "laeufe", "warnalle", "laufschrift", "anderes", "nachthell", "warnnachts"};
		unsigned m[17];
		for (unsigned i = 0; i < 17; i++)
		{
			if (!pFeld (pForm, M[i], t, sizeof t) || *t < '0' || *t > '9') return "Angaben fehlen.";
			m[i] = strtoul (t, 0, 10);
			if (i > 1 && m[i] > 15) return "Diese Einstellung gibt es nicht.";
		}
		tafflyn::UhrMehr &x = e.mehr;
		e.neu = true, x.wechsel = m[0], x.spass = m[1], x.oft = m[2], x.wetter = m[3], x.wetterUhr = m[4], x.stunde = m[5], x.morgen = m[6], x.zeit = m[7], x.sekunden = m[8], x.tempo = m[9], x.warnung = m[10], x.laeufe = m[11], x.warnAlle = m[12], x.laufschrift = m[13], x.anderes = m[14], x.nachtHell = m[15], x.warnNachts = m[16];
	}
	if (!e.gueltig ()) return "Diese Einstellung gibt es nicht.";
	if (!s_U.setze (nID, e)) return Nicht;
	Sichern ();
	return "";
}
}
