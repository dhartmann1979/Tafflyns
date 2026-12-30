// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
#include "kinodienst.h"
#include "musikdienst.h"
#include "moduldienst.h"
#include "hinweise.h"
#include "matrixdienst.h"
#include "bruecke.h"
#include "einstellung.h"
#include "einzug.h"
#include "funkradio.h"
#include "datenbank.h"
#include "kernel.h"
#include "lernen.h"
#include "modulschalter.h"
#include "sprachdienst.h"
#include "zustand.h"
#include <circle/logger.h>
#include <circle/sched/scheduler.h>
#include <circle/timer.h>
#include <circle/util.h>

#define ORDNER SD "/module"
#define EINGANG "sicherung/einspielen.tfp"	// geprüft und angenommen, wird beim nächsten Start eingespielt
#define PUFFER 0x20000
#define SEITE 0x180000				// so groß darf die Webseite eines Senders oder einer Zeitung sein
#define SATELLITEN SD "/wesen/satelliten.csv"	// davor eine Zeile mit der Uhrzeit. Nicht bei den Einstellungen, damit sie in keine Sicherung kommen
#define HEIMAT SD "/wesen/heimat.json"
#define GALAXIE ORDNER "/galaxie.txt"
#define FLUG ORDNER "/flug.txt"
#define GEFUNDEN ORDNER "/zeitung-gefunden.txt"	// Feeds, die die Basis schon einmal selbst eingetragen hat, je Zeile eine Adresse
static const char Von[] = "module";
CModulDienst *CModulDienst::s_pIch = 0;

// ---------------------------------------------------------------- Sicherung mit Passwort zum Herunterladen
// Alle Einträge, die tresor::erlaubt() kennt. Die nächtlichen Sicherungen macht datenbank.cpp
namespace sicherung
{
static boolean s_bPackt;
struct TPack { tresor::Packer P; u8 *pDatei; boolean bGut; };
static unsigned Paket (u8 *pZiel, unsigned nMax)
{
	TPack T = {{pZiel, nMax}, new u8[tresor::kMax], TRUE};
	T.P.anfang ();
	datenbank::Liste ("", [] (const char *pName, unsigned n, void *p)
	{
		TPack &T = *(TPack *) p;
		if (!T.bGut || !tresor::erlaubt (pName)) return;
		if (n && datenbank::Lesen (pName, T.pDatei, tresor::kMax) != n) { T.bGut = FALSE; return; }	// lieber keine Sicherung als eine mit Lücken
		T.P.datei (pName, T.pDatei, n);
		T.bGut = T.P.gut;
	}, &T);
	delete [] T.pDatei;
	return T.bGut ? T.P.ende () : 0;
}
// Alles oder nichts: Bricht der Strom dabei ab, fängt der nächste Start von vorn an
void Vollenden (void)
{
	if (!DateiDa (EINGANG)) return;
	u8 *p = new u8[tresor::kMax];
	const unsigned n = DateiLesen (EINGANG, p, tresor::kMax);
	boolean bGut = TRUE;
	datenbank::Sammeln (TRUE);
	if (tresor::pruefe (p, n) == tresor::Was::Gut)
	{
		static const char *const Alles[] = {"mesh/*", "sprache/*", "module/*"};
		for (const char *o : Alles) datenbank::Loeschen (o);	// WLAN und Passwort nie: Sonst käme man nicht mehr hinein
		for (tresor::Leser L = {p}; L.naechste ();) bGut = datenbank::Schreiben (L.name, L.d, L.l) && bGut;
	}
	datenbank::Loeschen (EINGANG);
	datenbank::Sammeln (FALSE);
	delete [] p;
	CLogger::Get ()->Write (Von, bGut ? LogNotice : LogError, bGut ? "Sicherung eingespielt" : "Sicherung nicht ganz eingespielt");
}
const char *Verschliessen (const char *pPasswort, u8 *pZiel, unsigned *pLaenge)
{
	if (strlen (pPasswort) < 8) return "Nimm mindestens 8 Zeichen.";
	if (s_bPackt) return "Einen Moment, die letzte Sicherung läuft noch.";
	s_bPackt = TRUE;
	unsigned n = Paket (pZiel, *pLaenge);
	if (n) n = tresor::schliesse (pZiel, n, *pLaenge, pPasswort);
	s_bPackt = FALSE;
	*pLaenge = n;
	return n ? "" : "Die Einstellungen lassen sich gerade nicht lesen.";
}
// Nimmt beides: eine gepackte Datenbank oder die Datei mit Passwort. Danach startet die Basis neu
const char *Annehmen (const char *pPasswort, u8 *p, unsigned n)
{
	if (s_bPackt) return "Einen Moment, die letzte Sicherung läuft noch.";
	const char *pFehler;
	s_bPackt = TRUE;
	if (n > 2 && p[0] == 0x1F && p[1] == 0x8B) pFehler = datenbank::Annehmen (p, n);
	else
	{
		size_t nPaket = 0;
		const tresor::Was w = n && n <= 260000 ? tresor::oeffne (p, n, pPasswort, &nPaket) : tresor::pruefe (p, 0);
		pFehler = w != tresor::Was::Gut ? tresor::wort (w) : DateiSchreiben (EINGANG, p, nPaket) ? "" : "Die SD-Karte nimmt nichts an. Es wurde nichts geändert.";
	}
	s_bPackt = FALSE;
	if (!*pFehler) g_Zustand.bNeustart = TRUE;
	return pFehler;
}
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
	m_Radio (m_HttpHeim, m_pHeimPuffer, PUFFER), m_bWetterNeu (FALSE), m_nFlug (0), m_nFlugGesehen (0), m_nUmgebung (0), m_nOrtSeit (0), m_nZeitungSeit (0), m_nGleichSeit (), m_nWandel (0), m_bFeeds (FALSE), m_nZeitung (), m_pSat (0), m_nSat (0), m_nKp (0), m_nSatPause (0), m_Kp (), m_KpZeit (), m_Suche (Nichts), m_bSucht (FALSE), m_SuchText (), m_SuchFehler (), m_nFunde (0),
	m_Taste (Keine), m_nLaut (-1), m_nTaste (0), m_nGesehen (0)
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
	const unsigned MAX = 14000;
	char *const t = new char[MAX];
	char *f[4];
	t[DateiLesen (GALAXIE, t, 600)] = 0;
	m_Galaxie.lies (t);
	t[DateiLesen (FLUG, t, 200)] = 0;
	m_Flug.lies (t);
	t[DateiLesen (ORDNER "/wetter.txt", t, 300)] = 0;
	if (char *e = strchr (t, '\n')) *e = 0;
	Wetter::Ort &o = m_Wetter.ort;
	if (Felder (t, f, 4) == 4 && strlen (f[0]) < sizeof o.name && strlen (f[1]) < sizeof o.land && strlen (f[2]) < sizeof o.breite && strlen (f[3]) < sizeof o.laenge && Wetter::gradzahl (f[2], 90) && Wetter::gradzahl (f[3], 180))
		strcpy (o.name, f[0]), strcpy (o.land, f[1]), strcpy (o.breite, f[2]), strcpy (o.laenge, f[3]);
	t[DateiLesen (ORDNER "/abgleich.txt", t, 100)] = 0;
	char *s[2 + Gleiche];		// bis 0.5.59 nur die ersten beiden
	const unsigned nDa = Felder (t, s, 2 + Gleiche);
	if (nDa >= 2) m_nOrtSeit = strtoul (s[0], 0, 10), m_nZeitungSeit = strtoul (s[1], 0, 10);
	for (unsigned i = 2; i < nDa; i++) m_nGleichSeit[i - 2] = strtoul (s[i], 0, 10);
	t[DateiLesen (ORDNER "/sender.txt", t, MAX - 1)] = 0;
	for (char *z = t, *pNaechste; *z && m_Radio.n < Radio::kSender; z = pNaechste)
	{
		pNaechste = strchr (z, '\n');
		if (!pNaechste) break;
		*pNaechste++ = 0;
		char *g[6] = {};
		const unsigned nFelder = Felder (z, g, 6);	// ältere Listen haben nur Name und Adresse
		f[0] = g[0], f[1] = g[1];
		if (nFelder < 2 || !Radio::taugt (f[0], f[1])) continue;
		Radio::Sender &s = m_Radio.sender[m_Radio.n++];
		strcpy (s.name, f[0]), strcpy (s.url, f[1]);
		if (nFelder < 6) continue;
		if (senderbild::taugt (g[2])) strcpy (s.logo, g[2]);
		if (senderbild::taugt (g[3])) strcpy (s.seite, g[3]);
		if (senderbild::taugt (g[4])) strcpy (s.kam, g[4]);
		s.stand = *g[5] >= '0' && *g[5] <= '3' ? *g[5] - '0' : 0;
	}
	delete [] t;
}
// zeitung.txt: je Zeile eine Adresse
boolean CModulDienst::ZeitungSichern (void)
{
	CString T;
	for (int i = 0; i < m_Zeitung.n; i++) T.Append (m_Zeitung.quelle[i].url), T.Append ("\n");
	return DateiSchreiben (ORDNER "/zeitung.txt", (const char *) T, T.GetLength ());
}
// Ort und Zeitungen gelten auch in der App und auf der Mini-Basis. Die jüngste Änderung gewinnt. „seit“ schickt, wer eine von dort bringt
void CModulDienst::Geaendert (unsigned *pSeit, const char *pForm, TFeld *pFeld)
{
	char t[16];
	Gemerkt (pSeit, pFeld (pForm, "seit", t, sizeof t) ? strtoul (t, 0, 10) : 0);
}
void CModulDienst::Gemerkt (unsigned *pSeit, unsigned nDort)
{
	const unsigned nUhr = plattform::uhrzeit ();
	*pSeit = nDort && (!nUhr || nDort <= nUhr) ? nDort : nUhr ? nUhr : 1;	// eine Uhr, die vorgeht, soll nicht für immer gewinnen
	CString T;
	T.Format ("%u\t%u", m_nOrtSeit, m_nZeitungSeit);
	for (unsigned n : m_nGleichSeit) { CString Z; Z.Format ("\t%u", n); T.Append (Z); }
	m_nWandel++;
	DateiSchreiben (ORDNER "/abgleich.txt", (const char *) T, T.GetLength ());
}
static const struct { const char *pName; modul::TModul m; } GLEICH[] = {{"zeitung", modul::Zeitung}, {"nachschlagen", modul::Nachschlagen}, {"flug", modul::Flug}, {"updates", modul::Zahl}, {"sender", modul::Zahl}};
const char *CModulDienst::GleichName (unsigned i) { return GLEICH[i].pName; }
boolean CModulDienst::GleichAn (unsigned i) const { return i == GUpdates ? einstellung::Auto () : modul::Gewaehlt (GLEICH[i].m); }
void CModulDienst::GleichJson (CString *pZiel) const
{
	for (unsigned i = 0; i < GSender; i++) pZiel->Append (i ? ",\"" : ",\"gleich\":{\""), pZiel->Append (GLEICH[i].pName), pZiel->Append (GleichAn (i) ? "\":true" : "\":false");
	pZiel->Append ("}");
}
void CModulDienst::Geschaltet (const char *pName) { for (unsigned i = 0; i < GSender; i++) if (!strcmp (GLEICH[i].pName, pName)) Gemerkt (&m_nGleichSeit[i], 0); }
const char *CModulDienst::GleichSetzen (unsigned i, boolean bAn, unsigned nSeit)
{
	const char *p = i == GUpdates ? einstellung::SetzeAuto (bAn) : Schalten (GLEICH[i].pName, bAn);
	if (!*p) Gemerkt (&m_nGleichSeit[i], nSeit);
	return p;
}
// Die Mini merkt sich weniger Sender als TafflynOS. Was dort nie ankam, bleibt hier hinter den gemeinsamen stehen
const char *CModulDienst::SenderVonMini (const ::Json &rListe, unsigned nPlatz, unsigned nSeit)
{
	Radio::Sender *const pNeu = new Radio::Sender[Radio::kSender];
	int n = 0;
	const auto Dazu = [&] (const Radio::Sender &s)
	{
		for (int i = 0; i < n; i++) if (!strcmp (pNeu[i].url, s.url)) return;
		if (n < Radio::kSender) pNeu[n++] = s;
	};
	if (!nSeit) for (int i = 0; i < m_Radio.n; i++) Dazu (m_Radio.sender[i]);
	for (int k = 0; rListe[k]; k++)
	{
		Radio::Sender s;
		if (!rListe[k]["name"].text (s.name, sizeof s.name) || !rListe[k]["url"].text (s.url, sizeof s.url) || !Radio::taugt (s.name, s.url)) continue;
		for (int i = 0; i < m_Radio.n; i++) if (!strcmp (m_Radio.sender[i].url, s.url)) s = m_Radio.sender[i];	// samt Logo und Webcam
		Dazu (s);
	}
	for (unsigned i = nPlatz; nSeit && i < (unsigned) m_Radio.n; i++) Dazu (m_Radio.sender[i]);
	for (int i = 0; i < n; i++) m_Radio.sender[i] = pNeu[i];
	m_Radio.n = n;
	delete [] pNeu;
	if (!SenderSichern ()) return "Die SD-Karte nimmt nichts an.";
	Gemerkt (&m_nGleichSeit[GSender], nSeit ? nSeit : 1);
	return "";
}
void CModulDienst::AbgleichJson (CString *pZiel, boolean bOrt) const
{
	CString T;
	pZiel->Append ("{");
	if (bOrt)
	{
		pZiel->Append ("\"ort\":{\"name\":");
		JsonText (pZiel, m_Wetter.ort.name);
		T.Format (",\"breite\":\"%s\",\"laenge\":\"%s\",\"seit\":%u},", m_Wetter.ort.breite, m_Wetter.ort.laenge, m_nOrtSeit);
		pZiel->Append (T);
	}
	T.Format ("\"zeitungen\":{\"seit\":%u,\"liste\":[", m_nZeitungSeit);
	pZiel->Append (T);
	for (int i = 0; i < m_Zeitung.n; i++) { if (i) pZiel->Append (","); JsonText (pZiel, m_Zeitung.quelle[i].url); }
	pZiel->Append ("]}}");
}
// Reihum eine Quelle nach der anderen, jede einmal in der Stunde
void CModulDienst::Zeitungslauf (unsigned t)
{
	for (int i = 0; i < m_Zeitung.n; i++)
	{
		if (t < m_nZeitung[i]) continue;
		m_nZeitung[i] = t + 900;
		char *p = new char[SEITE];
		if (!p) return;
		char Url[Zeitung::kUrl];
		strcpy (Url, m_Zeitung.quelle[i].url);
		const boolean bGut = m_Zeitung.hole (m_HttpNetz, i, p, SEITE, plattform::uhrzeit ());
		delete [] p;
		if (bGut && i < m_Zeitung.n && !strcmp (Url, m_Zeitung.quelle[i].url)) m_nZeitung[i] = t + 3600;
		return;
	}
}
// Märkte, Feste und Feeds rund um den Ort. Einmal in der Woche die ganze Liste, gesucht wird erst hier
void CModulDienst::Umgebungslauf (unsigned t)
{
	if (t >= m_nUmgebung)
	{
		m_nUmgebung = t + 6 * 3600;
		char *p = new char[SEITE];
		if (!p) return;
		size_t l;
		const Wetter::Ort Ort = m_Wetter.ort;
		const int s = m_HttpNetz.hole (Umgebung::kListe, "", p, SEITE, &l, 60000);
		if (strcmp (Ort.breite, m_Wetter.ort.breite) || strcmp (Ort.laenge, m_Wetter.ort.laenge)) m_nUmgebung = 0;	// inzwischen umgezogen
		else if (s == 200 && m_Umgebung.lies (p, Ort, plattform::uhrzeit ())) m_nUmgebung = t + 7 * 86400, m_bFeeds = TRUE;
		delete [] p;
	}
	if (m_bFeeds && modul::An (modul::Zeitung)) m_bFeeds = FALSE, FeedsEintragen ();
}
// Jeder Feed kommt höchstens einmal von selbst hinein. Wer ihn entfernt, hat Ruhe davor
void CModulDienst::FeedsEintragen (void)
{
	static char z[4096];
	unsigned n = DateiLesen (GEFUNDEN, z, sizeof z - 1);
	z[n] = 0;
	const unsigned nVorher = n;
	boolean bNeu = FALSE;
	const Umgebung::Feed *const Feeds[] = {&m_Umgebung.zeitung, &m_Umgebung.gemeinde};
	for (const Umgebung::Feed *f : Feeds)
	{
		if (!f->url[0]) continue;
		char Zeile[Zeitung::kUrl + 2];
		strcpy (Zeile, f->url), strcat (Zeile, "\n");
		const unsigned l = strlen (Zeile);
		boolean bDa = FALSE;
		for (const char *p = z; (p = strstr (p, Zeile)); p++) if (p == z || p[-1] == '\n') bDa = TRUE;
		if (bDa || n + l >= sizeof z) continue;
		const int i = m_Zeitung.neu (f->url);
		if (i == -1) continue;			// voll. Wird ein Platz frei, fragt die nächste Liste wieder
		if (i >= 0) kopiere (m_Zeitung.quelle[i].name, sizeof m_Zeitung.quelle[i].name, f->name), m_Zeitung.quelle[i].gefunden = TRUE, m_nZeitung[i] = 0, bNeu = TRUE;
		memcpy (z + n, Zeile, l + 1), n += l;
	}
	if (n != nVorher && DateiSchreiben (GEFUNDEN, z, n) && bNeu) ZeitungSichern ();
}
// Der Stern auf der Galaxiekarte meldet sich einmal am Tag. Gäste aus der App zählen nicht mit, sie wohnen woanders
boolean CModulDienst::GalaxieSichern (void)
{
	char t[600];
	if (!m_Galaxie.schreibe (t, sizeof t)) return FALSE;
	return *t ? DateiSchreiben (GALAXIE, t, strlen (t)) : DateiWeg (GALAXIE);
}
void CModulDienst::Galaxielauf (void)
{
	if (!m_Galaxie.faellig (plattform::uhrzeit ())) return;
	static tafflyn::ChronikWer Wer[64];
	unsigned n = CBruecke::Get () ? CBruecke::Get ()->Wer (Wer, 64) : 0;
	if (CEinzug::Get ()) n += CEinzug::Get ()->Wer (Wer, 64);
	m_Galaxie.melde (m_HttpNetz, m_pNetzPuffer, PUFFER, plattform::uhrzeit (), n);
	GalaxieSichern ();
}
// Nur solange jemand hinsieht. Der Zähler liegt auf der Karte, bevor ein bezahlter Abruf hinausgeht
boolean CModulDienst::FlugSichern (void)
{
	char t[200];
	if (!m_Flug.schreibe (t, sizeof t)) return FALSE;
	return *t ? DateiSchreiben (FLUG, t, strlen (t)) : DateiWeg (FLUG);
}
void CModulDienst::Fluglauf (unsigned t)
{
	if (!m_nFlugGesehen || t > m_nFlugGesehen + 30 || t < m_nFlug) return;
	const unsigned nJetzt = plattform::uhrzeit ();
	if (m_Flug.vormerken (nJetzt) && !FlugSichern ()) { m_nFlug = t + 60; return; }
	const unsigned n = m_Flug.hole (m_HttpNetz, m_pNetzPuffer, PUFFER, m_Wetter.ort, nJetzt);
	m_nFlug = CTimer::Get ()->GetUptime () + n;
}
unsigned CModulDienst::FlugJson (char *pZiel, unsigned nMax)
{
	Schreiber s = {pZiel, nMax};
	m_nFlugGesehen = CTimer::Get ()->GetUptime () + 1;
	if (modul::An (modul::Flug)) m_Flug.json (s, m_Wetter.ort, plattform::uhrzeit ()); else s.f ("{\"liste\":[]}");
	return s.passt () ? s.n : 0;
}
// Kp-Wert alle halbe Stunde. Bahnen alle sechs Stunden: CelesTrak sperrt aus, wer öfter als alle zwei Stunden fragt, darum gilt das auch nach einem Neustart
void CModulDienst::Himmelslauf (unsigned t)
{
	size_t l;
	const unsigned nJetzt = plattform::uhrzeit ();
	if (t >= m_nKp)
	{
		const int s = m_HttpNetz.hole ("https://services.swpc.noaa.gov/products/noaa-planetary-k-index.json", "", m_pNetzPuffer, PUFFER, &l, 20000);
		m_nKp = t + (s == 200 ? 1800 : 3600);
		m_Kp[0] = 0;
		::Json Letzter;
		if (s == 200) for (::Json j = ::Json (m_pNetzPuffer)[0]; j; j = j.weiter ()) Letzter = j;
		if (Letzter && (!Letzter["Kp"].roh (m_Kp, sizeof m_Kp) || !Letzter["time_tag"].text (m_KpZeit, sizeof m_KpZeit) || (*m_Kp < '0' || *m_Kp > '9'))) m_Kp[0] = 0;
		return;
	}
	if (t < m_nSatPause) return;
	if (!m_pSat && !m_nSat)			// vom letzten Mal
	{
		const unsigned n = DateiLesen (SATELLITEN, m_pNetzPuffer, PUFFER - 1);
		m_pNetzPuffer[n] = 0;
		m_nSat = strtoul (m_pNetzPuffer, 0, 10);
		if (const char *p = strchr (m_pNetzPuffer, '\n')) m_pSat = new char[strlen (p)], strcpy (m_pSat, p + 1);
		if (!m_nSat) m_nSat = 1;
	}
	if (m_nSat <= nJetzt && nJetzt - m_nSat < 6 * 3600) { m_nSatPause = t + 600; return; }
	const int s = m_HttpNetz.hole ("https://celestrak.org/NORAD/elements/gp.php?GROUP=visual&FORMAT=csv", "", m_pNetzPuffer + 16, PUFFER - 16, &l, 30000);
	m_nSatPause = t + 7200;
	if (s != 200 || strncmp (m_pNetzPuffer + 16, "OBJECT_NAME,", 12) || !strstr (m_pNetzPuffer + 16, "MEAN_MOTION")) return;
	char *pNeu = new char[l + 1];
	memcpy (pNeu, m_pNetzPuffer + 16, l + 1);
	delete [] m_pSat;
	m_pSat = pNeu, m_nSat = nJetzt;
	CString Kopf;
	Kopf.Format ("%u\n", nJetzt);
	const unsigned k = Kopf.GetLength ();
	memcpy (m_pNetzPuffer + 16 - k, (const char *) Kopf, k);
	DateiSchreiben (SATELLITEN, m_pNetzPuffer + 16 - k, k + l);
}
unsigned CModulDienst::HimmelJson (char *pZiel, unsigned nMax) const
{
	Schreiber s = {pZiel, nMax};
	const boolean bAn = modul::An (modul::Himmel);
	s.f ("{\"kp\":");
	s.text (bAn ? m_Kp : "");
	s.f (",\"zeit\":");
	s.text (bAn ? m_KpZeit : "");
	s.f (",\"satelliten\":");
	s.text (bAn && m_pSat ? m_pSat : "");
	s.f ("}");
	return s.passt () ? s.n : 0;
}
boolean CModulDienst::SenderSichern (void)
{
	CString T;
	for (int i = 0; i < m_Radio.n; i++) 
	{
		const Radio::Sender &s = m_Radio.sender[i];
		const char *const F[] = {s.name, s.url, s.logo, s.seite, s.kam};
		for (const char *f : F) T.Append (f), T.Append ("\t");
		const char Stand[] = {(char) ('0' + s.stand), '\n', 0};
		T.Append (Stand);
	}
	return DateiSchreiben (ORDNER "/sender.txt", (const char *) T, T.GetLength ());
}

void CModulDienst::Run (void)
{
	Laden ();
	{
		const unsigned MAX = Zeitung::kQuellen * Zeitung::kUrl + 1 > 4096 ? Zeitung::kQuellen * Zeitung::kUrl + 1 : 4096;
		char *const z = new char[MAX];
		char Url[Zeitung::kUrl];
		z[DateiLesen (ORDNER "/zeitung.txt", z, MAX - 1)] = 0;
		for (char *p = z, *e; (e = strchr (p, '\n')); p = e + 1) if (*e = 0, Zeitung::adresse (p, Url, sizeof Url)) m_Zeitung.neu (Url);
		char *const g = z;
		g[DateiLesen (GEFUNDEN, g, 4095)] = 0;
		for (char *p = g, *e; (e = strchr (p, '\n')); p = e + 1)
			if (*e = 0, TRUE) for (int i = 0; i < m_Zeitung.n; i++) if (!strcmp (m_Zeitung.quelle[i].url, p)) m_Zeitung.quelle[i].gefunden = TRUE;
		delete [] z;
	}
	new CRadioDienst (this);
	unsigned nWarnung = 0, nWetter = 0, nSuche = 0, nBild = 0;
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
		// Zu jedem Sender einmal Logo und Webcam suchen, in Ruhe nacheinander
		if (modul::An (modul::Radio) && t >= nBild && plattform::uhrzeit ())
		{
			nBild = t + 5;
			int i = 0;
			while (i < m_Radio.n && m_Radio.sender[i].stand >= 2) i++;
			if (i < m_Radio.n)
			{
				Radio::Sender s = m_Radio.sender[i];
				boolean bGut;
				if (!s.stand)
				{
					char Logo[senderbild::kLang], Seite[senderbild::kLang];
					bGut = (s.logo[0] && s.seite[0]) || senderbild::nachschlagen (m_HttpNetz, s.url, m_pNetzPuffer, PUFFER, Logo, Seite);
					if (bGut && !(s.logo[0] && s.seite[0])) { if (Logo[0]) strcpy (s.logo, Logo); if (Seite[0]) strcpy (s.seite, Seite); }
				}
				else
				{
					char *p = new char[SEITE];
					senderbild::Art a;
					bGut = p && senderbild::webcam (m_HttpNetz, s.seite, p, SEITE, s.kam, &a);
					delete [] p;
				}
				if (bGut) s.stand++; else nBild = t + 600;	// gerade kein Internet
				// Inzwischen kann jemand die Liste geändert haben
				if (bGut) for (int k = 0; k < m_Radio.n; k++) if (!strcmp (m_Radio.sender[k].url, s.url) && m_Radio.sender[k].stand < 3) m_Radio.sender[k] = s, SenderSichern ();
			}
		}
		// Ohne Uhr geht keine verschlüsselte Verbindung, darum erst danach
		if (modul::An (modul::Flug) && m_Wetter.ort.da () && plattform::uhrzeit ()) Fluglauf (t);
		if (modul::An (modul::Wetter) && m_Wetter.ort.da () && (m_bWetterNeu || t >= nWetter) && plattform::uhrzeit ())
		{
			if (m_bWetterNeu) nWarnung = 0;
			m_bWetterNeu = FALSE;
			nWetter = t + (m_Wetter.hole (m_HttpNetz, m_pNetzPuffer, PUFFER, plattform::uhrzeit ()) || m_Wetter.ohneDaten () ? 1800 : 300);
		}
		if (modul::An (modul::Wetter) && m_Wetter.ort.da () && t >= nWarnung && (matrixdienst::Da () || hinweise::Gefragt ()) && plattform::uhrzeit ())	// die LED-Matrix-Uhr und die Kopfzeile zeigen sie
			nWarnung = t + (m_Warnungen.hole (m_HttpNetz, m_pNetzPuffer, PUFFER, m_Wetter.ort, plattform::uhrzeit ()) ? 900 : 300);
		if (modul::An (modul::Wetter) && m_Wetter.ort.da () && plattform::uhrzeit ()) Umgebungslauf (t);
		if (plattform::uhrzeit ()) Galaxielauf ();
		if (modul::An (modul::Zeitung) && plattform::uhrzeit ()) Zeitungslauf (t);
		if (modul::An (modul::Himmel) && plattform::uhrzeit ()) Himmelslauf (t);
		if (plattform::uhrzeit ()) lernen::Nachschlagen (m_HttpNetz, m_pNetzPuffer, PUFFER, t);
		CScheduler::Get ()->MsSleep (50);
	}
}

int CModulDienst::Warnungsliste (tafflyn::UhrWarnung *pZiel, int nMax) const
{
	return modul::An (modul::Wetter) ? m_Warnungen.gib (pZiel, nMax, m_Wetter.ort, plattform::uhrzeit ()) : -1;
}
unsigned CModulDienst::Himmel (u8 *pZiel) const
{
	tafflyn::Himmel h;
	if (!modul::An (modul::Wetter) || !m_Wetter.himmel (h, plattform::uhrzeit ())) return 0;
	if (modul::An (modul::Himmel) && m_Kp[0])		// „2.33“ in Zehnteln
	{
		const unsigned k = (m_Kp[0] - '0') * 10 + (m_Kp[1] == '.' && m_Kp[2] >= '0' && m_Kp[2] <= '9' ? m_Kp[2] - '0' : 0);
		if (k <= 90) h.kp = k;
	}
	h.packe (pZiel);
	return tafflyn::Himmel::kBytes;
}

void CModulDienst::Radiolauf (void)
{
	unsigned nSchau = 0;
	m_Radio.neuer = [] (void *p) -> bool { return ((CModulDienst *) p)->m_Taste != Keine; }, m_Radio.wer = this;
	while (1)
	{
		CScheduler::Get ()->MsSleep (50);
		const unsigned t = CTimer::Get ()->GetUptime ();
		CSprachDienst *pS = CSprachDienst::Get ();
		if (pS && strcmp (m_Radio.sonos, pS->Sonos ())) strcpy (m_Radio.sonos, pS->Sonos ()), nSchau = 0;
		CMusikDienst *pM = CMusikDienst::Get ();
		if (CMusikDienst::IstFremd (m_Radio.sonos))	// kein Sonos: Das macht der Musikdienst
		{
			const auto zeige = [&]
			{
				static Box b;
				static BoxStand s;
				using L = BoxStand::Lage;
				if (!pM || !pM->Zeige (m_Radio.sonos, &b, &s)) return m_Radio.zeige (Radio::Lage::Unbekannt, "", "", "Lautsprecher", -1, pM && pM->Sucht () ? "" : "Der Lautsprecher ist gerade nicht zu finden. Ist er eingeschaltet?");
				m_Radio.zeige (s.lage == L::Spielt ? Radio::Lage::Spielt : s.lage == L::Laedt ? Radio::Lage::Laedt : s.lage == L::Pause ? Radio::Lage::Pause : s.lage == L::Aus ? Radio::Lage::Aus : Radio::Lage::Unbekannt,
					       s.quelle, s.titel, b.name, b.laut, pM->Fehler ());
			};
			if (!modul::An (modul::Radio))
			{
				if (m_Radio.spielt () && pM) pM->Fern ("pause", m_Radio.sonos, 0), m_Radio.zeige (Radio::Lage::Aus, "", "", "", -1, "");
				m_Taste = Keine, m_nLaut = -1;
				continue;
			}
			const int nLaut = m_nLaut, nNr = m_nTaste;
			const TTaste w = m_Taste;
			m_nLaut = -1, m_Taste = Keine;
			if (!pM || (w == Keine && nLaut < 0 && (t < nSchau || t > m_nGesehen + 15))) continue;
			nSchau = t + 1;
			const int nAlt = m_Radio.nr ();
			if (nLaut >= 0) pM->Fern ("laut", m_Radio.sonos, nLaut);
			if (w == Spiele) pM->Fern ("sender", m_Radio.sonos, nNr);
			else if (w == Pause) pM->Fern ("pause", m_Radio.sonos, 0);
			else if (w == Weiter && m_Radio.n) pM->Fern ("sender", m_Radio.sonos, nAlt < 0 ? 0 : ((nAlt + nNr) % m_Radio.n + m_Radio.n) % m_Radio.n);
			else zeige ();
			continue;
		}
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
		if (m_Taste != Keine) nSchau = 0;	// schon wieder etwas Neues
		else if (w == Keine || !m_Radio.fehler ()[0]) m_Radio.schaue ();
		else nSchau = t + 20;	// der Grund soll stehen bleiben
	}
}

// ---------------------------------------------------------------- von der Seite
static int Zahl (const char *p, int nMax) { int v = 0; if (!*p) return -1; for (; *p; p++) if (*p < '0' || *p > '9' || (v = v * 10 + *p - '0') > nMax) return -1; return v; }

const char *CModulDienst::Schalten (const char *pName, boolean bAn)
{
	const char *pFehler = modul::Setzen (pName, bAn);
	if (*pFehler) return pFehler;
	CMeshDienst::Nachstarten ();
	CMusikDienst::Nachstarten ();
	CKinoDienst::Nachstarten ();
	if (bAn && !strcmp (pName, "wetter")) m_bWetterNeu = TRUE;
	return "";
}
const char *CModulDienst::Befehl (const char *pWas, const char *pForm, TFeld *pFeld)
{
	static const char Voll[] = "Die SD-Karte nimmt nichts an.", Nicht[] = "Das geht gerade nicht.", Aus[] = "Schalte das Modul zuerst ein.";
	char a[256], z[16];
	if (!strcmp (pWas, "schalten"))
	{
		if (!pFeld (pForm, "modul", a, sizeof a) || !pFeld (pForm, "an", z, sizeof z) || (strcmp (z, "0") && strcmp (z, "1"))) return Nicht;
		const char *pFehler = Schalten (a, *z == '1');
		if (!*pFehler) Geschaltet (a);
		return pFehler;
	}
	if (!strcmp (pWas, "ordnen")) return pFeld (pForm, "reihe", a, sizeof a) ? modul::Ordnen (a) : Nicht;
	if (!strcmp (pWas, "ansicht")) return pFeld (pForm, "seite", z, sizeof z) && pFeld (pForm, "teile", a, sizeof a) ? modul::Ansicht (z, a) : Nicht;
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
		if (strcmp (o.breite, m_Wetter.ort.breite) || strcmp (o.laenge, m_Wetter.ort.laenge)) DateiWeg (HEIMAT), m_Umgebung = Umgebung (), m_nUmgebung = 0;	// Landschaft, Märkte und Feste gehören zum alten Ort
		m_Wetter.vergiss (), m_Flug.vergiss (), m_nFlug = 0;
		m_Wetter.ort = o;
		Geaendert (&m_nOrtSeit, pForm, pFeld);
		m_bWetterNeu = TRUE;
		m_Suche = Nichts;
		m_bSucht = FALSE;
		return "";
	}
	if (!strcmp (pWas, "flug-schluessel"))	// leer = wieder ohne
	{
		if (!pFeld (pForm, "schluessel", a, sizeof a)) return Nicht;
		const char *pFehler = m_Flug.schluessel (a);
		if (*pFehler) return pFehler;
		m_nFlug = 0;
		return FlugSichern () ? "" : Voll;
	}
	if (!strcmp (pWas, "galaxie-an"))
	{
		if (!plattform::uhrzeit ()) return "Die Basis kennt die Uhrzeit noch nicht. Versuch es gleich noch einmal.";
		if (!pFeld (pForm, "einverstanden", z, sizeof z) || strcmp (z, "1")) return "Setz zuerst das Häkchen.";
		if (!pFeld (pForm, "gegend", a, sizeof a)) return Nicht;
		const char *pFehler = m_Galaxie.anzuenden (a, plattform::uhrzeit ());
		return *pFehler ? pFehler : GalaxieSichern () ? "" : Voll;
	}
	if (!strcmp (pWas, "galaxie-aus")) return m_Galaxie.loeschen (plattform::uhrzeit ()), GalaxieSichern () ? "" : Voll;
	if (!strcmp (pWas, "zeitung-neu"))
	{
		char Url[Zeitung::kUrl];
		if (!modul::An (modul::Zeitung)) return Aus;
		if (!pFeld (pForm, "url", a, sizeof a) || !Zeitung::adresse (a, Url, sizeof Url)) return "Das ist keine Adresse im Internet. Sie sieht aus wie www.zeitung.de.";
		const int i = m_Zeitung.neu (Url);
		if (i < 0) return i == -2 ? "Diese Zeitung hast du schon." : "Es gehen höchstens drei Zeitungen. Entferne zuerst eine.";
		m_nZeitung[i] = 0;
		if (!ZeitungSichern ()) return m_Zeitung.weg (i), Voll;
		return Geaendert (&m_nZeitungSeit, pForm, pFeld), "";
	}
	if (!strcmp (pWas, "zeitung-liste"))	// aus dem Abgleich: genau diese, mit Leerzeichen getrennt. Was nicht mehr hineinpasst, bleibt weg
	{
		static char l[Zeitung::kQuellen * Zeitung::kUrl + 1];
		static char Url[Zeitung::kQuellen][Zeitung::kUrl];
		if (!pFeld (pForm, "liste", l, sizeof l)) return Nicht;
		int n = 0;
		for (char *p = l, *e; p && *p && n < Zeitung::kQuellen; p = e)
		{
			e = strchr (p, ' ');
			if (e) *e++ = 0;
			if (Zeitung::adresse (p, Url[n], sizeof Url[n])) n++;
		}
		for (int i = m_Zeitung.n - 1; i >= 0; i--)
		{
			boolean bBleibt = FALSE;
			for (int k = 0; k < n; k++) if (!strcmp (m_Zeitung.quelle[i].url, Url[k])) bBleibt = TRUE;
			if (bBleibt) continue;
			m_Zeitung.weg (i);
			for (int k = i; k + 1 < Zeitung::kQuellen; k++) m_nZeitung[k] = m_nZeitung[k + 1];
		}
		for (int k = 0; k < n; k++) if (const int i = m_Zeitung.neu (Url[k]); i >= 0) m_nZeitung[i] = 0;
		if (!ZeitungSichern ()) return Voll;
		return Geaendert (&m_nZeitungSeit, pForm, pFeld), "";
	}
	if (!strcmp (pWas, "zeitung-weg"))
	{
		if (!pFeld (pForm, "url", a, sizeof a)) return Nicht;
		for (int i = 0; i < m_Zeitung.n; i++)
		{
			if (strcmp (m_Zeitung.quelle[i].url, a)) continue;
			m_Zeitung.weg (i);
			for (int k = i; k + 1 < Zeitung::kQuellen; k++) m_nZeitung[k] = m_nZeitung[k + 1];
			if (!ZeitungSichern ()) return Voll;
			return Geaendert (&m_nZeitungSeit, pForm, pFeld), "";
		}
		return "";
	}
	if (!strcmp (pWas, "sender-neu"))
	{
		Radio::Sender s;
		if (!pFeld (pForm, "name", s.name, sizeof s.name) || !s.name[0]) return "Der Name fehlt oder ist zu lang.";
		if (!pFeld (pForm, "url", s.url, sizeof s.url) || !Radio::taugt (s.name, s.url)) return "Die Adresse beginnt mit http:// oder https:// und hat keine Leerzeichen.";
		for (int i = 0; i < m_Radio.n; i++) if (!strcmp (m_Radio.sender[i].url, s.url)) return "Den Sender hast du schon.";
		if (m_Radio.n == Radio::kSender) return "Es gehen höchstens 12 Sender. Entferne zuerst einen.";
		if (!pFeld (pForm, "logo", s.logo, sizeof s.logo) || !senderbild::taugt (s.logo)) s.logo[0] = 0;
		if (!pFeld (pForm, "seite", s.seite, sizeof s.seite) || !senderbild::taugt (s.seite)) s.seite[0] = 0;
		m_Radio.sender[m_Radio.n++] = s;
		if (!SenderSichern ()) return m_Radio.n--, Voll;
		return Gemerkt (&m_nGleichSeit[GSender], 0), "";
	}
	if (!strcmp (pWas, "sender-bild"))	// Webcam von Hand, leer = wieder selbst suchen
	{
		char k[senderbild::kLang];
		if (!pFeld (pForm, "url", a, sizeof a) || !pFeld (pForm, "kam", k, sizeof k) || (k[0] && !senderbild::taugt (k))) return "Die Adresse beginnt mit http:// oder https:// und führt ins Internet.";
		for (int i = 0; i < m_Radio.n; i++)
			if (!strcmp (m_Radio.sender[i].url, a)) return strcpy (m_Radio.sender[i].kam, k), m_Radio.sender[i].stand = k[0] ? 3 : 0, SenderSichern () ? "" : Voll;
		return Nicht;
	}
	if (!strcmp (pWas, "funk"))		// Radio auf den Tafflyns
	{
		if (!CFunkRadio::Get () || !pFeld (pForm, "an", z, sizeof z)) return Nicht;
		return CFunkRadio::Get ()->Setzen (*z == '1', pFeld (pForm, "nr", a, 8) && a[0] ? Zahl (a, m_Radio.n - 1) : -1);
	}
	if (!strcmp (pWas, "sender-weg"))	// mit Adresse: Die Liste kann sich inzwischen verschoben haben
	{
		if (!pFeld (pForm, "url", a, sizeof a)) return Nicht;
		int i = 0;
		while (i < m_Radio.n && strcmp (m_Radio.sender[i].url, a)) i++;
		if (i == m_Radio.n) return "";
		for (m_Radio.n--; i < m_Radio.n; i++) m_Radio.sender[i] = m_Radio.sender[i + 1];
		if (!SenderSichern ()) return Voll;
		return Gemerkt (&m_nGleichSeit[GSender], 0), "";
	}
	const TTaste T = !strcmp (pWas, "spiele") ? Spiele : !strcmp (pWas, "pause") ? Pause : !strcmp (pWas, "weiter") ? Weiter : Keine;
	const boolean bLaut = !strcmp (pWas, "laut");
	if (T != Keine || bLaut)
	{
		if (!modul::An (modul::Radio)) return Aus;
		if (!m_Radio.sonos[0]) return "Wähle zuerst einen Lautsprecher aus.";
		if (T == Weiter)
		{
			const int n = pFeld (pForm, "zurueck", z, sizeof z) && *z == '1' ? -1 : 1;
			if (m_Taste == Spiele && m_Radio.n) return m_nTaste = (m_nTaste + n + m_Radio.n) % m_Radio.n, "";
			m_nTaste = m_Taste == Weiter ? m_nTaste + n : n;	// schnell hintereinander gedrückt: Jedes Mal zählt
		}
		if (T == Spiele && (!pFeld (pForm, "nr", z, sizeof z) || (m_nTaste = Zahl (z, m_Radio.n - 1)) < 0)) return Nicht;
		if (bLaut) return pFeld (pForm, "wert", z, sizeof z) && Zahl (z, 100) >= 0 ? m_nLaut = Zahl (z, 100), "" : Nicht;
		m_Taste = T;
		return "";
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
		if (m == modul::Himmel || m == modul::Nachschlagen) return TRUE;
		if (m == modul::Flug) return s_pIch->m_Wetter.ort.da ();
		if (m == modul::Zeitung) return s_pIch->m_Zeitung.n > 0;
		if (m == modul::Musik) return CMusikDienst::Get () && CMusikDienst::Get ()->Fertig ();
		if (m == modul::Kino) return CKinoDienst::Get () && CKinoDienst::Get ()->Fertig ();
		if (m >= modul::Mesh) return CMeshDienst::Get () && CMeshDienst::Get ()->Fertig (m);
		return CSprachDienst::Get () && CSprachDienst::Get ()->Fertig (m);
	});
	CString Reihe;
	modul::Reihe (&Reihe);
	s.f ("{\"uhr\":%u,\"module\":%s,\"reihe\":%s,\"wetter\":", (unsigned) plattform::uhrzeit (), (const char *) An, (const char *) Reihe);
	m_Wetter.json (s);
	if (modul::An (modul::Wetter) && (m_Umgebung.maerkte || m_Umgebung.feste)) s.f (",\"umgebung\":{"), m_Umgebung.json (s), s.f ("}");
	if (modul::An (modul::Zeitung)) s.f (",\"zeitung\":"), m_Zeitung.json (s, plattform::uhrzeit ());
	s.f (",\"radio\":");
	m_Radio.json (s);
	if (CFunkRadio::Get ()) s.f (",\"funk\":"), CFunkRadio::Get ()->Json (s);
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
		else s.f (",\"art\":"), s.text (m_Fund[i].art), s.f (",\"url\":"), s.text (m_Fund[i].s.url), s.f (",\"logo\":"), s.text (m_Fund[i].s.logo), s.f (",\"seite\":"), s.text (m_Fund[i].s.seite), s.f ("}");
	}
	s.f ("]}}");
	return s.passt () ? s.n : 0;
}
