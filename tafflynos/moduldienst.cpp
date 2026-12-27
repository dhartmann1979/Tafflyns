// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
#include "musikdienst.h"
#include "moduldienst.h"
#include "funkradio.h"
#include "datenbank.h"
#include "kernel.h"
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
#define SEITE 0x180000				// so groß darf die Webseite eines Senders sein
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
	m_Radio (m_HttpHeim, m_pHeimPuffer, PUFFER), m_bWetterNeu (FALSE), m_Suche (Nichts), m_bSucht (FALSE), m_SuchText (), m_SuchFehler (), m_nFunde (0),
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
	static char t[14000];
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
	new CRadioDienst (this);
	unsigned nWetter = 0, nSuche = 0, nBild = 0;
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
		if (modul::An (modul::Wetter) && m_Wetter.ort.da () && (m_bWetterNeu || t >= nWetter) && plattform::uhrzeit ())
		{
			m_bWetterNeu = FALSE;
			nWetter = t + (m_Wetter.hole (m_HttpNetz, m_pNetzPuffer, PUFFER, plattform::uhrzeit ()) || m_Wetter.ohneDaten () ? 1800 : 300);
		}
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
		if (!pFeld (pForm, "logo", s.logo, sizeof s.logo) || !senderbild::taugt (s.logo)) s.logo[0] = 0;
		if (!pFeld (pForm, "seite", s.seite, sizeof s.seite) || !senderbild::taugt (s.seite)) s.seite[0] = 0;
		m_Radio.sender[m_Radio.n++] = s;
		return SenderSichern () ? "" : (m_Radio.n--, Voll);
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
