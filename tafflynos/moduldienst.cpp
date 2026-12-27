// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
#include "musikdienst.h"
#include "moduldienst.h"
#include "kernel.h"
#include "modulschalter.h"
#include "sprachdienst.h"
#include "zustand.h"
#include <circle/logger.h>
#include <circle/sched/scheduler.h>
#include <circle/timer.h>
#include <circle/util.h>

#define ORDNER SD "/module"
#define LAGER SD "/sicherung"
#define EINGANG LAGER "/einspielen.tfp"	// geprüft und angenommen, wird beim nächsten Start eingespielt
#define PUFFER 0x20000
static const char Von[] = "module";
CModulDienst *CModulDienst::s_pIch = 0;

// ---------------------------------------------------------------- Sicherungen
// Diese Ordner und in tresor::erlaubt() auch einzelne Dateien der obersten Ebene. Unterordner (stimme) bleiben draußen
static const char *const Ordner[] = {"mesh", "sprache", "module"};
static const char *const Einzeln[] = {"wlan.conf", "netz.txt", "bruecke.bin", "anmeldung.bin"};

static boolean Packe (tresor::Packer *p, const char *pName, u8 *pDatei)
{
	FILINFO I;
	CString Pfad (SD "/");
	Pfad.Append (pName);
	if (f_stat (Pfad, &I) != FR_OK) return TRUE;		// gibt es nicht
	const unsigned n = I.fsize ? DateiLesen (Pfad, pDatei, tresor::kMax) : 0;
	if (n != I.fsize) return FALSE;				// lieber keine Sicherung als eine mit Lücken
	p->datei (pName, pDatei, n);
	return p->gut;
}
static unsigned Paket (u8 *pZiel, unsigned nMax)
{
	tresor::Packer P = {pZiel, nMax};
	P.anfang ();
	u8 *pDatei = new u8[tresor::kMax];
	boolean bGut = TRUE;
	for (const char *e : Einzeln) bGut = bGut && Packe (&P, e, pDatei);
	for (const char *o : Ordner)
	{
		DIR D;
		FILINFO I;
		CString Pfad (SD "/");
		Pfad.Append (o);
		if (f_opendir (&D, Pfad) != FR_OK) continue;
		FRESULT r;
		while (bGut && (r = f_readdir (&D, &I)) == FR_OK && I.fname[0])
		{
			CString Name (o);
			Name.Append ("/");
			Name.Append (I.fname);
			if (!(I.fattrib & AM_DIR) && tresor::erlaubt (Name)) bGut = Packe (&P, Name, pDatei);
		}
		bGut = bGut && r == FR_OK;
		f_closedir (&D);
	}
	delete [] pDatei;
	return bGut ? P.ende () : 0;
}

namespace sicherung
{
// Bricht der Strom dabei ab, liegt der Eingang noch da und der nächste Start fängt von vorn an
void Vollenden (void)
{
	FILINFO I;
	if (f_stat (EINGANG, &I) != FR_OK) return;
	u8 *p = new u8[tresor::kMax];
	const unsigned n = DateiLesen (EINGANG, p, tresor::kMax);
	boolean bGut = TRUE;
	if (tresor::pruefe (p, n) == tresor::Was::Gut)
	{
		for (const char *o : Ordner)
		{
			CString Pfad (SD "/");
			Pfad.Append (o);
			f_mkdir (Pfad);
		}
		for (tresor::Leser L = {p}; L.naechste ();)
		{
			CString Pfad (SD "/");
			Pfad.Append (L.name);
			bGut = DateiSchreiben (Pfad, L.d, L.l) && bGut;
		}
		// Was es damals noch nicht gab, kommt weg. WLAN und Passwort nie: Sonst käme man nicht mehr hinein
		for (const char *o : Ordner)
		{
			DIR D;
			CString Pfad (SD "/");
			Pfad.Append (o);
			if (!bGut || f_opendir (&D, Pfad) != FR_OK) continue;
			while (f_readdir (&D, &I) == FR_OK && I.fname[0])
			{
				CString Name (o);
				Name.Append ("/");
				Name.Append (I.fname);
				boolean bDrin = (I.fattrib & AM_DIR) || !tresor::erlaubt (Name);
				for (tresor::Leser L = {p}; !bDrin && L.naechste ();) bDrin = !strcmp (L.name, Name);
				CString Weg (SD "/");
				Weg.Append (Name);
				if (!bDrin) f_unlink (Weg);
			}
			f_closedir (&D);
		}
	}
	delete [] p;
	if (bGut) f_unlink (EINGANG);
	CLogger::Get ()->Write (Von, bGut ? LogNotice : LogError, bGut ? "Sicherung eingespielt" : "Sicherung nicht ganz eingespielt, naechster Versuch beim Neustart");
}
}

static const char *Annehmen (const u8 *p, unsigned n)	// geprüftes Paket
{
	FATFS *pFS;
	DWORD nFrei;
	// Platz für den Eingang und alle Dateien daneben, sonst bliebe es auf halbem Weg stehen
	if (f_getfree (SD, &nFrei, &pFS) != FR_OK || (u64) nFrei * pFS->csize * 512 < 3 * (u64) n + 0x100000) return "Auf der SD-Karte ist zu wenig Platz. Es wurde nichts geändert.";
	if (!DateiSchreiben (EINGANG, p, n)) return "Die SD-Karte nimmt nichts an. Es wurde nichts geändert.";
	g_Zustand.bNeustart = TRUE;
	return "";
}

const char *CModulDienst::Sichern (const char *pPasswort, u8 *pZiel, unsigned *pLaenge)
{
	if (strlen (pPasswort) < 8) return "Nimm mindestens 8 Zeichen.";
	if (m_bPackt) return "Einen Moment, die letzte Sicherung läuft noch.";
	m_bPackt = TRUE;
	unsigned n = Paket (pZiel, *pLaenge);
	if (n) n = tresor::schliesse (pZiel, n, *pLaenge, pPasswort);
	m_bPackt = FALSE;
	*pLaenge = n;
	return n ? "" : "Die Einstellungen lassen sich gerade nicht lesen.";
}
const char *CModulDienst::Einspielen (const char *pPasswort, const u8 *pDaten, unsigned n)
{
	if (m_bPackt) return "Einen Moment, die letzte Sicherung läuft noch.";
	if (!n) return "Wähle zuerst die Datei aus.";
	m_bPackt = TRUE;
	u8 *p = new u8[n];
	memcpy (p, pDaten, n);
	size_t nPaket = 0;
	const tresor::Was w = tresor::oeffne (p, n, pPasswort, &nPaket);
	const char *pFehler = w == tresor::Was::Gut ? Annehmen (p, nPaket) : tresor::wort (w);
	delete [] p;
	m_bPackt = FALSE;
	return pFehler;
}

static boolean Tagname (const char *p)	// „2026-12-26.tfp“
{
	for (unsigned i = 0; i < 10; i++) if (i == 4 || i == 7 ? p[i] != '-' : p[i] < '0' || p[i] > '9') return FALSE;
	return !strcmp (p + 10, ".tfp");
}
// Die sieben neuesten merken, ältere löschen
void CModulDienst::Liste (void)
{
	DIR D;
	FILINFO I;
	m_nKopien = 0;
	if (f_opendir (&D, LAGER) != FR_OK) return;
	while (f_readdir (&D, &I) == FR_OK && I.fname[0])
	{
		if (!Tagname (I.fname)) continue;
		I.fname[10] = 0;
		unsigned i = 0;
		while (i < m_nKopien && strcmp (m_Kopie[i], I.fname) > 0) i++;
		char Weg[11] = "";
		if (i == 7) strcpy (Weg, I.fname);
		else
		{
			if (m_nKopien == 7) strcpy (Weg, m_Kopie[6]); else m_nKopien++;
			memmove (m_Kopie[i + 1], m_Kopie[i], (m_nKopien - i - 1) * sizeof m_Kopie[0]);
			strcpy (m_Kopie[i], I.fname);
		}
		if (!Weg[0]) continue;
		CString Pfad;
		Pfad.Format (LAGER "/%s.tfp", Weg);
		f_unlink (Pfad);
	}
	f_closedir (&D);
}
// Eine Kopie je Tag, ab 2 Uhr Weltzeit (nachts um 3 oder 4). War die Basis da aus, holt sie es nach
void CModulDienst::Nachts (void)
{
	const u32 t = plattform::uhrzeit ();
	if (!t || t % 86400 < 7200 || m_bPackt) return;
	unsigned nTag = t / 86400, nJahr = 1970, nMonat = 1;
	while (nTag >= (CTimer::IsLeapYear (nJahr) ? 366u : 365u)) nTag -= CTimer::IsLeapYear (nJahr++) ? 366 : 365;
	while (nTag >= CTimer::GetDaysOfMonth (nMonat - 1, nJahr)) nTag -= CTimer::GetDaysOfMonth (nMonat++ - 1, nJahr);
	CString Name, Pfad;
	Name.Format ("%04u-%02u-%02u", nJahr, nMonat, nTag + 1);
	if (m_nKopien && strcmp (m_Kopie[0], Name) >= 0) return;
	m_bPackt = TRUE;
	u8 *p = new u8[tresor::kMax];
	const unsigned n = Paket (p, tresor::kMax);
	Pfad.Format (LAGER "/%s.tfp", (const char *) Name);
	const boolean bGut = n && DateiSchreiben (Pfad, p, n);
	delete [] p;
	m_bPackt = FALSE;
	if (!bGut && !m_bKopieFehler) CLogger::Get ()->Write (Von, LogWarning, "Kopie der Einstellungen misslungen");
	m_bKopieFehler = !bGut;
	if (bGut) Liste ();
}

// ---------------------------------------------------------------- Aufgaben
class CRadioDienst : public CTask
{
public:
	CRadioDienst (CModulDienst *p) : CTask (0x20000), m_p (p) { SetName ("radio"); }
	void Run (void) override { m_p->Radiolauf (); }
private:
	CModulDienst *m_p;
};

CModulDienst::CModulDienst (CNetSubSystem *pNetz)
:	CTask (0x20000), m_Netz (pNetz), m_Heim (pNetz), m_HttpNetz (m_Netz), m_HttpHeim (m_Heim), m_pNetzPuffer (new char[PUFFER]), m_pHeimPuffer (new char[PUFFER]),
	m_Radio (m_HttpHeim, m_pHeimPuffer, PUFFER), m_bWetterNeu (FALSE), m_Suche (Nichts), m_bSucht (FALSE), m_SuchText (), m_SuchFehler (), m_nFunde (0),
	m_Taste (Keine), m_nLaut (-1), m_nTaste (0), m_nGesehen (0), m_nKopien (0), m_bKopieFehler (FALSE), m_bPackt (FALSE)
{
	SetName ("module");
}

// wetter.txt: Name, Land, Breite, Länge. sender.txt: je Zeile Name und Adresse. Getrennt mit Tabulator
static unsigned Felder (char *z, char **f, unsigned nMax)
{
	unsigned n = 1;
	f[0] = z;
	for (char *p = z; *p && n < nMax; p++) if (*p == '\t') *p = 0, f[n++] = p + 1;
	return n;
}
void CModulDienst::Laden (void)
{
	static char t[4200];
	char *f[4];
	t[DateiLesen (ORDNER "/wetter.txt", t, 300)] = 0;
	if (char *e = strchr (t, '\n')) *e = 0;
	Wetter::Ort &o = m_Wetter.ort;
	if (Felder (t, f, 4) == 4 && strlen (f[0]) < sizeof o.name && strlen (f[1]) < sizeof o.land && strlen (f[2]) < sizeof o.breite && strlen (f[3]) < sizeof o.laenge && Wetter::gradzahl (f[2], 90) && Wetter::gradzahl (f[3], 180))
		strcpy (o.name, f[0]), strcpy (o.land, f[1]), strcpy (o.breite, f[2]), strcpy (o.laenge, f[3]);
	t[DateiLesen (ORDNER "/sender.txt", t, sizeof t - 1)] = 0;
	for (char *z = t, *pNaechste; *z && m_Radio.n < Radio::kSender; z = pNaechste)
	{
		pNaechste = strchr (z, '\n');
		if (!pNaechste) break;
		*pNaechste++ = 0;
		if (Felder (z, f, 2) < 2 || !Radio::taugt (f[0], f[1])) continue;
		Radio::Sender &s = m_Radio.sender[m_Radio.n++];
		strcpy (s.name, f[0]), strcpy (s.url, f[1]);
	}
}
boolean CModulDienst::SenderSichern (void)
{
	CString T;
	for (int i = 0; i < m_Radio.n; i++) T.Append (m_Radio.sender[i].name), T.Append ("\t"), T.Append (m_Radio.sender[i].url), T.Append ("\n");
	return DateiSchreiben (ORDNER "/sender.txt", (const char *) T, T.GetLength ());
}

void CModulDienst::Run (void)
{
	f_mkdir (ORDNER);
	f_mkdir (LAGER);
	Laden ();
	Liste ();
	new CRadioDienst (this);
	unsigned nWetter = 0, nSuche = 0, nKopie = CTimer::Get ()->GetUptime () + 60;
	while (1)
	{
		const unsigned t = CTimer::Get ()->GetUptime ();
		if (m_bSucht)
		{
			static Wetter::Ort o[6];
			static Radio::Fund s[8];
			if (t < nSuche) { CScheduler::Get ()->MsSleep (50); continue; }	// höchstens eine Anfrage je Sekunde
			nSuche = t + 2;
			char Text[sizeof m_SuchText], Fehler[sizeof m_SuchFehler] = "";
			strcpy (Text, m_SuchText);
			const TSuche Was = m_Suche;
			int n = 0;
			if (Was == Sender) Radio::suche (m_HttpNetz, Text, m_pNetzPuffer, PUFFER, s, &n, 8, Fehler, sizeof Fehler);
			else Wetter::suche (m_HttpNetz, Text, m_pNetzPuffer, PUFFER, o, &n, 6, Fehler, sizeof Fehler);
			if (Was != m_Suche || strcmp (Text, m_SuchText)) continue;	// inzwischen wird etwas anderes gesucht
			memcpy (m_Ort, o, sizeof o);
			memcpy (m_Fund, s, sizeof s);
			strcpy (m_SuchFehler, Fehler);
			m_nFunde = n;
			m_bSucht = FALSE;
		}
		// Ohne Uhr geht keine verschlüsselte Verbindung, darum erst danach
		if (modul::An (modul::Wetter) && m_Wetter.ort.da () && (m_bWetterNeu || t >= nWetter) && plattform::uhrzeit ())
		{
			m_bWetterNeu = FALSE;
			nWetter = t + (m_Wetter.hole (m_HttpNetz, m_pNetzPuffer, PUFFER, plattform::uhrzeit ()) || m_Wetter.ohneDaten () ? 1800 : 300);
		}
		if (t >= nKopie && !m_bPackt) nKopie = t + 600, Nachts ();
		CScheduler::Get ()->MsSleep (50);
	}
}

void CModulDienst::Radiolauf (void)
{
	unsigned nSchau = 0;
	while (1)
	{
		CScheduler::Get ()->MsSleep (50);
		const unsigned t = CTimer::Get ()->GetUptime ();
		CSprachDienst *pS = CSprachDienst::Get ();
		if (pS && strcmp (m_Radio.sonos, pS->Sonos ())) strcpy (m_Radio.sonos, pS->Sonos ()), nSchau = 0;
		if (!modul::An (modul::Radio))
		{
			if (m_Radio.spielt () && (!pS || pS->Frei ())) m_Radio.pause (), m_Radio.schaue ();
			m_Taste = Keine;
			m_nLaut = -1;
			CScheduler::Get ()->MsSleep (1000);
			continue;
		}
		const TTaste w = m_Taste;
		if (w == Keine && m_nLaut < 0 && (t < nSchau || t > m_nGesehen + 15)) continue;
		if (pS && !pS->Frei ()) continue;	// Erst zu Ende sprechen: Danach stellt er selbst wieder her, was lief
		nSchau = t + 4;
		if (m_nLaut >= 0)
		{
			const int v = m_nLaut;
			m_nLaut = -1;
			m_Radio.laut (v);
			continue;
		}
		const int n = m_nTaste;
		m_Taste = Keine;
		if (w == Spiele) m_Radio.spiele (n);
		else if (w == Pause) m_Radio.pause ();
		else if (w == Weiter) m_Radio.naechster (n);
		if (w == Keine || !m_Radio.fehler ()[0]) m_Radio.schaue ();
		else nSchau = t + 20;	// der Grund soll stehen bleiben
	}
}

// ---------------------------------------------------------------- von der Seite
static int Zahl (const char *p, int nMax) { int v = 0; if (!*p) return -1; for (; *p; p++) if (*p < '0' || *p > '9' || (v = v * 10 + *p - '0') > nMax) return -1; return v; }

const char *CModulDienst::Befehl (const char *pWas, const char *pForm, TFeld *pFeld)
{
	static const char Voll[] = "Die SD-Karte nimmt nichts an.", Nicht[] = "Das geht gerade nicht.", Aus[] = "Schalte das Modul zuerst ein.";
	char a[256], z[16];
	if (!strcmp (pWas, "schalten"))
	{
		if (!pFeld (pForm, "modul", a, sizeof a) || !pFeld (pForm, "an", z, sizeof z) || (strcmp (z, "0") && strcmp (z, "1"))) return Nicht;
		const char *pFehler = modul::Setzen (a, *z == '1');
		if (*pFehler) return pFehler;
		CMeshDienst::Nachstarten ();
		CMusikDienst::Nachstarten ();
		if (*z == '1' && !strcmp (a, "wetter")) m_bWetterNeu = TRUE;
		return "";
	}
	if (!strcmp (pWas, "ortsuche") || !strcmp (pWas, "sendersuche"))
	{
		if (!pFeld (pForm, "text", a, sizeof m_SuchText)) return "Das ist zu lang.";
		if (*pWas == 'o' && strlen (a) < 2) return "Schreib mindestens zwei Buchstaben.";
		const TSuche Was = *pWas == 'o' ? Orte : Sender;
		if (!modul::An (Was == Orte ? modul::Wetter : modul::Radio)) return Aus;
		if (Was == m_Suche && !strcmp (m_SuchText, a) && (m_bSucht || !m_SuchFehler[0])) return "";	// die Dienste nicht zweimal dasselbe fragen
		strcpy (m_SuchText, a);
		m_Suche = Was;
		m_nFunde = 0;
		m_SuchFehler[0] = 0;
		m_bSucht = TRUE;
		return "";
	}
	if (!strcmp (pWas, "ort"))		// ohne Name: aus
	{
		Wetter::Ort o;
		if (!pFeld (pForm, "name", o.name, sizeof o.name)) return Nicht;
		if (o.name[0] && (!pFeld (pForm, "land", o.land, sizeof o.land) || !pFeld (pForm, "breite", o.breite, sizeof o.breite) || !pFeld (pForm, "laenge", o.laenge, sizeof o.laenge) || !Wetter::gradzahl (o.breite, 90) || !Wetter::gradzahl (o.laenge, 180))) return Nicht;
		CString T;
		if (o.name[0]) T.Append (o.name), T.Append ("\t"), T.Append (o.land), T.Append ("\t"), T.Append (o.breite), T.Append ("\t"), T.Append (o.laenge), T.Append ("\n");
		if (!DateiSchreiben (ORDNER "/wetter.txt", (const char *) T, T.GetLength ())) return Voll;
		m_Wetter.vergiss ();
		m_Wetter.ort = o;
		m_bWetterNeu = TRUE;
		m_Suche = Nichts;
		m_bSucht = FALSE;
		return "";
	}
	if (!strcmp (pWas, "sender-neu"))
	{
		Radio::Sender s;
		if (!pFeld (pForm, "name", s.name, sizeof s.name) || !s.name[0]) return "Der Name fehlt oder ist zu lang.";
		if (!pFeld (pForm, "url", s.url, sizeof s.url) || !Radio::taugt (s.name, s.url)) return "Die Adresse beginnt mit http:// oder https:// und hat keine Leerzeichen.";
		for (int i = 0; i < m_Radio.n; i++) if (!strcmp (m_Radio.sender[i].url, s.url)) return "Den Sender hast du schon.";
		if (m_Radio.n == Radio::kSender) return "Es gehen höchstens 12 Sender. Entferne zuerst einen.";
		m_Radio.sender[m_Radio.n++] = s;
		return SenderSichern () ? "" : (m_Radio.n--, Voll);
	}
	if (!strcmp (pWas, "sender-weg"))	// mit Adresse: Die Liste kann sich inzwischen verschoben haben
	{
		if (!pFeld (pForm, "url", a, sizeof a)) return Nicht;
		int i = 0;
		while (i < m_Radio.n && strcmp (m_Radio.sender[i].url, a)) i++;
		if (i == m_Radio.n) return "";
		for (m_Radio.n--; i < m_Radio.n; i++) m_Radio.sender[i] = m_Radio.sender[i + 1];
		return SenderSichern () ? "" : Voll;
	}
	const TTaste T = !strcmp (pWas, "spiele") ? Spiele : !strcmp (pWas, "pause") ? Pause : !strcmp (pWas, "weiter") ? Weiter : Keine;
	const boolean bLaut = !strcmp (pWas, "laut");
	if (T != Keine || bLaut)
	{
		if (!modul::An (modul::Radio)) return Aus;
		if (!m_Radio.sonos[0]) return "Wähle zuerst einen Lautsprecher aus.";
		if (T == Weiter) m_nTaste = pFeld (pForm, "zurueck", z, sizeof z) && *z == '1' ? -1 : 1;
		if (T == Spiele && (!pFeld (pForm, "nr", z, sizeof z) || (m_nTaste = Zahl (z, m_Radio.n - 1)) < 0)) return Nicht;
		if (bLaut) return pFeld (pForm, "wert", z, sizeof z) && Zahl (z, 100) >= 0 ? m_nLaut = Zahl (z, 100), "" : Nicht;
		m_Taste = T;
		return "";
	}
	if (!strcmp (pWas, "zurueckholen"))	// eine der nächtlichen Kopien
	{
		if (!pFeld (pForm, "tag", z, sizeof z)) return Nicht;
		unsigned i = 0;
		while (i < m_nKopien && strcmp (m_Kopie[i], z)) i++;
		if (i == m_nKopien || m_bPackt) return Nicht;
		CString Pfad;
		Pfad.Format (LAGER "/%s.tfp", z);
		u8 *p = new u8[tresor::kMax];
		const unsigned n = DateiLesen (Pfad, p, tresor::kMax);
		const tresor::Was w = tresor::pruefe (p, n);
		const char *pFehler = w == tresor::Was::Gut ? Annehmen (p, n) : "Diese Kopie ist beschädigt. Es wurde nichts geändert.";
		delete [] p;
		return pFehler;
	}
	return Nicht;
}

unsigned CModulDienst::Json (char *pZiel, unsigned nMax)
{
	m_nGesehen = CTimer::Get ()->GetUptime ();
	Schreiber s = {pZiel, nMax};
	CString An;
	modul::Json (&An, [] (modul::TModul m) -> boolean
	{
		if (m == modul::Wetter) return s_pIch->m_Wetter.ort.da ();
		if (m == modul::Musik) return CMusikDienst::Get () && CMusikDienst::Get ()->Fertig ();
		if (m >= modul::Mesh) return CMeshDienst::Get () && CMeshDienst::Get ()->Fertig (m);
		return CSprachDienst::Get () && CSprachDienst::Get ()->Fertig (m);
	});
	s.f ("{\"uhr\":%u,\"module\":%s,\"wetter\":", (unsigned) plattform::uhrzeit (), (const char *) An);
	m_Wetter.json (s);
	s.f (",\"radio\":");
	m_Radio.json (s);
	s.f (",\"suche\":{\"art\":\"%s\",\"laeuft\":%s,\"text\":", m_Suche == Orte ? "ort" : m_Suche == Sender ? "sender" : "", m_bSucht ? "true" : "false");
	s.text (m_SuchText);
	s.f (",\"fehler\":");
	s.text (m_SuchFehler);
	s.f (",\"treffer\":[");
	for (int i = 0; i < m_nFunde; i++)
	{
		s.f (i ? ",{\"name\":" : "{\"name\":");
		s.text (m_Suche == Orte ? m_Ort[i].name : m_Fund[i].s.name);
		s.f (",\"land\":");
		s.text (m_Suche == Orte ? m_Ort[i].land : m_Fund[i].land);
		if (m_Suche == Orte) s.f (",\"breite\":\"%s\",\"laenge\":\"%s\"}", m_Ort[i].breite, m_Ort[i].laenge);
		else s.f (",\"art\":"), s.text (m_Fund[i].art), s.f (",\"url\":"), s.text (m_Fund[i].s.url), s.f ("}");
	}
	s.f ("]},\"sicherung\":{\"fehler\":%s,\"nachts\":[", m_bKopieFehler ? "true" : "false");
	for (unsigned i = 0; i < m_nKopien; i++) s.f ("%s\"%s\"", i ? "," : "", m_Kopie[i]);
	s.f ("]}}");
	return s.passt () ? s.n : 0;
}
