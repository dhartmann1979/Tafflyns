// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
#include "nasdienst.h"
#include "datenbank.h"
#include "zustand.h"
#include <circle/logger.h>
#include <circle/sched/scheduler.h>
#include <circle/timer.h>
#include <circle/util.h>
#include <fatfs/ff.h>

#define DATEI "SD:/musik.db"
#define GEMERKT "SD:/module/nas.txt"
static const char Von[] = "nas";
CNasDienst *CNasDienst::s_pIch = 0;

CNasDienst::CNasDienst (CNetSubSystem *pNetz)
:	CTask (0x10000), m_pNetz (pNetz), m_Leitung (pNetz), m_Smb (m_Leitung), m_Leser (m_Smb, m_Sammlung, datenbank::Auf), m_Pfad (), m_bAn (FALSE), m_bLiest (FALSE), m_bJetzt (FALSE), m_nFassung (1), m_nLieder (0), m_nAlben (0), m_nWeg (0),
	m_nNaechste (0), m_Fehler ()
{
	SetName (Von);
	s_pIch = this;
}
void CNasDienst::Oeffnen (void)
{
	datenbank::Rufe ([&] {
		if (m_Sammlung.oeffne (DATEI)) return;
		f_unlink (DATEI), f_unlink (DATEI "-journal");		// Das Verzeichnis lässt sich jederzeit neu einlesen
		if (!m_Sammlung.oeffne (DATEI)) CLogger::Get ()->Write (Von, LogWarning, "Verzeichnis laesst sich nicht anlegen");
	});
	Zaehlen ();
}
void CNasDienst::Leeren (void)
{
	datenbank::Rufe ([&] { m_Sammlung.schliesse (); });
	f_unlink (DATEI), f_unlink (DATEI "-journal");
	Oeffnen ();
}
void CNasDienst::Zaehlen (void)
{
	datenbank::Rufe ([&] { m_nLieder = m_Sammlung.lieder (), m_nAlben = m_Sammlung.alben (), m_nWeg = m_Sammlung.verborgen (); });
	m_nFassung++;
}
boolean CNasDienst::Merken (void)
{
	CString T;
	T.Format ("%s\n%s\n%s\n%s\n", m_Pfad, m_Ziel.nutzer, m_Ziel.passwort, m_Ziel.cifs ? "1" : "");
	return DateiSchreiben (GEMERKT, (const char *) T, T.GetLength ());
}
void CNasDienst::Anhalten (void)
{
	m_bJetzt = FALSE;
	while (m_bLiest) m_Leser.halt = true, CScheduler::Get ()->MsSleep (50);
}
void CNasDienst::Run (void)
{
	static char t[600];
	t[DateiLesen (GEMERKT, t, sizeof t - 1)] = 0;
	char *f[4] = {t, 0, 0, 0}, *p = t;
	for (int k = 1; *p; p++) if (*p == '\n') { *p = 0; if (k < 4) f[k++] = p + 1; }
	if (f[2] && m_Ziel.lies (f[0])) kopiere (m_Pfad, sizeof m_Pfad, f[0]), kopiere (m_Ziel.nutzer, sizeof m_Ziel.nutzer, f[1]), kopiere (m_Ziel.passwort, sizeof m_Ziel.passwort, f[2]), m_Ziel.cifs = f[3] && *f[3] == '1', m_bAn = TRUE;
	Oeffnen ();
	m_nNaechste = CTimer::Get ()->GetUptime () + 180;		// nach dem Start einmal nachsehen, dann jede Nacht
	unsigned nFassung = 0;
	while (1)
	{
		CScheduler::Get ()->MsSleep (500);
		if (!m_bAn || !modul::An (modul::Musik)) continue;
		if (!m_bJetzt && CTimer::Get ()->GetUptime () < m_nNaechste) continue;
		m_bLiest = TRUE, m_bJetzt = FALSE;
		static SmbZiel z;
		z = m_Ziel;
		const boolean bGut = m_Leser.laufe (z);
		if (!m_Leser.halt) kopiere (m_Fehler, sizeof m_Fehler, bGut ? "" : m_Leser.fehler ());
		if (bGut) CLogger::Get ()->Write (Von, LogNotice, "%u Lieder, %u davon neu gelesen", m_Leser.gelesen, m_Leser.neu);
		if (m_Leser.neu || bGut || nFassung != m_Leser.fassung) nFassung = m_Leser.fassung, Zaehlen ();
		m_bLiest = FALSE;
		// Um halb fünf nachts. Ging es schief, in einer Stunde noch einmal
		const u32 nUhr = CTimer::Get ()->GetUniversalTime (), o = nUhr > 1780000000 ? Wetter::ortszeit (nUhr) % 86400 : 0;
		const unsigned nBis = (16200 + 86400 - o) % 86400;
		m_nNaechste = CTimer::Get ()->GetUptime () + (!bGut ? 3600 : nBis < 3600 ? nBis + 86400 : nBis);
	}
}

const char *CNasDienst::Befehl (const char *pWas, const char *pForm, TFeld *pFeld)
{
	static const char Nicht[] = "Das geht gerade nicht.", Voll[] = "Die SD-Karte nimmt nichts an.";
	if (!strcmp (pWas, "nas-lesen")) { if (!m_bAn) return Nicht; if (!m_bLiest) m_bJetzt = TRUE; return ""; }
	if (!strcmp (pWas, "nas-alle-zeigen"))
	{
		boolean b = FALSE;
		if (!m_bAn) return Nicht;
		Anhalten ();		// Was schon durch ist, käme sonst erst in der Nacht wieder
		datenbank::Rufe ([&] { b = m_Sammlung.zeigeAlle (); });
		m_nFassung++, m_bJetzt = TRUE;
		return b ? "" : Voll;
	}
	const boolean bAlben = !strcmp (pWas, "nas-alben-weg");
	if (bAlben || !strcmp (pWas, "nas-lieder-weg"))	// nur aus der Sammlung, auf der NAS bleibt alles
	{
		static const unsigned MAX = 64;
		char T[MAX * 9 + 1];
		uint32_t M[MAX];
		boolean b = FALSE;
		const int n = m_bAn && pFeld (pForm, "ids", T, sizeof T) ? kennungen (T, M, MAX) : 0;
		if (!n) return Nicht;
		datenbank::Rufe ([&] { b = m_Sammlung.verbirg ((uint32_t *) M, n, bAlben); });
		Zaehlen ();
		return b ? "" : Voll;
	}
	if (!strcmp (pWas, "nas-weg"))
	{
		m_bAn = FALSE;
		Anhalten ();
		m_Ziel = SmbZiel (), m_Pfad[0] = m_Fehler[0] = 0;
		datenbank::Loeschen (GEMERKT);
		Leeren ();
		return "";
	}
	if (strcmp (pWas, "nas")) return Nicht;
	static boolean s_bPrueft;
	static char Pfad[sizeof m_Pfad], Wort[64], Fehler[200];
	static SmbZiel Z;
	if (s_bPrueft) return "Einen Moment, ich prüfe schon einen Zugang.";
	Z = SmbZiel ();
	if (!pFeld (pForm, "pfad", Pfad, sizeof Pfad) || !Z.lies (Pfad)) return "So sieht der Ordner aus: //192.168.178.20/musik";
	if (!pFeld (pForm, "nutzer", Z.nutzer, sizeof Z.nutzer) || !pFeld (pForm, "passwort", Wort, sizeof Wort)) return "Benutzer und Passwort haben höchstens 63 Zeichen.";
	char Alt[4];
	Z.cifs = pFeld (pForm, "cifs", Alt, sizeof Alt) && Alt[0] == '1';
	const char *const A[] = {Pfad, Z.nutzer, Wort};
	for (const char *q : A) for (; *q; q++) if ((u8) *q < 32) return "In den Angaben steht ein Zeichen, das nicht geht.";
	// Das alte Passwort bleibt nur für denselben Benutzer auf demselben Gerät: Sonst käme man mit einer anderen Adresse daran
	const boolean bAlt = !Wort[0] && Z.nutzer[0] && !strcmp (Z.nutzer, m_Ziel.nutzer) && !strcasecmp (Z.host, m_Ziel.host);
	strcpy (Z.passwort, bAlt ? m_Ziel.passwort : Wort);
	s_bPrueft = TRUE;
	Fehler[0] = 0;
	{
		CModemLeitung *pL = new CModemLeitung (m_pNetz);
		Smb *pS = new Smb (*pL);
		Smb::Datei D;
		if (!pS->verbinde (Z) || !pS->oeffne (Z.ordner, &D, true)) pS->meldung (Fehler, sizeof Fehler);
		else pS->schliesse (D);
		delete pS;
		delete pL;
	}
	if (!Fehler[0])
	{
		const boolean bNeu = strcasecmp (Z.host, m_Ziel.host) || strcmp (Z.freigabe, m_Ziel.freigabe) || strcmp (Z.ordner, m_Ziel.ordner);
		m_bAn = FALSE;
		Anhalten ();
		m_Ziel = Z;
		strcpy (m_Pfad, Pfad);
		m_Fehler[0] = 0;
		if (bNeu) Leeren ();
		m_bAn = m_bJetzt = TRUE;
		if (!Merken ()) strcpy (Fehler, "Die SD-Karte nimmt nichts an.");
	}
	s_bPrueft = FALSE;
	return Fehler;
}
void CNasDienst::Stand (Schreiber &s)
{
	const char *pName = m_Ziel.freigabe;
	for (const char *q = m_Ziel.ordner; *q; q++) if (q == m_Ziel.ordner) pName = q; else if (*q == '/' && q[1]) pName = q + 1;
	const boolean bLiest = m_bAn && (m_bLiest || m_bJetzt);
	s.f ("{\"lage\":\"%s\",\"name\":", !m_bAn ? "aus" : bLiest ? "liest" : m_Fehler[0] ? "fehler" : "da"), s.text (pName);
	s.f (",\"pfad\":"), s.text (m_Pfad), s.f (",\"nutzer\":"), s.text (m_Ziel.nutzer), s.f (",\"text\":"), s.text (m_Fehler);
	s.f (",\"lieder\":%u,\"alben\":%u,\"weg\":%u,\"gelesen\":%u,\"fassung\":%u,\"smb1\":%u,\"cifs\":%u}", m_nLieder, m_nAlben, m_nWeg, m_bLiest ? (unsigned) m_Leser.gelesen : m_nLieder, m_nFassung + m_Leser.fassung, m_bAn && m_Smb.alt () ? 1 : 0, m_Ziel.cifs ? 1 : 0);
}

// ---------------------------------------------------------------- Nachschlagen
unsigned CNasDienst::Alben (u32 nAb, char *pZiel, unsigned nMax)
{
	Schreiber s{pZiel, nMax};
	s.f ("{\"fassung\":%u,", m_nFassung + m_Leser.fassung);
	datenbank::Rufe ([&] { m_Sammlung.albenJson (s, nAb); });
	s.f ("}");
	return s.passt () ? s.n : 0;
}
unsigned CNasDienst::Lieder (const char *pSuche, u32 nAlbum, char *pZiel, unsigned nMax)
{
	Schreiber s{pZiel, nMax};
	s.f ("{\"lieder\":");
	datenbank::Rufe ([&] { if (pSuche) m_Sammlung.sucheJson (s, pSuche); else m_Sammlung.albumJson (s, nAlbum); });
	s.f ("}");
	return s.passt () ? s.n : 0;
}
boolean CNasDienst::Lied (u32 nId, Sammlung::Lied *pZiel) { boolean b = FALSE; if (m_bAn) datenbank::Rufe ([&] { b = m_Sammlung.lied (nId, pZiel); }); return b; }
unsigned CNasDienst::Album (u32 nAlbum, u32 *pZiel, unsigned nMax) { unsigned n = 0; datenbank::Rufe ([&] { n = m_Sammlung.album (nAlbum, (uint32_t *) pZiel, nMax); }); return n; }
unsigned CNasDienst::Zufall (u32 *pZiel, unsigned nMax) { unsigned n = 0; if (nMax) datenbank::Rufe ([&] { n = m_Sammlung.zufaellig ((uint32_t *) pZiel, nMax); }); return n; }
u8 *CNasDienst::Cover (u32 nAlbum, unsigned *pLaenge, boolean *pPng)
{
	u8 *p = 0;
	datenbank::Rufe ([&] {
		bool bPng = false;
		const uint32_t n = m_Sammlung.cover (nAlbum, 0, 0, &bPng);
		if (!n || !(p = new u8[n])) return;
		if (m_Sammlung.cover (nAlbum, p, n, &bPng) != n) delete [] p, p = 0;
		*pLaenge = n, *pPng = bPng;
	});
	return p;
}

// Eine Datei auf der NAS mit eigener Verbindung. Reißt sie ab, verbindet sie sich einmal neu und liest dort weiter
class CNasDatei : public Quelle
{
public:
	CNasDatei (CNetSubSystem *pNetz, const SmbZiel &rZiel) : m_Leitung (pNetz), m_Smb (m_Leitung), m_Quelle (m_Smb), m_Ziel (rZiel) {}
	boolean Auf (const char *pPfad)
	{
		CString P (m_Ziel.ordner);
		if (m_Ziel.ordner[0]) P.Append ("/");
		P.Append (pPfad);
		if (P.GetLength () >= sizeof m_Pfad) return FALSE;
		strcpy (m_Pfad, P);
		if (!m_Smb.verbinde (m_Ziel) || !m_Quelle.auf (m_Pfad)) return FALSE;
		groesse = m_Quelle.groesse;
		return TRUE;
	}
	size_t lies (uint32_t ab, void *z, size_t n) override
	{
		size_t k = m_Quelle.lies (ab, z, n);
		if (!m_Quelle.abgerissen ()) return k;
		CScheduler::Get ()->MsSleep (500);
		if (!m_Smb.verbinde (m_Ziel) || !m_Quelle.auf (m_Pfad) || m_Quelle.groesse != groesse) return k;
		return k + m_Quelle.lies (ab + k, (u8 *) z + k, n - k);
	}
private:
	CModemLeitung m_Leitung;
	Smb m_Smb;
	NasQuelle m_Quelle;
	SmbZiel m_Ziel;
	char m_Pfad[820];
};
Quelle *CNasDienst::Oeffne (const Sammlung::Lied &rLied)
{
	CNasDatei *p = new CNasDatei (m_pNetz, m_Ziel);
	if (p->Auf (rLied.pfad)) return p;
	delete p;
	return 0;
}
