// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
#include "kabeldienst.h"
#include "aktualisieren.h"
#include "bruecke.h"
#include "kabelleitung.h"
#include "kernel.h"
#include "romlader.h"
#include "zustand.h"
#include "tafflyn/funkkabel.hpp"
#include <circle/logger.h>
#include <circle/sched/mutex.h>
#include <circle/sched/scheduler.h>
#include <circle/sched/task.h>
#include <circle/timer.h>
#include <circle/util.h>
#include <fatfs/ff.h>

namespace k = tafflyn::kabel;
namespace d = tafflyn::draht;
static const char Von[] = "kabel";

namespace kabeldienst
{
#define MERK "SD:/c6-kabel.txt"			// „<Kennung> <1 = verbindet sich von selbst>“: Hier hing schon einmal eine
#define ARCHIV "SD:/vorrat/"
#define QUELLE "https://github.com/dhartmann1979/Tafflyns/"
// Diese Zahlen kennt seite.html (KABEL)
enum TLage { Nichts, Sucht, Verbunden, Stumm, Rettet, Gerettet, RettenGingNicht };

static const u8 kAdresse[4] = {127, 0, 0, 2};	// aus dem Netz kann davon nichts kommen, bruecke.cpp verwirft es
static const CIPAddress s_Adresse (kAdresse);
static CMutex *s_pSenden;
static volatile boolean s_bDa, s_bSuchen, s_bRetten, s_bGesperrt;
static boolean s_bBekannt, s_bVonSelbst = TRUE;
static char s_Kennung[13];
static TLage s_Lage;
static unsigned s_nBaud, s_nProzent, s_nVerbunden, s_nKaputt;
static const char *s_pText = "";

boolean Istes (const CIPAddress &r) { return r.IsSet () && r == kAdresse; }
const CIPAddress &Adresse (void) { return s_Adresse; }
boolean Da (void) { return s_bDa; }
void Suchen (void) { s_bSuchen = TRUE; }
boolean VonSelbst (void) { return s_bVonSelbst; }

void Senden (const u8 *p, unsigned n)
{
	if (!kabelleitung::Offen () || s_bGesperrt || n > k::kPaketMax) return;
	s_pSenden->Acquire ();				// Schreibe() lässt andere dran, ein Rahmen muss trotzdem am Stück hinaus
	static u8 z[k::kRahmenMax];
	if (!s_bGesperrt) kabelleitung::Schreibe (z, k::rahme (z, p, n));
	s_pSenden->Release ();
}

void Merke (const u8 *pKennung, boolean bVonSelbst)
{
	char h[13] = "";
	if (pKennung) for (unsigned i = 0; i < 6; i++) h[2 * i] = "0123456789abcdef"[pKennung[i] >> 4], h[2 * i + 1] = "0123456789abcdef"[pKennung[i] & 15], h[2 * i + 2] = 0;
	else strcpy (h, s_Kennung);
	if (s_bBekannt && !strcmp (h, s_Kennung) && bVonSelbst == s_bVonSelbst) return;
	strcpy (s_Kennung, h);
	s_bBekannt = TRUE, s_bVonSelbst = bVonSelbst;
	CString T;
	T.Format ("%s %u\n", h[0] ? h : "-", bVonSelbst ? 1 : 0);
	DateiSchreiben (MERK, (const char *) T, T.GetLength ());
}

// ---------------------------------------------------------------- Dateien. Die Brücke fragt nach denselben Adressen wie im Internet und prüft die Unterschrift wie dort selbst
static boolean Fertig (const char *pFassung)
{
	CString P (ARCHIV);
	P.Append (pFassung), P.Append ("/fertig.txt");
	FILINFO I;
	return f_stat (P, &I) == FR_OK;
}
static boolean Name (const char *p)
{
	if (!*p || strlen (p) > 100 || strstr (p, "..")) return FALSE;
	for (; *p; p++) if (!((*p >= 'a' && *p <= 'z') || (*p >= 'A' && *p <= 'Z') || (*p >= '0' && *p <= '9') || *p == '-' || *p == '_' || *p == '.')) return FALSE;
	return TRUE;
}
static struct TOffen { char Url[401]; FIL F; boolean bOffen; u32 nAb, nLang; CString Text; unsigned nStatus; unsigned nUm; u8 *pPuffer; u32 nPufferAb; unsigned nPuffer; } s_O;
enum { PUFFER = 16384 };
static void Schliesse (void)
{
	if (s_O.bOffen) f_close (&s_O.F);
	delete [] s_O.pPuffer;
	s_O.pPuffer = 0, s_O.bOffen = FALSE, s_O.Url[0] = 0, s_O.nPuffer = 0;
}
static void Oeffne (const char *pUrl)
{
	Schliesse ();
	strcpy (s_O.Url, pUrl);
	s_O.nStatus = 404, s_O.nAb = s_O.nLang = 0, s_O.Text = "";
	const auto Sag = [] (unsigned nStatus) { s_O.nStatus = nStatus, s_O.nLang = s_O.Text.GetLength (); };
	if (strncmp (pUrl, QUELLE, sizeof QUELLE - 1)) return;
	const char *p = pUrl + sizeof QUELLE - 1;
	if (!strcmp (p, "raw/main/tafflynos-kanal2.txt")) { if (Fertig (TAFFLYN_VERSION)) s_O.Text = TAFFLYN_VERSION, Sag (200); return; }
	if (!strcmp (p, "releases/latest"))
	{
		CString Ordner, Fassung;
		if (CAktualisierung::GeraeteOrdner (&Ordner, &Fassung)) s_O.Text = QUELLE "releases/tag/v", s_O.Text.Append (Fassung), Sag (302);
		return;
	}
	static const char Laden[] = "releases/download/", Eigen[] = "tafflynos-v";
	if (strncmp (p, Laden, sizeof Laden - 1)) return;
	p += sizeof Laden - 1;
	CString Ordner;
	if (!strncmp (p, Eigen, sizeof Eigen - 1)) p += sizeof Eigen - 1;
	else if (*p == 'v') Ordner = "tafflyns-", p++;
	else return;
	const char *q = strchr (p, '/');
	if (!q || q - p > 11) return;
	char v[12];
	memcpy (v, p, q - p), v[q - p] = 0;
	for (const char *z = v; *z; z++) if (!((*z >= '0' && *z <= '9') || *z == '.')) return;
	q++;
	Ordner.Append (v);
	if (!v[0] || strstr (v, "..") || !Name (q) || !Fertig (Ordner)) return;
	CString P (ARCHIV);
	P.Append (Ordner), P.Append ("/");
	const boolean bListe = !strcmp (q, "SHA256SUMS.txt"), bSig = !strcmp (q, "SHA256SUMS.sig");
	P.Append (bListe || bSig ? "pruefsummen.txt" : q);
	if (f_open (&s_O.F, P, FA_READ) != FR_OK) return;
	s_O.bOffen = TRUE;
	const u32 n = f_size (&s_O.F);
	if (bListe || bSig)			// Die Unterschrift hängt hinten an der Liste (aktualisieren.cpp)
	{
		if (n <= 128) return;
		s_O.nAb = bSig ? n - 128 : 0, s_O.nLang = bSig ? 128 : n - 128;
	}
	else s_O.nLang = n;
	s_O.nStatus = 200;
	s_O.pPuffer = new u8[PUFFER];
}
unsigned Datei (const u8 *p, unsigned n, u8 *pZiel)
{
	static boolean bDran;			// Die Karte lässt andere Aufgaben dran
	if (n < 9 || n - 8 > 400 || bDran) return 0;
	bDran = TRUE;
	char Url[401];
	memcpy (Url, p + 8, n - 8), Url[n - 8] = 0;
	d::DateiStueck S;
	S.nr = p[0] | p[1] << 8;
	S.stelle = (u32) p[2] | (u32) p[3] << 8 | (u32) p[4] << 16 | (u32) p[5] << 24;
	unsigned nWill = p[6] | p[7] << 8;
	if (nWill > d::kDateiStueck) nWill = d::kDateiStueck;
	if (strcmp (Url, s_O.Url) || !s_O.nStatus) Oeffne (Url);
	s_O.nUm = CTimer::Get ()->GetUptime ();
	S.status = s_O.nStatus, S.gesamt = s_O.nLang;
	u8 *z = pZiel + d::kDateiKopf;
	S.daten = z, S.n = S.stelle < s_O.nLang ? s_O.nLang - S.stelle : 0;
	if (S.n > nWill) S.n = nWill;
	if (!s_O.bOffen) memcpy (z, (const char *) s_O.Text + S.stelle * (S.n > 0), S.n);
	else for (unsigned nDa = 0; nDa < S.n;)
	{
		const u32 nWo = s_O.nAb + S.stelle + nDa;
		if (nWo < s_O.nPufferAb || nWo >= s_O.nPufferAb + s_O.nPuffer)
		{
			UINT nIst = 0;
			s_O.nPufferAb = nWo & ~511u, s_O.nPuffer = 0;	// ganze Sektoren am Stück, das geht auf der Karte am schnellsten
			if (f_lseek (&s_O.F, s_O.nPufferAb) != FR_OK || f_read (&s_O.F, s_O.pPuffer, PUFFER, &nIst) != FR_OK || s_O.nPufferAb + nIst <= nWo) { Schliesse (); bDran = FALSE; return 0; }
			s_O.nPuffer = nIst;
		}
		unsigned l = s_O.nPufferAb + s_O.nPuffer - nWo;
		if (l > S.n - nDa) l = S.n - nDa;
		memcpy (z + nDa, s_O.pPuffer + (nWo - s_O.nPufferAb), l);
		nDa += l;
	}
	d::dateiKopf (pZiel, S);
	bDran = FALSE;
	return d::kDateiKopf + S.n;
}

// ---------------------------------------------------------------- Retten
struct TWeg : romlader::Weg
{
	void Schreibe (const uint8_t *p, unsigned n) override { kabelleitung::Schreibe (p, n); }
	unsigned Lies (uint8_t *p, unsigned nMax) override { return kabelleitung::Lies (p, nMax); }
	void Pause (unsigned nMs) override { CScheduler::Get ()->MsSleep (nMs); }
	uint32_t Ms (void) override { return CTimer::GetClockTicks64 () / 1000; }
	void Tempo (unsigned nBaud) override { kabelleitung::Tempo (nBaud); }
};
struct TBild : romlader::Quelle
{
	FIL F;
	bool Lies (uint32_t nAb, uint8_t *p, unsigned n) override
	{
		UINT nIst = 0;
		return (f_tell (&F) == nAb || f_lseek (&F, nAb) == FR_OK) && f_read (&F, p, n, &nIst) == FR_OK && nIst == n;
	}
	void Fortschritt (unsigned n) override { s_nProzent = n; }
};
static void NeuStarten (boolean bLader)
{
	kabelleitung::Halte (TRUE, bLader);
	CScheduler::Get ()->MsSleep (100);
	kabelleitung::Halte (FALSE, bLader);
	CScheduler::Get ()->MsSleep (bLader ? 200 : 20);
	kabelleitung::Halte (FALSE, FALSE);
}
static boolean RettenJetzt (void)
{
	static TWeg W;
	static TBild B;
	CString Pfad;
	s_Lage = Rettet, s_nProzent = 0, s_pText = "";
	if (!CAktualisierung::ArchivDatei ("tafflyns-funkbruecke-bruecke-c6-rund-v" TAFFLYN_VERSION ".bin", &Pfad) || f_open (&B.F, Pfad, FA_READ) != FR_OK)
	{
		s_Lage = RettenGingNicht, s_pText = "Ihre Firmware liegt noch nicht auf der SD-Karte. Ich lade sie von selbst, sobald ich im Internet bin.";
		return FALSE;
	}
	CLogger::Get ()->Write (Von, LogNotice, "Spiele die Firmware der Funkbruecke neu auf");
	romlader::Ergebnis E = romlader::KeinLader;
	// Beim zweiten Mal langsam: Vielleicht ist das Kabel lang
	for (unsigned i = 0; i < 2 && E != romlader::Gut && E != romlader::FalscherChip; i++)
	{
		kabelleitung::Tempo (115200);
		NeuStarten (TRUE);
		kabelleitung::Leer ();
		E = romlader::Retten (W, B, f_size (&B.F), i ? 115200 : 460800);
	}
	f_close (&B.F);
	NeuStarten (FALSE);
	CLogger::Get ()->Write (Von, E == romlader::Gut ? LogNotice : LogError, "Funkbruecke gerettet: %s", E == romlader::Gut ? "ja" : E == romlader::KeinLader ? "nein, ihr Lader antwortet nicht" : E == romlader::FalscherChip ? "nein, das ist kein ESP32-C6" : "nein, das Schreiben ging nicht");
	s_Lage = E == romlader::Gut ? Gerettet : RettenGingNicht;
	s_pText = E == romlader::Gut ? "" : E == romlader::KeinLader ? "Sie antwortet nicht. Sieh bitte nach den Leitungen an RESET, BOOT, RXD und TXD." : E == romlader::FalscherChip ? "Am Kabel hängt kein ESP32-C6." : "Das Aufspielen brach ab. Vielleicht wackelt eine Leitung.";
	return E == romlader::Gut;
}
const char *Retten (void)
{
	if (!kabelleitung::Da ()) return "Dieser Rechner kann das nicht.";
	if (s_bDa) return "Die Funkbrücke antwortet doch.";
	if (s_Lage == Rettet) return "";
	s_bRetten = TRUE;
	return "";
}

// ---------------------------------------------------------------- Die Leitung
class CKabel : public CTask
{
public:
	CKabel (void) { SetName ("kabel"); }
	void Run (void) override;
private:
	void Halten (void);
	unsigned Hoere (void);			// gute Pakete
	void Rufe (void);
	void Warte (unsigned nSekunden) { for (unsigned i = 0; i < nSekunden * 5 && !s_bRetten && !s_bSuchen; i++) CScheduler::Get ()->MsSleep (200); }
	k::Leser m_Leser;
	unsigned m_nStufe = 0;
};
static u32 Ms (void) { return CTimer::GetClockTicks64 () / 1000; }

void CKabel::Rufe (void) { if (CBruecke::Get ()) CBruecke::Get ()->Suche (Adresse ()); }
unsigned CKabel::Hoere (void)
{
	static u8 p[1024];
	unsigned nGut = 0;
	for (unsigned n; (n = kabelleitung::Lies (p, sizeof p));)
		for (unsigned i = 0; i < n; i++)
			if (m_Leser.nimm (p[i]) && CBruecke::Get () && CBruecke::Get ()->Empfangen (m_Leser.daten (), m_Leser.n (), Adresse ())) nGut++;
	return nGut;
}
void CKabel::Halten (void)			// solange jemand antwortet
{
	s_bDa = TRUE, s_Lage = Verbunden, s_nVerbunden = CTimer::Get ()->GetUptime ();
	CLogger::Get ()->Write (Von, LogNotice, "Funkbruecke am Kabel, %u Baud", s_nBaud);
	u32 nGehoert = Ms (), nGerufen = 0, nFenster = Ms (), nBytes = 0;
	unsigned nKaputt = m_Leser.kaputt ();
	while (Ms () - nGehoert < k::kStilleMs)
	{
		if (Hoere ()) nGehoert = nBytes = Ms ();
		if (Ms () - nGerufen >= 1000) nGerufen = Ms (), Rufe ();
		if (Ms () - nFenster >= 10000)
		{
			const unsigned n = m_Leser.kaputt () - nKaputt;
			s_nKaputt += n, nKaputt += n, nFenster = Ms ();
			if (n > 3 && m_nStufe + 1 < k::kTempi) { m_nStufe++; CLogger::Get ()->Write (Von, LogWarning, "%u Rahmen kaputt, es geht langsamer weiter", n); break; }
		}
		if (s_O.Url[0] && CTimer::Get ()->GetUptime () - s_O.nUm > 20) Schliesse ();
		CScheduler::Get ()->MsSleep (Ms () - nBytes < 100 ? 2 : 10);	// im Fach ist Platz für 55 ms
	}
	s_bDa = FALSE, s_Lage = Sucht;
	Schliesse ();
	CLogger::Get ()->Write (Von, LogNotice, "Am Kabel ist es still");
}
void CKabel::Run (void)
{
	{
		char t[32];
		const unsigned n = DateiLesen (MERK, t, sizeof t - 1);
		t[n] = 0;
		if (n >= 3) { char *q = strchr (t, ' '); s_bBekannt = TRUE; if (q) s_bVonSelbst = q[1] != '0', *q = 0; if (strlen (t) == 12) strcpy (s_Kennung, t); }
	}
	unsigned nPause = 120, nStumm = 0, nNeustarts = 0;	// nStumm: seit wann, Sekunden seit dem Start
	boolean bWar = FALSE;			// eben noch verbunden: Sie braucht einen Moment, bis sie wieder sucht
	while (1)
	{
		s_bSuchen = FALSE;
		if (s_bRetten)
		{
			s_bRetten = FALSE;
			if (kabelleitung::Oeffnen ()) { bWar = RettenJetzt (); m_nStufe = 0; if (!bWar) { if (!s_bBekannt) kabelleitung::Schliessen (); Warte (60); } }
			nStumm = nNeustarts = 0;
			continue;
		}
		if (!kabelleitung::Offen ())
		{
			if (!kabelleitung::Angesteckt ()) { s_Lage = Nichts; nStumm = 0; Warte (s_bBekannt ? 5 : 30); continue; }
			if (!kabelleitung::Oeffnen ()) return;
			m_nStufe = 0;
		}
		if (s_Lage != Gerettet) s_Lage = Sucht;
		if (!nStumm) nStumm = CTimer::Get ()->GetUptime () | 1;
		boolean bDa = FALSE;
		const unsigned nErste = m_nStufe;
		for (unsigned i = 0; i < k::kTempi && !bDa && !s_bRetten; i++)
		{
			m_nStufe = (nErste + i) % k::kTempi;
			if (k::kTempo[m_nStufe] > kabelleitung::Hoechstens ()) continue;
			s_nBaud = k::kTempo[m_nStufe];
			kabelleitung::Tempo (s_nBaud);
			m_Leser.leere ();
			const u32 nAb = Ms (), nFrist = k::kTempi * k::kProbeMs + 1000 + (bWar ? k::kStilleMs : 0);
			bWar = FALSE;
			for (u32 nGerufen = 0; Ms () - nAb < nFrist && !bDa && !s_bRetten;)
			{
				if (Ms () - nGerufen >= 500) nGerufen = Ms (), Rufe ();
				bDa = Hoere () > 0;
				CScheduler::Get ()->MsSleep (10);
			}
		}
		if (bDa) { Halten (); bWar = TRUE, nStumm = nNeustarts = 0, nPause = 120; continue; }
		if (s_bRetten) continue;
		m_nStufe = 0;
		// Lebt sie im WLAN, ist sie gesund: Vielleicht hat sie noch eine Firmware, die das Kabel nicht kennt
		if (!s_bBekannt || (CBruecke::Get () && CBruecke::Get ()->Offen ()))
		{
			kabelleitung::Schliessen ();	// Die Stifte gehören wieder dem Protokoll
			s_Lage = Stumm;
			Warte (nPause);
			nPause = nPause * 4 > 3600 ? 3600 : nPause * 4;
			nStumm = 0;
			continue;
		}
		s_Lage = Stumm;
		if (CTimer::Get ()->GetUptime () - nStumm < 60) continue;
		if (nNeustarts < 3) { nNeustarts++; CLogger::Get ()->Write (Von, LogWarning, "Funkbruecke stumm, Neustart %u", nNeustarts); NeuStarten (FALSE); continue; }
		nNeustarts = 0, nStumm = 0;
		if (RettenJetzt ()) bWar = TRUE;
		else kabelleitung::Schliessen (), Warte (3600);
	}
}
void Starten (void)
{
	if (!kabelleitung::Da ()) return;
	s_pSenden = new CMutex;
	new CKabel;
}
void Json (CString *pZiel)
{
	CString T;
	T.Format (",\"kabelbruecke\":{\"geht\":%s,\"lage\":%u,\"baud\":%u,\"prozent\":%u,\"kaputt\":%u,\"text\":\"%s\"}", kabelleitung::Da () ? "true" : "false", (unsigned) s_Lage, s_bDa ? s_nBaud : 0, s_nProzent, s_nKaputt, s_pText);
	pZiel->Append (T);
}
}
