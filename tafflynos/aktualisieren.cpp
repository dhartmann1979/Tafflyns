// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
#include "aktualisieren.h"
#include "badgedienst.h"
#include "bluetoothchip.h"
#include "bruecke.h"
#include "datenbank.h"
#include "einstellung.h"
#include "kernel.h"
#include "protokoll.h"
#include "speicher.h"
#include "zustand.h"
#include <bearssl.h>
#include <circle/bcmpropertytags.h>
#include <circle/bcmwatchdog.h>
#include <circle/logger.h>
#include <circle/memory.h>
#include <circle/net/dnsclient.h>
#include <circle/net/ntpclient.h>
#include <circle/startup.h>
#include <circle/time.h>
#include <fatfs/ff.h>
#include <circle/timer.h>
#include <circle/util.h>

#ifndef UPDATE_KANAL		// die Probe im Emulator nimmt einen eigenen Server und Schlüssel
#define UPDATE_KANAL "https://raw.githubusercontent.com/dhartmann1979/Tafflyns/main/tafflynos-kanal2.txt"	// kanal.txt bleibt auf 0.5.0: Ältere nehmen keinen Kernel über 2 MB an
#define UPDATE_ORT "https://github.com/dhartmann1979/Tafflyns/releases/download/tafflynos-v"
#define UPDATE_TAFFLYNS "https://github.com/dhartmann1979/Tafflyns/releases"	// die Geräte und TafflynOS Mini haben ihr eigenes Release
#define UPDATE_TEXTE "https://raw.githubusercontent.com/dhartmann1979/Tafflyns/main/aenderungen.json"	// tools/oeffentlich/changelog_liste.py
// Öffentlicher Schlüssel für die Unterschrift, derselbe wie in firmware/components/tafflyn_release/update_schluessel.txt
#define UPDATE_SCHLUESSEL "04e48579ab8abc3804ff1e1aca732c3547b56be40f2b5f2a149d94de112f190745f015d5b7f285879e50c2970269de670b4afd348054f197db933fb6c11b4b303d"
#endif
#ifndef UPDATE_PROBE
#define UPDATE_PROBE 180	// s im Heimnetz, dann bleibt die neue Fassung
#define UPDATE_NACH_START 120
#endif

#ifdef TAFFLYN_LINUX		// pi/linux: der ganze Unterbau in einer Datei, das Startprogramm (boot.cmd) liest dieselben beiden Textdateien
#if AARCH == 64 || defined TAFFLYN_H616
#define KERNEL "orangepi-zero2"
#else
#define KERNEL "bananapi-m2-zero"
#endif
#elif RASPPI == 1
#define KERNEL "kernel"
#elif RASPPI <= 3
#define KERNEL "kernel8"
#elif RASPPI == 4
#define KERNEL "kernel8-rpi4"
#else
#define KERNEL "kernel_2712"
#endif
#define CONFIG SD "/config.txt"
#define PROBE SD "/tryboot.txt"
#define STAND SD "/update.txt"		// „<Version> <Versuche> <lief>“: zuletzt eingespielte Fassung
#ifdef TAFFLYN_LINUX
#define MAX (15u << 20)		// mit dem Linux-Kern darin
#else
#define MAX (8u << 20)		// so groß darf ein Kernel werden
#endif
#define VORRAT SD "/vorrat"		// je Fassung ein Ordner mit allen Firmware-Dateien
#define TEXTE_MAX (192u << 10)		// heute 41 KB
#define VORRAT_MAX (MAX + (1u << 20))
#define TAFFLYNS "tafflyns-"		// daneben je Release der Geräte ein Ordner „tafflyns-1.18.0“. Fassungen() zählt ihn nicht mit
#define WARAUTO VORRAT "/auto.txt"	// Der Rückweg hat „Von selbst aktualisieren“ ausgeschaltet

static const char Von[] = "update";
CAktualisierung *CAktualisierung::s_pIch = 0;
const char CAktualisierung::Texte[] = VORRAT "/aenderungen.json";
static boolean s_bProbe = FALSE;
static volatile unsigned s_nLebt;
static struct { unsigned v, mal, lief; } s_Stand;

static unsigned Version (const char *p)		// „0.2.0“ -> 0x000200, 0 = keine
{
	unsigned v = 0;
	for (unsigned i = 0; i < 3; i++)
	{
		unsigned z = 0, n = 0;
		for (; *p >= '0' && *p <= '9' && n < 3; p++, n++) z = z * 10 + *p - '0';
		if (!n || z > 255 || (i < 2 && *p++ != '.')) return 0;
		v = v << 8 | z;
	}
	return *p ? 0 : v;
}
static void VersionText (CString *pZiel, unsigned v) { pZiel->Format ("%u.%u.%u", v >> 16, v >> 8 & 255, v & 255); }

static void StandLesen (void)
{
	char t[64];
	t[DateiLesen (STAND, t, sizeof t - 1)] = 0;
	unsigned w[3] = {}, i = 0;
	for (const char *p = t; *p && i < 3; p++) if (*p >= '0' && *p <= '9') w[i] = w[i] * 10 + *p - '0'; else i++;
	s_Stand.v = w[0], s_Stand.mal = w[1], s_Stand.lief = w[2];
}
static void StandSchreiben (void)
{
	CString T;
	T.Format ("%u %u %u\n", s_Stand.v, s_Stand.mal, s_Stand.lief);
	DateiSchreiben (STAND, (const char *) T, T.GetLength ());
}

// config.txt passt in einen Block der SD-Karte und behält beim Umschalten ihre Länge. So ist sie auch nach einem Stromausfall alt oder neu, nie halb
static unsigned ConfigLesen (char *p) { const unsigned n = DateiLesen (CONFIG, p, 512); return p[n] = 0, n; }
static char *Zeile (char *p)			// zeigt auf „img“ oder „neu“
{
	static const char Such[] = "\nkernel=" KERNEL ".";
	p = strstr (p, Such);
	return p ? p + sizeof Such - 1 : 0;
}
static boolean NeuGilt (char *pConfig) { const char *z = Zeile (pConfig); return z && !strncmp (z, "neu", 3); }
static boolean Umschalten (const char *pDatei)
{
	char t[513];
	const unsigned n = ConfigLesen (t);
	const char *pWort = NeuGilt (t) ? "img" : "neu";
	if (!n || !Zeile (t)) return FALSE;
	for (char *z = t; (z = Zeile (z)); ) memcpy (z, pWort, 3);
	if (strcmp (pDatei, CONFIG)) return DateiSchreiben (pDatei, t, n);
	FIL D;
	UINT nDa = 0;
	if (f_open (&D, CONFIG, FA_WRITE | FA_OPEN_EXISTING) != FR_OK) return FALSE;
	const boolean bGut = f_write (&D, t, n, &nDa) == FR_OK && nDa == n;
	return f_close (&D) == FR_OK && bGut;
}

// Alle 5 s aus dem Zeitgeber, immer. Bleibt die Hauptschleife stehen oder das ganze Programm, startet der Wächter neu: Die Basis soll
// von selbst wiederkommen, ohne dass jemand den Stecker zieht. In der Probe wartet er kürzer, sonst dürfen lange Arbeiten zu Ende gehen
static void Waechter (TKernelTimerHandle, void *, void *)
{
#ifndef TAFFLYN_EMULATOR	// QEMU startet beim Einschalten des Wächters sofort neu
	if (CTimer::Get ()->GetUptime () - s_nLebt < (s_bProbe ? 60u : 240u))
	{
		CBcmWatchdog W;
		W.Start ();
		CTimer::Get ()->StartKernelTimer (5 * HZ, Waechter);
	}
#endif
}

void CAktualisierung::Kartentempo (void)
{
	const unsigned nStueck = 0x80000;
	FIL *f = new FIL;
	u8 *p = new u8[nStueck];
	if (f && p && f_open (f, SD "/" KERNEL ".img", FA_READ) == FR_OK)
	{
		UINT n = 0;
		unsigned nDa = 0;
		const u64 t = CTimer::GetClockTicks64 ();
		while (nDa < 4 * nStueck && f_read (f, p, nStueck, &n) == FR_OK && n) nDa += n;
		const unsigned nMs = (CTimer::GetClockTicks64 () - t) / 1000;
		f_close (f);
		if (nDa && nMs) CLogger::Get ()->Write (Von, LogNotice, "SD-Karte liest %u,%u MB je Sekunde", nDa / nMs / 1000, nDa / nMs / 100 % 10);
	}
	delete [] p;
	delete f;
}
void CAktualisierung::Anfang (void)
{
	StandLesen ();
	s_nLebt = CTimer::Get ()->GetUptime ();
	Waechter (0, 0, 0);
	if (s_Stand.v != Version (TAFFLYN_VERSION) || s_Stand.lief >= 2) return;
	FILINFO I;
	if (s_Stand.lief && f_stat (PROBE, &I) != FR_OK)
	{	// ohne Probe eingespielt und beim ersten Mal nicht durchgekommen
		CLogger::Get ()->Write (Von, LogWarning, "Diese Fassung lief hier nicht, zurueck zur alten");
		if (Umschalten (CONFIG)) reboot ();
	}
	s_bProbe = TRUE;
	s_Stand.lief = 1;
	StandSchreiben ();
	CLogger::Get ()->Write (Von, LogNotice, "TafflynOS " TAFFLYN_VERSION " laeuft zur Probe");
}
boolean CAktualisierung::Probe (void) { return s_bProbe; }
void CAktualisierung::Lebt (void) { s_nLebt = CTimer::Get ()->GetUptime (); }

CAktualisierung::CAktualisierung (CNetSubSystem *pNetz)
:	CTask (0x20000), m_Leitung (pNetz), m_Http (m_Leitung), m_p (0), m_n (0), m_bSofort (FALSE), m_bZurueck (FALSE), m_bRaeumen (FALSE), m_Lage (Wartet), m_nGeprueft (0), m_nNeueste (0), m_nMax (MAX), m_Vorrat (Fehlt), m_nVoll (0), m_nNr (0), m_nVon (0), m_bKern (FALSE), m_Badge (BadgeRuht), m_pBadge (0), m_nBadge (0), m_nBadgeMax (0), m_pBadgeFehler ("")
{
	SetName (Von);
}
void CAktualisierung::Starten (CNetSubSystem *pNetz) { if (!s_pIch) s_pIch = new CAktualisierung (pNetz); }

static const char KEIN_NETZ[] = "Ohne Internet geht es nicht: Die Firmware kommt direkt von GitHub, und das ist gerade nicht erreichbar.";
void CAktualisierung::Run (void)
{
	CScheduler *pS = CScheduler::Get ();
	CTimer *pT = CTimer::Get ();
	if (s_bProbe)
	{
		pS->Sleep (UPDATE_PROBE);
		// config.txt nennt noch die alte Fassung, tryboot.txt diese. Ohne tryboot.txt hat der Mensch gleich umgeschaltet.
		// Sind beide gleich, ging kurz nach dem Umschalten der Strom aus
		char a[513], b[513];
		ConfigLesen (a);
		b[DateiLesen (PROBE, b, 512)] = 0;
		boolean bGut = !Zeile (b) || NeuGilt (a) == NeuGilt (b) || Umschalten (CONFIG);
		if (bGut)
		{
			f_unlink (PROBE);
			f_unlink (WARAUTO);
			s_Stand.lief = 2;
			StandSchreiben ();
			s_bProbe = FALSE;
		}
		CLogger::Get ()->Write (Von, bGut ? LogNotice : LogError, bGut ? "Die neue Fassung bleibt" : "config.txt laesst sich nicht aendern");
	}
	else if (s_Stand.v > Version (TAFFLYN_VERSION))
	{
		CLogger::Get ()->Write (Von, LogWarning, s_Stand.lief ? "Die neue Fassung lief hier nicht, zurueck zur alten" : "Der Pi hat die neue Fassung nicht zur Probe gestartet");
		if (!s_Stand.lief && s_Stand.mal >= 2) m_Lage = OhneProbe, m_nNeueste = s_Stand.v;
	}
	else if (s_Stand.v && s_Stand.v < Version (TAFFLYN_VERSION) && s_Stand.lief < 2)
	{	// Der Rückweg zur Vorversion ging schief, diese Fassung läuft weiter. Gemeldet wird das nur einmal
		CLogger::Get ()->Write (Von, LogWarning, s_Stand.lief ? "Die Vorversion lief hier nicht mehr" : "Der Pi hat die Vorversion nicht zur Probe gestartet");
		const auto Alt = s_Stand;
		m_Lage = s_Stand.lief ? NichtZurueck : OhneProbe, m_nNeueste = s_Stand.v;
		s_Stand.v = Version (TAFFLYN_VERSION), s_Stand.mal = 0, s_Stand.lief = 2;
		StandSchreiben ();
		if (!Alt.lief) s_Stand = Alt;		// „Trotzdem“ braucht es noch
		FILINFO I;
		if (f_stat (WARAUTO, &I) == FR_OK) einstellung::SetzeAuto (TRUE), f_unlink (WARAUTO);
	}
	unsigned nFehl = 0, nLetzt = 0, nStunde = 0;
	u8 z;
	ZufallsBytes (&z, 1);
	unsigned nVorrat = 0, nTafflyns = 0, nArchiv = 0, nNachtrag = 0, nTexte = 0;
	boolean bNachtrag = FALSE;
	const unsigned nVersatz = z % 60;	// damit nicht alle im selben Moment fragen
	while (1)
	{
		pS->Sleep (1);
		const unsigned nUp = pT->GetUptime (), nUhr = plattform::uhrzeit (), nHer = nUp - nLetzt;
		if (m_Badge == BadgeWill || (m_Badge == BadgeSucht && nUhr))	// ein Mensch wartet darauf
		{
			const boolean bWill = m_Badge == BadgeWill;
			if (bWill) m_Badge = BadgeLaedt;
			m_pBadgeFehler = nUhr ? "Der Speicher reicht nicht." : KEIN_NETZ;
			const boolean bGut = nUhr && MitPuffer (&CAktualisierung::BadgeAuftrag);
			if (bWill) m_Badge = bGut ? BadgeDa : BadgeFehlt;
			else if (m_Badge == BadgeSucht) m_Badge = BadgeRuht;
			continue;
		}
		if (g_Zustand.bNeustart || s_bProbe || badgedienst::SpieltAuf ()) continue;	// ein Badge braucht seine Firmware ohne Unterbrechung
		if (m_bZurueck) { Zurueckgehen (); continue; }
		if (m_bRaeumen) m_bRaeumen = FALSE, Aufraeumen (FALSE);
		if (!nUhr) continue;			// ohne Uhrzeit lässt sich kein Zertifikat prüfen
		if (!bNachtrag && nUp >= nNachtrag && nUp >= 20)
		{
			nNachtrag = nUp + 300;
			bNachtrag = MitPuffer (&CAktualisierung::NachtraegeHolen);
			continue;
		}
		if (m_Vorrat != Da && nUp >= nVorrat && nUp >= UPDATE_NACH_START / 2 && (einstellung::Auto () || s_Stand.v == Version (TAFFLYN_VERSION)))
		{
			nVorrat = nUp + 900;
			m_Vorrat = Holt;
			m_Vorrat = MitPuffer (&CAktualisierung::VorratHolen) ? Da : Fehlt;
			if (m_Vorrat == Da) Aufraeumen (FALSE);	// erst jetzt: Vorher ist die neue Fassung nicht ganz da
			continue;
		}
		if (nUp >= nTexte && nUp >= UPDATE_NACH_START / 2 && einstellung::Auto () && !m_bSofort)
		{
			nTexte = nUp + (TexteHolen () ? 3600 : 900);
			continue;
		}
		// Erst TafflynOS selbst, dann die Geräte: alle sechs Stunden nachsehen, nach einem Fehler nach einer Viertelstunde
		if (m_Vorrat == Da && nUp >= nTafflyns && nUp >= UPDATE_NACH_START && einstellung::Auto () && !m_bSofort)
		{
			nTafflyns = nUp + (MitPuffer (&CAktualisierung::TafflynsHolen) ? 6 * 3600 : 900);
			continue;
		}
		if (m_Vorrat == Da && nUp >= nArchiv && nUp >= UPDATE_NACH_START && einstellung::Auto () && !m_bSofort)
		{
			nArchiv = nUp + (MitPuffer (&CAktualisierung::ArchivHolen) ? 6 * 3600 : 900);
			continue;
		}
		const unsigned nJetzt = (nUhr - nVersatz) / 3600;
		if (!m_bSofort && (nLetzt ? nJetzt == nStunde && !(nFehl == 1 && nHer >= 300) && !(nFehl == 2 && nHer >= 900) : nUp < UPDATE_NACH_START)) continue;
		if (!m_bSofort && !einstellung::Auto ()) continue;
		if (m_bSofort) nTafflyns = 0;		// wer nachsehen lässt, meint alles
		m_bSofort = FALSE;
		nLetzt = nUp;
		nStunde = nJetzt;
		if (m_Lage != OhneProbe) m_Lage = Sucht;
		const boolean bDa = Pruefen ();
		if (bDa) TexteHolen ();			// auch ohne „Von selbst“: Wer nachsieht, will wissen, was neu ist
		if (bDa) nFehl = 0, m_nGeprueft = pT->GetUptime (); else nFehl++;
		if (m_Lage == Sucht || m_Lage == Laedt) m_Lage = bDa ? Wartet : Fehler;
	}
}

boolean CAktualisierung::MitPuffer (boolean (CAktualisierung::*Arbeit) (void))
{
	m_nMax = VORRAT_MAX;
	m_p = new char[m_nMax + 1];
	const boolean bGut = m_p && (this->*Arbeit) ();
	delete [] m_p;
	m_p = 0;
	m_nMax = MAX;
	return bGut;
}

int CAktualisierung::Holen (const char *pUrl, unsigned nFrist)
{
	char *pZiel = new char[2048];
	int nStatus = 0;
	CString Url (pUrl);
	for (unsigned i = 0; i < 4; i++)
	{
		nStatus = m_Http.ruf ("GET", Url, "", 0, 0, m_p, m_nMax + 1, &m_n, nFrist, false, pZiel, 2048);
		if (nStatus < 300 || nStatus > 399) break;
		if (!strncmp (pUrl, "https://", 8))	// nur zu GitHub und seinen Dateiservern
		{
			char *h = pZiel + 8, *e = h;
			while (*e && !strchr ("/?#\\", *e)) e++;
			static const char G[] = ".githubusercontent.com";
			const unsigned l = e - h, g = sizeof G - 1;
			if (strncmp (pZiel, "https://", 8) || !((l > g && !memcmp (e - g, G, g) && !strchr (pZiel, '@')) || (l == 10 && !memcmp (h, "github.com", 10)))) { nStatus = 0; break; }
		}
		Url = pZiel;
	}
	delete [] pZiel;
	return nStatus;
}

static int Ziffer (char c) { return c >= '0' && c <= '9' ? c - '0' : c >= 'a' && c <= 'f' ? c - 'a' + 10 : -1; }
static boolean AusHex (const char *p, u8 *pZiel, unsigned n)
{
	for (unsigned i = 0; i < n; i++)
	{
		const int a = Ziffer (p[2 * i]), b = a < 0 ? -1 : Ziffer (p[2 * i + 1]);
		if (b < 0) return FALSE;
		pZiel[i] = (u8) (a << 4 | b);
	}
	return TRUE;
}
static void Summe (const void *p, size_t n, u8 *pZiel)
{
	br_sha256_context c;
	br_sha256_init (&c);
	for (size_t o = 0; o < n; o += 65536) br_sha256_update (&c, (const u8 *) p + o, n - o < 65536 ? n - o : 65536), CScheduler::Get ()->Yield ();
	br_sha256_out (&c, pZiel);
}
static boolean Echt (const u8 *pSumme, const char *pUnterschrift)
{
	static u8 q[65];
	u8 s[64];
	if (!AusHex (UPDATE_SCHLUESSEL, q, sizeof q) || !AusHex (pUnterschrift, s, sizeof s)) return FALSE;
	const br_ec_public_key k = {BR_EC_secp256r1, q, sizeof q};
	return br_ecdsa_i31_vrfy_raw (&br_ec_prime_i31, pSumme, 32, &k, s, sizeof s) == 1;
}

boolean CAktualisierung::Pruefen (void)
{
	char Kanal[256];		// die 8 MB für den Kernel erst, wenn es wirklich einen neuen gibt
	m_p = Kanal, m_nMax = sizeof Kanal - 1;
	const boolean bDa = Holen (UPDATE_KANAL, 20000) == 200 && m_n <= 40;
	m_p = 0, m_nMax = MAX;
	if (!bDa) return FALSE;
	while (m_n && (u8) Kanal[m_n - 1] <= ' ') m_n--;
	Kanal[m_n] = 0;
	const unsigned v = Version (Kanal);
	if (!v) return TRUE;
	m_nNeueste = v;
	if (v <= Version (TAFFLYN_VERSION)) return m_Lage = m_Lage == OhneProbe && s_Stand.v < v ? OhneProbe : Wartet, TRUE;
	if (v == s_Stand.v && (s_Stand.mal >= 3 || m_Lage == OhneProbe)) return m_Lage = s_Stand.lief ? Fehler : OhneProbe, TRUE;
	CString Neu;
	VersionText (&Neu, v);
	m_p = new char[MAX + 1];
	const boolean bGut = m_p && Einspielen (Neu, v);
	delete [] m_p;
	m_p = 0;
	return bGut;
}

// Nur Text für die Anzeige, darum ohne Unterschrift. Die Seite setzt ihn nie als HTML ein (neues.js)
boolean CAktualisierung::TexteHolen (void)
{
	m_p = new char[TEXTE_MAX + 1], m_nMax = TEXTE_MAX;
	boolean bGut = m_p && Holen (UPDATE_TEXTE, 20000) == 200;
	while (bGut && m_n && (u8) m_p[m_n - 1] <= ' ') m_n--;
	bGut = bGut && m_n > 2 && m_n < TEXTE_MAX && *m_p == '{' && m_p[m_n - 1] == '}';
	if (bGut)
	{
		f_mkdir (VORRAT);
		bGut = DateiSchreiben (VORRAT "/aenderungen.neu", m_p, m_n);
		if (bGut) f_unlink (Texte), bGut = f_rename (VORRAT "/aenderungen.neu", Texte) == FR_OK;
	}
	delete [] m_p;
	m_p = 0, m_nMax = MAX;
	return bGut;
}

boolean CAktualisierung::Summen (const char *pOrt, const char *pListe)
{
	CString Url;
	Url.Format ("%s/SHA256SUMS%s.sig", pOrt, pListe);
	if (Holen (Url, 20000) != 200 || m_n < 128) return FALSE;
	char *Sig = m_Sig;
	memcpy (Sig, m_p, 128);
	Sig[128] = 0;
	Url.Format ("%s/SHA256SUMS%s.txt", pOrt, pListe);
	if (Holen (Url, 20000) != 200) return FALSE;
	u8 s[32];
	Summe (m_p, m_n, s);
	if (Echt (s, Sig)) return TRUE;
	CLogger::Get ()->Write (Von, LogError, "Dem Update fehlt eine gueltige Unterschrift");
	m_Lage = Unecht;
	return FALSE;
}

boolean CAktualisierung::SummenVomVorrat (const char *pFassung)
{
	CString P (VORRAT "/");
	P.Append (pFassung), P.Append ("/pruefsummen.txt");
	m_n = DateiLesen (P, m_p, m_nMax);
	if (m_n <= 128) return FALSE;
	memcpy (m_Sig, m_p + (m_n -= 128), 128);
	m_Sig[128] = m_p[m_n] = 0;
	u8 s[32];
	Summe (m_p, m_n, s);
	return Echt (s, m_Sig);
}

// ---------------------------------------------------------------- Vorrat
static void Absteigend (unsigned *v, unsigned n) { for (unsigned i = 1; i < n; i++) for (unsigned j = i; j && v[j] > v[j - 1]; j--) { const unsigned x = v[j]; v[j] = v[j - 1], v[j - 1] = x; } }
static unsigned Fassungen (unsigned *v, unsigned nMax)	// was auf der SD-Karte liegt, neueste zuerst
{
	unsigned n = 0;
	DIR D;
	FILINFO I;
	if (f_opendir (&D, VORRAT) != FR_OK) return 0;
	while (n < nMax && f_readdir (&D, &I) == FR_OK && I.fname[0]) if (I.fattrib & AM_DIR && Version (I.fname)) v[n++] = Version (I.fname);
	f_closedir (&D);
	Absteigend (v, n);
	return n;
}
static unsigned TafflynsFassungen (unsigned *v, unsigned nMax)	// dasselbe für die Geräte
{
	unsigned n = 0;
	DIR D;
	FILINFO I;
	if (f_opendir (&D, VORRAT) != FR_OK) return 0;
	while (n < nMax && f_readdir (&D, &I) == FR_OK && I.fname[0]) if (I.fattrib & AM_DIR && !strncmp (I.fname, TAFFLYNS, sizeof TAFFLYNS - 1) && Version (I.fname + sizeof TAFFLYNS - 1)) v[n++] = Version (I.fname + sizeof TAFFLYNS - 1);
	f_closedir (&D);
	Absteigend (v, n);
	return n;
}
boolean CAktualisierung::GeraeteOrdner (CString *pOrdner, CString *pFassung)
{
	unsigned v[32];
	const unsigned n = TafflynsFassungen (v, 32);
	for (unsigned i = 0; i < n; i++)
	{
		VersionText (pFassung, v[i]);
		*pOrdner = VORRAT "/" TAFFLYNS, pOrdner->Append (*pFassung);
		CString F (*pOrdner);
		F.Append ("/fertig.txt");
		FILINFO I;
		if (f_stat (F, &I) == FR_OK) return TRUE;
	}
	return FALSE;
}
boolean CAktualisierung::ArchivDatei (const char *pName, CString *pPfad)
{
	const CString Ordner (VORRAT "/" TAFFLYN_VERSION "/");
	*pPfad = Ordner, pPfad->Append ("pruefsummen.txt");
	const unsigned nMax = 65536;
	char *p = new char[nMax + 1];
	u8 Soll[32], s[32];
	unsigned n = DateiLesen (*pPfad, p, nMax);
	boolean bGut = n > 128;
	if (bGut)
	{
		p[n] = 0;
		n -= 128;
		Summe (p, n, s);
		bGut = Echt (s, p + n);
		p[n] = 0;
		const char *z = p;
		while (bGut && z && (strlen (z) < 67 || strncmp (z + 66, pName, strlen (pName)) || (z[66 + strlen (pName)] != '\n' && z[66 + strlen (pName)]))) if ((z = strchr (z, '\n'))) z++;
		bGut = bGut && z && AusHex (z, Soll, 32);
	}
	FIL F;
	*pPfad = Ordner, pPfad->Append (pName);
	if (bGut && (bGut = f_open (&F, *pPfad, FA_READ) == FR_OK))
	{
		br_sha256_context c;
		br_sha256_init (&c);
		UINT k = 0;
		while ((bGut = f_read (&F, p, nMax, &k) == FR_OK) && k) br_sha256_update (&c, p, k), CScheduler::Get ()->Yield ();
		f_close (&F);
		br_sha256_out (&c, s);
		bGut = bGut && !memcmp (s, Soll, 32);
	}
	delete [] p;
	return bGut;
}
// Einen Ordner hat, was hier gelaufen ist. Auf einer neuen Karte kommt das Release davor dazu (ArchivHolen). Die Vorversion ist darum die höchste Nummer unter der eigenen
static unsigned Vorversion (const unsigned *v, unsigned n) { for (unsigned i = 0; i < n; i++) if (v[i] < Version (TAFFLYN_VERSION)) return v[i]; return 0; }
static boolean Platz (unsigned nMB = 60)	// genug für die Firmware einer Fassung
{
	DWORD nFrei;
	FATFS *pF;
	return f_getfree (SD, &nFrei, &pF) != FR_OK || (u64) nFrei * pF->csize * 512 >= (u64) nMB << 20;
}
static boolean Endet (const char *p, const char *e) { const unsigned n = strlen (p), l = strlen (e); return n >= l && !strcmp (p + n - l, e); }
static boolean Gewollt (const char *pName)	// alle Firmware für Brücken und Modems, dazu Tafflyns Welt und die Seite „Tafflyns“
{
	if (strlen (pName) > 100) return FALSE;
	for (const char *p = pName; *p; p++) if (!((*p >= 'a' && *p <= 'z') || (*p >= 'A' && *p <= 'Z') || (*p >= '0' && *p <= '9') || *p == '-' || *p == '_' || *p == '.')) return FALSE;
	return ((!strncmp (pName, "tafflyns-", 9) || !strncmp (pName, "tafflynmesh-", 12)) && (Endet (pName, ".bin") || Endet (pName, ".uf2") || Endet (pName, ".hex"))) || Endet (pName, "-welt.html") || Endet (pName, "-lernen.js") || Endet (pName, "-lernen.css") || Endet (pName, "-lernen.wasm") || Endet (pName, "-figuren.wasm") || Endet (pName, "-kapsel.js") || Endet (pName, "-himmel.js");
}
static boolean FuerGeraete (const char *pName)	// aus dem Release der Geräte: alles außer Funkbrücken und Modems, die kommen mit TafflynOS, und der Firmware fürs Badge (BadgeHolen)
{
	return Gewollt (pName) && !strncmp (pName, "tafflyns-", 9) && Endet (pName, ".bin") && strncmp (pName, "tafflyns-funkbruecke-", 21);
}
static boolean Knapp (const char *pName)	// ist die Karte klein oder noch nicht erweitert: Modems nur für die verbreiteten Boards
{
	static const char Modem[] = "tafflynmesh-modem-";
	static const char *const Boards[] = {"heltec-e290-v", "heltec-t190-v", "heltec-v2-v", "heltec-v3-v", "heltec-v4-v", "heltec-ct62-v"};
	if (!Gewollt (pName)) return FALSE;
	if (strncmp (pName, Modem, sizeof Modem - 1)) return TRUE;
	for (const char *b : Boards) if (!strncmp (pName + sizeof Modem - 1, b, strlen (b)) && pName[sizeof Modem - 1 + strlen (b)] <= '9') return TRUE;
	return FALSE;
}
// Alle Dateien einer Fassung von TafflynOS. m_p hält schon ihre erste Liste, geprüft
boolean CAktualisierung::FassungLaden (const char *pOrdner, const char *pOrt, boolean bAlles, unsigned *pDa)
{
	// Die Modems stehen in eigenen Listen: Basen, Funkbrücken und Modems lesen höchstens 8192 Byte
	boolean bGut = TRUE;
	static const char *const Listen[][2] = {{"", "/pruefsummen.txt"}, {"-modems", "/modemsummen.txt"}, {"-modems-usb", "/usbsummen.txt"}};
	for (const auto &L : Listen) bGut = bGut && (!*L[0] || Summen (pOrt, L[0])) && Laden (pOrdner, pOrt, bAlles ? Gewollt : Knapp, pDa, L[1]);
	return bGut;
}
boolean CAktualisierung::VorratHolen (void)
{
	static const char Fertig[] = "/fertig.txt";
	CString Ordner (VORRAT "/" TAFFLYN_VERSION), F (Ordner), Ort (UPDATE_ORT TAFFLYN_VERSION);
	F.Append (Fertig);
	FILINFO I;
	if (f_stat (F, &I) == FR_OK) return TRUE;
	f_mkdir (VORRAT);
	f_mkdir (Ordner);
	if (!Summen (Ort)) return FALSE;
	// Alles zusammen sind rund 125 MB, das meiste für die vielen Funkmodems. Auf einer noch nicht erweiterten Karte ist wenig Platz
	if (!Platz (160)) Aufraeumen (FALSE);
	const boolean bAlles = Platz (160);
	if (!Platz ()) TafflynsRaeumen (1);		// was TafflynOS selbst braucht, geht vor
	if (!Platz ()) Aufraeumen (TRUE);
	unsigned nDa = 0;
	const boolean bGut = FassungLaden (Ordner, Ort, bAlles, &nDa);
	CLogger::Get ()->Write (Von, bGut ? LogNotice : LogWarning, bGut ? "Vorrat zu dieser Fassung: %u Dateien" : "Vorrat noch nicht vollstaendig, %u Dateien da", nDa);
	if (bGut) DateiSchreiben (F, "ja\n", 3);
	return bGut;
}
// ---------------------------------------------------------------- Firmware fürs runde Badge
#define BADGE "Tafflyns-Badge-BG02-v"
char CAktualisierung::s_BadgeFassung[4] = "";

boolean CAktualisierung::BadgeZeile (char *pDatei, unsigned nMax, u8 *pSoll)
{
	const unsigned l = sizeof BADGE - 1;
	m_p[m_n] = 0;
	for (const char *z = m_p; z; z = strchr (z, '\n') ? strchr (z, '\n') + 1 : 0)
	{
		if (strnlen (z, 66 + l + 7) < 66 + l + 7 || strncmp (z + 66, BADGE, l)) continue;
		const char *f = z + 66 + l;		// 4.4.ufw
		if (f[0] < '0' || f[0] > '9' || f[1] != '.' || f[2] < '0' || f[2] > '9' || strncmp (f + 3, ".ufw", 4) || (u8) f[7] > ' ' || l + 8 > nMax || !AusHex (z, pSoll, 32)) continue;
		memcpy (pDatei, z + 66, l + 7), pDatei[l + 7] = 0;
		memcpy (s_BadgeFassung, f, 3), s_BadgeFassung[3] = 0;
		return TRUE;
	}
	return FALSE;
}
boolean CAktualisierung::BadgeAuftrag (void)
{
	const TLage Lage = m_Lage;
	const boolean bEcht = Summen (UPDATE_TAFFLYNS "/latest/download"), bUnecht = m_Lage == Unecht;
	m_Lage = Lage;					// betrifft nicht TafflynOS selbst
	char Datei[40];
	u8 Soll[32], s[32];
	if (!bEcht) return m_pBadgeFehler = bUnecht ? "Die Prüfsummen von GitHub sind nicht echt unterschrieben. Ich spiele nichts auf." : KEIN_NETZ, FALSE;
	if (!BadgeZeile (Datei, sizeof Datei, Soll)) return m_pBadgeFehler = "Im neuesten Release auf GitHub liegt keine Firmware für das Badge.", FALSE;
	if (m_Badge != BadgeLaedt) return TRUE;
	CString Url (UPDATE_TAFFLYNS "/latest/download/");
	Url.Append (Datei);
	m_n = 0;
	if (Holen (Url, 300000) != 200) return m_pBadgeFehler = "Die Firmware kam nicht vollständig an. Versuch es gleich noch einmal.", FALSE;
	Summe (m_p, m_n, s);
	if (memcmp (s, Soll, 32)) return m_pBadgeFehler = "Die Firmware ist beschädigt angekommen. Versuch es gleich noch einmal.", FALSE;
	if (m_n < 500000 || m_n > m_nBadgeMax) return m_pBadgeFehler = "Das ist keine Firmware fürs Badge.", FALSE;
	memcpy (m_pBadge, m_p, m_n), m_nBadge = m_n;
	return TRUE;
}
const char *CAktualisierung::BadgeHolen (u8 *pZiel, unsigned nMax, unsigned *pn)
{
	CAktualisierung *p = s_pIch;
	if (!p) return KEIN_NETZ;
	p->m_pBadge = pZiel, p->m_nBadgeMax = nMax, p->m_Badge = BadgeWill;
	while (p->m_Badge == BadgeWill || p->m_Badge == BadgeLaedt) CScheduler::Get ()->MsSleep (100);
	const boolean bGut = p->m_Badge == BadgeDa;
	p->m_Badge = BadgeRuht, p->m_pBadge = 0;
	*pn = bGut ? p->m_nBadge : 0;
	return bGut ? "" : p->m_pBadgeFehler;
}
int CAktualisierung::BadgeProzent (void)
{
	if (!s_pIch || (s_pIch->m_Badge != BadgeWill && s_pIch->m_Badge != BadgeLaedt)) return -1;
	const size_t nVon = s_pIch->m_Http.laenge, n = s_pIch->m_n;
	return s_pIch->m_Badge == BadgeWill || nVon < 100000 || n > nVon ? 0 : (int) ((u64) n * 100 / nVon);
}

// Beim Hersteller des Rechners, fester Stand und feste Prüfsumme. Rund 200 KB, einmal je SD-Karte
#define NACHTRAG "https://raw.githubusercontent.com/RPi-Distro/bluez-firmware/924fde7d1f0613d796e4512ac44ac33e4b91c4e3/debian/firmware/"
boolean CAktualisierung::NachtraegeHolen (void)
{
	unsigned n;
	for (const bluetoothchip::TDatei *D = bluetoothchip::Dateien (&n); n--; D++)
	{
		CString Pfad (SD "/firmware/"), Url (NACHTRAG);
		Pfad.Append (D->pName), Pfad.Append (".hcd"), Url.Append (*D->pName == 'S' ? "synaptics/" : "broadcom/"), Url.Append (D->pName), Url.Append (".hcd");
		if (!NachtragHolen (Pfad, Url, D->pSumme)) return FALSE;
	}
#ifdef TAFFLYN_H616	// WLAN und Bluetooth des Orange Pi Zero 2, 960 KB. Neue Karten haben es schon (linux/bauen.py)
	static const bluetoothchip::TDatei kFunk[] = {
		{"bt_configure_pskey.ini", "dea8104861a7ad104b3d6686e073f821cb0250b1b9d52fcc2ef7e69e8249b5dc"},	// liegen dort eins höher
		{"bt_configure_rf.ini", "4044252baefdfa0e884b61d4c42f4d07f74a8f3121ba1923e782968d013d617d"},
		{"wifi_2355b001_1ant.ini", "1f3c40ec245a8d0b99ad1c23706597d6dd5008ab80cefb7bcc1956efc4e938f7"},
		{"wcnmodem.bin", "119b87ce30875734a67462f7293fb8fe85acf3270fe8b78c978ae24be7715a80"},
	};
	f_mkdir (SD "/firmware"), f_mkdir (SD "/firmware/uwe5622");
	for (const auto &D : kFunk)
	{
		CString Pfad (SD "/firmware/uwe5622/"), Url ("https://raw.githubusercontent.com/armbian/firmware/0fd4fb898218bca0624868aedefa4c1ed87570d3/");
		if (D.pName[0] != 'b') Url.Append ("uwe5622/");
		Pfad.Append (D.pName), Url.Append (D.pName);
		if (!NachtragHolen (Pfad, Url, D.pSumme)) return FALSE;
	}
#endif
	return TRUE;
}
boolean CAktualisierung::NachtragHolen (const char *pPfad, const char *pUrl, const char *pSumme)
{
	FILINFO I;
	if (f_stat (pPfad, &I) == FR_OK) return TRUE;
	f_mkdir (SD "/firmware");
	const char *pNeu = SD "/firmware/nachtrag.neu";
	u8 Soll[32], s[32];
	if (Holen (pUrl, 60000) != 200 || !AusHex (pSumme, Soll, 32)) return FALSE;
	Summe (m_p, m_n, s);
	if (memcmp (s, Soll, 32) || !DateiSchreiben (pNeu, m_p, m_n) || f_rename (pNeu, pPfad) != FR_OK) return FALSE;
	CLogger::Get ()->Write (Von, LogNotice, "Nachtrag %s liegt bereit", pPfad);
	return TRUE;
}
// Das neueste Release der Geräte. TRUE: Es liegt ganz auf der Karte, oder dort ist kein Platz dafür
boolean CAktualisierung::TafflynsHolen (void)
{
	const TLage Lage = m_Lage;
	const boolean bEcht = Summen (UPDATE_TAFFLYNS "/latest/download");
	m_Lage = Lage;					// betrifft nicht TafflynOS selbst
	if (!bEcht) return FALSE;
	// Die Nummer steht in den Dateinamen und ist damit unterschrieben
	m_p[m_n] = 0;
	char Badge[40];
	u8 Soll[32];
	BadgeZeile (Badge, sizeof Badge, Soll);		// merkt sich nebenbei, welche Firmware es fürs Badge gibt
	char Nummer[12] = "";
	static const char Such[] = "  tafflyns-ota-v";
	if (const char *p = strstr (m_p, Such))
	{
		p += sizeof Such - 1;
		for (unsigned i = 0; i < sizeof Nummer - 1 && ((*p >= '0' && *p <= '9') || (*p == '.' && p[1] >= '0' && p[1] <= '9')); i++) Nummer[i] = *p++, Nummer[i + 1] = 0;
	}
	const unsigned nNeu = Version (Nummer);
	unsigned v[32];
	const unsigned n = TafflynsFassungen (v, 32);
	if (!nNeu || (n && v[0] > nNeu)) return TRUE;	// nie zurück zu einer älteren
	CString Ordner (VORRAT "/" TAFFLYNS), F, Ort (UPDATE_TAFFLYNS "/download/v");
	Ordner.Append (Nummer), Ort.Append (Nummer);
	F = Ordner, F.Append ("/fertig.txt");
	FILINFO I;
	if (f_stat (F, &I) == FR_OK) return TRUE;
	if (f_stat (Ordner, &I) != FR_OK)
	{	// rund 65 MB, und TafflynOS braucht seine 60 MB weiter
		for (unsigned nBleibt = 2; nBleibt-- && !Platz (140); ) TafflynsRaeumen (nBleibt);
		if (!Platz (140))
		{
			if (m_nVoll != nNeu) CLogger::Get ()->Write (Von, LogWarning, "Zu wenig Platz fuer die Firmware der Geraete");
			m_nVoll = nNeu;
			return TRUE;
		}
		f_mkdir (VORRAT);
		f_mkdir (Ordner);
	}
	unsigned nDa = 0;
	const boolean bGut = Laden (Ordner, Ort, FuerGeraete, &nDa);
	CLogger::Get ()->Write (Von, bGut ? LogNotice : LogWarning, bGut ? "Firmware der Geraete %s: %u Dateien" : "Firmware der Geraete %s noch nicht vollstaendig, %u Dateien da", Nummer, nDa);
	if (bGut) DateiSchreiben (F, "ja\n", 3), TafflynsRaeumen (2);
	return bGut;
}
// Welches Release kam vor diesem? Eine Liste dafür gibt es nicht, darum wird gefragt: erst die Nummern darunter, dann die letzte der Reihe davor.
// 0 = keins gefunden. pbNetz: FALSE, wenn GitHub nicht antwortet
unsigned CAktualisierung::Davor (unsigned v, const char *pVorn, boolean *pbNetz)
{
	*pbNetz = TRUE;
	const auto Gibt = [&] (unsigned x) -> boolean
	{
		CString N, Url (pVorn);
		VersionText (&N, x);
		Url.Append (N), Url.Append ("/SHA256SUMS.sig");
		const int s = *pbNetz ? Holen (Url, 20000) : 0;
		if (s != 200 && s != 404) *pbNetz = FALSE;
		return s == 200;
	};
	for (unsigned x = v; x & 255 && v - x < 12 && *pbNetz; ) if (Gibt (--x)) return x;
	for (unsigned x = v & ~255u, i = 0; x >> 8 & 255 && i < 4 && *pbNetz; i++)
	{
		if (!Gibt (x -= 256)) continue;
		while ((x & 255) < 60 && Gibt (x + 1)) x++;
		return *pbNetz ? x : 0;
	}
	return 0;
}
// Prüfsumme des Kernels für dieses Modell, aus der geprüften Liste in m_p
boolean CAktualisierung::KernelSumme (const char *pFassung, u8 *pSoll)
{
	CString Datei;
	Datei.Format ("TafflynOS-v%s-" KERNEL ".img", pFassung);
	const char *p = m_p, *q = 0;
	const unsigned l = Datei.GetLength ();
	m_p[m_n] = 0;
	for (; p && *p; p = strchr (p, '\n') ? strchr (p, '\n') + 1 : 0)
		if (strlen (p) >= 66 + l && !strncmp (p + 66, Datei, l) && (u8) p[66 + l] <= ' ') q = p;
	return q && AusHex (q, pSoll, 32);
}
// Auf einer neuen SD-Karte liegt nur, was seither erschienen ist. Hier kommt die Vorversion dazu, für TafflynOS samt Kernel und für die Geräte.
// Liegt schon eine da, bleibt es bei ihr. TRUE: fertig, oder es ist kein Platz
boolean CAktualisierung::ArchivHolen (void)
{
	const TLage Lage = m_Lage;
	const boolean bGut = ArchivTeil (FALSE) && ArchivTeil (TRUE);
	m_Lage = Lage;
	return bGut;
}
boolean CAktualisierung::ArchivTeil (boolean bGeraete)
{
	unsigned v[32], nVor = 0, nDa = 0;
	const unsigned n = bGeraete ? TafflynsFassungen (v, 32) : Fassungen (v, 32);
	const char *pVorn = bGeraete ? UPDATE_TAFFLYNS "/download/v" : UPDATE_ORT;
	if (!n) return TRUE;
	if (bGeraete) nVor = n > 1 ? v[1] : 0;
	else if (v[0] > Version (TAFFLYN_VERSION)) return TRUE;		// nach dem Rückweg liegt die neuere noch da
	else nVor = Vorversion (v, n);
	CString N, Ordner (VORRAT "/"), F, Ort (pVorn);
	FILINFO I;
	const auto Pfade = [&] { VersionText (&N, nVor), Ordner.Append (bGeraete ? TAFFLYNS : ""), Ordner.Append (N), Ort.Append (N), F = Ordner, F.Append ("/fertig.txt"); };
	if (nVor) Pfade ();
	const boolean bFertig = nVor && f_stat (F, &I) == FR_OK;
	// TafflynOS behält seine 60 MB, und ein neues Release soll danach noch Platz finden, ohne dass diese Fassung gleich wieder weichen muss
	if (!bFertig && !Platz (bGeraete ? 280 : 350)) return TRUE;
	if (!nVor)
	{
		boolean bNetz;
		nVor = Davor (bGeraete ? v[0] : Version (TAFFLYN_VERSION), pVorn, &bNetz);
		if (!nVor) return bNetz;
		Pfade ();
	}
	if (!bFertig)
	{
		if (!Summen (Ort)) return FALSE;
		f_mkdir (Ordner);
		const boolean bGut = bGeraete ? Laden (Ordner, Ort, FuerGeraete, &nDa) : FassungLaden (Ordner, Ort, TRUE, &nDa);
		CLogger::Get ()->Write (Von, bGut ? LogNotice : LogWarning, bGut ? "Vorversion %s%s: %u Dateien" : "Vorversion %s%s noch nicht vollstaendig, %u Dateien da", bGeraete ? "der Geraete " : "", (const char *) N, nDa);
		if (!bGut) return FALSE;
		DateiSchreiben (F, "ja\n", 3);
	}
	if (bGeraete || s_Stand.v > Version (TAFFLYN_VERSION)) return TRUE;
	// Ihr Kernel liegt nach einem Update noch neben dem laufenden. Fehlt dort einer, kommt er dazu, dann geht der Rückweg auch ohne Internet
	char t[513];
	ConfigLesen (t);
	const char *pFrei = NeuGilt (t) ? SD "/" KERNEL ".img" : SD "/" KERNEL ".neu";
	u8 Soll[32], s[32];
	CString Url;
	if (!Zeile (t) || f_stat (pFrei, &I) == FR_OK || !SummenVomVorrat (N) || !KernelSumme (N, Soll)) return TRUE;
	Url.Format ("%s/TafflynOS-v%s-" KERNEL ".img", (const char *) Ort, (const char *) N);
	if (Holen (Url, 600000) != 200) return FALSE;
	Summe (m_p, m_n, s);
	if (memcmp (s, Soll, 32)) return FALSE;
	if (!DateiSchreiben (pFrei, m_p, m_n)) return f_unlink (pFrei), FALSE;
	return TRUE;
}
// Die Firmware der Funkmodems ändert sich selten: Dieselbe Datei liegt oft schon bei einer anderen Fassung, dann muss sie nicht aus dem Netz
boolean CAktualisierung::VonFrueher (const char *pName, const char *pOrdner, const u8 *pSoll)
{
	unsigned v[32];
	const unsigned n = Fassungen (v, 32);
	for (unsigned i = 0; i < n; i++)
	{
		CString Nummer, P (VORRAT "/");
		VersionText (&Nummer, v[i]);
		P.Append (Nummer);
		if (!strcmp (P, pOrdner)) continue;
		P.Append ("/"), P.Append (pName);
		u8 s[32];
		m_n = DateiLesen (P, m_p, m_nMax);
		if (m_n) Summe (m_p, m_n, s);
		if (m_n && !memcmp (s, pSoll, 32)) return TRUE;
	}
	return FALSE;
}
// Alles aus den geprüften Prüfsummen in m_p, was gewollt ist
boolean CAktualisierung::Laden (const char *pOrdner, const char *pOrt, boolean (*Will) (const char *), unsigned *pDa, const char *pName)
{
	const unsigned nText = m_n;
	const boolean bEigen = !strcmp (pOrdner, VORRAT "/" TAFFLYN_VERSION);
	{	// Funkmodems prüfen die Unterschrift noch einmal selbst
		CString P (pOrdner);
		P.Append (pName);
		m_p[m_n] = 0;
		memcpy (m_p + m_n, m_Sig, 128);
		DateiSchreiben (P, m_p, m_n + 128);
	}
	char *pText = new char[nText + 1];
	memcpy (pText, m_p, nText);
	pText[nText] = 0;
	boolean bGut = TRUE;
	m_nNr = m_nVon = 0;		// für die Anzeige
	m_Ordner = pOrdner + sizeof VORRAT;
	for (char *z = pText; *z; )
	{
		char *e = strchr (z, '\n'), *pNaechste = e ? e + 1 : z + strlen (z);
		if (e) *e = 0;
		m_nVon += strlen (z) >= 67 && Will (z + 66);
		if (e) *e = '\n';
		z = pNaechste;
	}
	for (char *z = pText, *pNaechste; bGut && *z; z = pNaechste)
	{
		pNaechste = strchr (z, '\n');
		if (pNaechste) *pNaechste++ = 0; else pNaechste = z + strlen (z);
		u8 Soll[32], s[32];
		if (m_bZurueck || m_Badge == BadgeWill || ((Will != Gewollt || !bEigen) && m_bSofort)) { bGut = FALSE; break; }	// der Mensch wartet
		if (strlen (z) < 67 || !AusHex (z, Soll, 32) || !Will (z + 66)) continue;
		m_nNr++;
		CString Pfad (pOrdner), Url (pOrt);
		Pfad.Append ("/"), Pfad.Append (z + 66), Url.Append ("/"), Url.Append (z + 66);
		m_n = DateiLesen (Pfad, m_p, m_nMax);
		if (m_n) Summe (m_p, m_n, s);
		if (!m_n || memcmp (s, Soll, 32))
		{
			bGut = !strncmp (z + 66, "tafflynmesh-", 12) && VonFrueher (z + 66, pOrdner, Soll);
			if (!bGut) bGut = Holen (Url, 900000) == 200;
			if (bGut) Summe (m_p, m_n, s), bGut = !memcmp (s, Soll, 32) && DateiSchreiben (Pfad, m_p, m_n);
		}
		static const char *const Welt[] = {"welt.html", "himmel.js", "figuren.wasm", "kapsel.js", "lernen.js", "lernen.css", "lernen.wasm"};
		for (const char *w : Welt)
		{
			CString Ende ("-"), Ziel (SD "/wesen/");
			Ende.Append (w), Ziel.Append (w);
			if (bGut && bEigen && Endet (z + 66, Ende)) f_mkdir (SD "/wesen"), bGut = DateiSchreiben (Ziel, m_p, m_n);
		}
		if (bGut) ++*pDa;
	}
	m_nVon = 0;
	delete [] pText;
	return bGut;
}
static void OrdnerLoeschen (const char *pOrdner, const char *pBleibt = 0)	// nur Dateien darin, keine Unterordner. Bleibt eine Datei, bleibt der Ordner
{
	DIR D;
	FILINFO I;
	if (f_opendir (&D, pOrdner) != FR_OK) return;
	while (f_readdir (&D, &I) == FR_OK && I.fname[0]) if (!(I.fattrib & AM_DIR) && (!pBleibt || strcmp (I.fname, pBleibt))) { CString P (pOrdner); P.Append ("/"), P.Append (I.fname); f_unlink (P); }
	f_closedir (&D);
	if (!pBleibt) f_unlink (pOrdner);
}
// Von den Geräten bleiben ebenso zwei: das neueste Release und das davor. Wird der Platz gebraucht, weniger
void CAktualisierung::TafflynsRaeumen (unsigned nBleibt)
{
	unsigned v[32];
	const unsigned n = TafflynsFassungen (v, 32);
	for (unsigned i = nBleibt; i < n; i++)
	{
		CString N, P (VORRAT "/" TAFFLYNS);
		VersionText (&N, v[i]);
		P.Append (N);
		OrdnerLoeschen (P);
	}
}
void CAktualisierung::Aufraeumen (boolean bEng)
{
	unsigned v[32], nWeg = 0;
	const unsigned n = Fassungen (v, 32), nIch = Version (TAFFLYN_VERSION);
	unsigned nBleibt = Vorversion (v, n);
	if (!nBleibt) for (unsigned i = 0; i < n; i++) if (v[i] > nIch) nBleibt = v[i];	// nach dem Rückweg: die, von der wir kommen
	for (unsigned i = 0; i < n; i++)
	{
		if (v[i] == nIch || (v[i] == nBleibt && !bEng)) continue;
		CString N, P (VORRAT "/");
		VersionText (&N, v[i]);
		P.Append (N);
		OrdnerLoeschen (P, v[i] == nBleibt ? "pruefsummen.txt" : 0);
		nWeg++;
	}
	f_unlink (VORRAT "/aufgeraeumt.txt");
	if (nWeg) CLogger::Get ()->Write (Von, LogNotice, "Vorrat aufgeraeumt, %u alte Fassungen", nWeg);
}

static unsigned KernelKB (unsigned v)	// 0 = liegt nicht da. Der andere Platz hält die Vorversion, solange nichts Neueres eingespielt ist
{
	const unsigned nIch = Version (TAFFLYN_VERSION);
	char t[513];
	FILINFO I;
	ConfigLesen (t);
	if (!Zeile (t) || s_Stand.v > nIch || v > nIch) return 0;
	return f_stat (NeuGilt (t) == (v == nIch) ? SD "/" KERNEL ".neu" : SD "/" KERNEL ".img", &I) == FR_OK ? (I.fsize + 512) / 1024 : 0;
}
static void OrdnerJson (CString *pZiel, const unsigned *v, unsigned n, const char *pVorn)
{
	DIR D;
	FILINFO I;
	pZiel->Append ("[");
	for (unsigned i = 0; i < n; i++)
	{
		CString N, P (VORRAT "/"), T;
		VersionText (&N, v[i]);
		P.Append (pVorn), P.Append (N);
		T.Format ("%s{\"version\":\"%s\",\"kern\":%u,\"dateien\":[", i ? "," : "", (const char *) N, *pVorn ? 0 : KernelKB (v[i]));
		pZiel->Append (T);
		boolean bErste = TRUE;
		if (f_opendir (&D, P) == FR_OK)
		{
			while (f_readdir (&D, &I) == FR_OK && I.fname[0]) if (Gewollt (I.fname) || FuerGeraete (I.fname))
			{
				T.Format ("%s[\"%s\",%u]", bErste ? "" : ",", I.fname, (unsigned) (I.fsize / 1024));
				pZiel->Append (T);
				bErste = FALSE;
			}
			f_closedir (&D);
		}
		P.Append ("/fertig.txt");
		pZiel->Append (f_stat (P, &I) == FR_OK ? "],\"fertig\":true}" : "],\"fertig\":false}");
	}
	pZiel->Append ("]");
}
void CAktualisierung::VorratJson (CString *pZiel)
{
	unsigned v[32];
	OrdnerJson (pZiel, v, Fassungen (v, 32), "");
	pZiel->Append (",\"geraetevorrat\":");
	OrdnerJson (pZiel, v, TafflynsFassungen (v, 32), TAFFLYNS);
}

boolean CAktualisierung::Einspielen (const char *pNeu, unsigned nVersion, boolean bZurueck)
{
	m_Lage = Laedt;
	CLogger::Get ()->Write (Von, LogNotice, bZurueck ? "Zurueck zur Vorversion %s" : "Neue Fassung %s, ich lade sie", pNeu);
	CString Ort (UPDATE_ORT), Url;
	Ort.Append (pNeu);
	u8 s[32], Soll[32];
	if (!(bZurueck && SummenVomVorrat (pNeu)) && !Summen (Ort)) return m_Lage == Unecht;
	if (!KernelSumme (pNeu, Soll)) return m_Lage = Wartet, TRUE;		// für dieses Modell ist nichts dabei
	char t[513];
	ConfigLesen (t);
	if (!Zeile (t)) return CLogger::Get ()->Write (Von, LogError, "config.txt ist zu alt, bitte einmal die SD-Karte neu schreiben"), m_Lage = Fehler, TRUE;
	const char *pFrei = NeuGilt (t) ? SD "/" KERNEL ".img" : SD "/" KERNEL ".neu";
	// Nach einem Wechsel liegt die andere Fassung meist noch daneben
	m_n = DateiLesen (pFrei, m_p, m_nMax);
	if (m_n) Summe (m_p, m_n, s);
	const boolean bDa = m_n && !memcmp (s, Soll, 32);
	if (!bDa)
	{
		Url.Format ("%s/TafflynOS-v%s-" KERNEL ".img", (const char *) Ort, pNeu);
		m_bKern = TRUE;
		const int nStatus = Holen (Url, 600000);
		m_bKern = FALSE;
		if (nStatus != 200) return FALSE;
		Summe (m_p, m_n, s);
		if (m_n < 100000 || memcmp (s, Soll, 32)) return CLogger::Get ()->Write (Von, LogError, "Die Pruefsumme stimmt nicht"), FALSE;
	}
	FIL D;
	UINT n = 0;
	f_unlink (PROBE);
	boolean bGut = TRUE;
	if (!bDa && f_open (&D, pFrei, FA_WRITE | FA_CREATE_ALWAYS) != FR_OK) return FALSE;
	for (size_t o = 0; !bDa && bGut && o < m_n; o += n)
	{
		const UINT m = m_n - o < 262144 ? m_n - o : 262144;
		bGut = f_write (&D, m_p + o, m, &n) == FR_OK && n == m;
		CScheduler::Get ()->Yield ();
	}
	if (!bDa) bGut = f_close (&D) == FR_OK && bGut;
	// Zurücklesen: Alte SD-Karten nehmen manchmal alles an und behalten es nicht
	const size_t nSoll = m_n;
	memset (m_p, 0, nSoll);
	if (!bDa && bGut && (bGut = f_open (&D, pFrei, FA_READ) == FR_OK))
	{
		for (size_t o = 0; bGut && o < nSoll; o += n) bGut = f_read (&D, m_p + o, nSoll - o < 262144 ? nSoll - o : 262144, &n) == FR_OK && n, CScheduler::Get ()->Yield ();
		f_close (&D);
		Summe (m_p, nSoll, s);
		bGut = bGut && !memcmp (s, Soll, 32);
	}
	if (!bGut || !Umschalten (PROBE)) return CLogger::Get ()->Write (Von, LogError, "Die SD-Karte nimmt die neue Fassung nicht an"), FALSE;
	s_Stand.mal = s_Stand.v == nVersion ? s_Stand.mal + 1 : 1;
	s_Stand.v = nVersion;
	s_Stand.lief = 0;
	StandSchreiben ();
	m_Lage = Neustart;
	CLogger::Get ()->Write (Von, LogNotice, "Bereit, Neustart zur Probe");
	// Einmal tryboot.txt lesen, dann wieder config.txt
	CBcmPropertyTags Tags;
	TPropertyTagSimple Flagge;
	Flagge.nValue = 1;
	Tags.GetTag (0x00038064, &Flagge, sizeof Flagge, 4);
	TPropertyTagSimple Bescheid;
	Bescheid.nValue = 0;
	Tags.GetTag (0x00030048, &Bescheid, sizeof Bescheid, 0);
	g_Zustand.bNeustart = TRUE;
	return TRUE;
}

int CAktualisierung::Prozent (void) const
{
	const size_t nVon = m_Http.laenge, n = m_n;
	return m_Lage != Laedt || !m_bKern || !nVon || n > nVon ? -1 : (int) ((u64) n * 100 / nVon);
}
const char *CAktualisierung::Neueste (CString *pText) const { if (m_nNeueste > Version (TAFFLYN_VERSION)) VersionText (pText, m_nNeueste); else *pText = ""; return *pText; }

const char *CAktualisierung::Trotzdem (void)
{
	if (m_Lage != OhneProbe) return "Das geht gerade nicht.";
	if (s_Stand.v < Version (TAFFLYN_VERSION) && *einstellung::SetzeAuto (FALSE)) return "Die SD-Karte nimmt nichts an.";
	f_unlink (PROBE);
	s_Stand.lief = 0;
	s_Stand.mal = 3;
	StandSchreiben ();
	if (!Umschalten (CONFIG)) return "Die SD-Karte nimmt nichts an.";
	m_Lage = Neustart;
	g_Zustand.bNeustart = TRUE;
	return "";
}

const char *CAktualisierung::Zurueck (void)
{
	if (s_bProbe) return "Diese Fassung läuft noch zur Probe. Versuch es in ein paar Minuten noch einmal.";
	if (m_bZurueck || Beschaeftigt () || m_Lage == Sucht || (CSpeicher::Get () && CSpeicher::Get ()->Laeuft ())) return "Gerade ist die Basis beschäftigt. Versuch es in ein paar Minuten noch einmal.";
	unsigned v[32];
	if (!Vorversion (v, Fassungen (v, 32))) return "Auf der SD-Karte liegt keine Vorversion.";
	m_bZurueck = TRUE;
	return "";
}

void CAktualisierung::Zurueckgehen (void)
{
	unsigned v[32];
	const unsigned nVor = Vorversion (v, Fassungen (v, 32));
	const boolean bAuto = einstellung::Auto ();
	CString N, P (VORRAT "/");
	VersionText (&N, nVor);
	datenbank::Sichern ();
	// Sonst holt sich die Vorversion zur nächsten vollen Stunde wieder diese Fassung
	boolean bGut = nVor && (!bAuto || (DateiSchreiben (WARAUTO, "ja\n", 3) && !*einstellung::SetzeAuto (FALSE)));
	if (bGut)
	{
		m_p = new char[MAX + 1];
		bGut = m_p && Einspielen (N, nVor, TRUE) && m_Lage == Neustart;
		delete [] m_p;
		m_p = 0;
	}
	if (bGut)
	{	// Beide sollen beim nächsten Start ihre eigene Welt nach wesen/ legen, das tun sie nur ohne fertig.txt
		P.Append (N), P.Append ("/fertig.txt");
		f_unlink (P);
		f_unlink (VORRAT "/" TAFFLYN_VERSION "/fertig.txt");
		return;
	}
	if (bAuto) einstellung::SetzeAuto (TRUE), f_unlink (WARAUTO);
	m_Lage = NichtZurueck, m_nNeueste = nVor, m_bZurueck = FALSE;
}

void CAktualisierung::Json (CString *pZiel)
{
	CString N;
	VersionText (&N, m_nNeueste);
	const unsigned t = CTimer::Get ()->GetUptime ();
	CString T;
	unsigned v[32];
	CString V;
	const unsigned nVor = Vorversion (v, Fassungen (v, 32));
	if (nVor) VersionText (&V, nVor);
	T.Format (",\"update\":{\"lage\":%u,\"zurueck\":\"%s\",\"geht\":%s,\"probe\":%s,\"neueste\":\"%s\",\"vor\":%d,\"uhr\":%d,\"vorrat\":%u,\"prozent\":%d,\"archiv\":{\"was\":\"%s\",\"nr\":%u,\"von\":%u}}", (unsigned) m_Lage, nVor ? (const char *) V : "", m_bZurueck ? "true" : "false", s_bProbe ? "true" : "false", m_nNeueste ? (const char *) N : "",
		  m_nGeprueft ? (int) (t - m_nGeprueft) : -1, CZeitDienst::Gestellt () ? (int) (t - CZeitDienst::Gestellt ()) : -1, (unsigned) m_Vorrat, Prozent (), m_nVon ? (const char *) m_Ordner : "", m_nVon ? m_nNr : 0, m_nVon);
	pZiel->Append (T);
}

// ---------------------------------------------------------------- Uhr
unsigned CZeitDienst::s_nGestellt = 0;
volatile boolean CZeitDienst::s_bSofort = FALSE;
void CZeitDienst::Run (void)
{
	unsigned nFehl = 0;
	while (1)
	{
		CIPAddress IP;
		CDNSClient D (m_pNetz);
		CNTPClient N (m_pNetz);
		const unsigned nZeit = D.Resolve (einstellung::Zeitserver (), &IP) ? N.GetTime (IP) : 0;
		const boolean bGut = nZeit && CTimer::Get ()->SetTime (nZeit, FALSE);
		if (bGut) s_nGestellt = CTimer::Get ()->GetUptime (), nFehl = 0; else nFehl++;
		CLogger::Get ()->Write ("uhr", bGut ? LogNotice : LogWarning, bGut ? "Uhr gestellt, wieder in zwoelf Stunden" : "Der Zeitserver antwortet nicht");
		s_bSofort = FALSE;
		for (unsigned i = bGut ? 12 * 3600 : nFehl < 5 ? 60 : 300; i && !s_bSofort; i--) CScheduler::Get ()->Sleep (1);
	}
}
