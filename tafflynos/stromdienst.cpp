// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
#include "stromdienst.h"
#include "zustand.h"
#include <circle/sched/scheduler.h>
#include <circle/timer.h>
#include <circle/util.h>

#define SPOTIFY "SD:/module/spotify.txt"
#define YOUTUBE "SD:/module/youtube.txt"
#define PUFFER 0x20000
#define AUSGABE 40000
CStromDienst *CStromDienst::s_pIch = 0;

CStromDienst::CStromDienst (CNetSubSystem *pNetz)
:	CTask (0x10000), m_Leitung (pNetz), m_Http (m_Leitung), m_pPuffer (0), m_Spotify (m_Http, m_pPuffer, PUFFER), m_nLage (Belegt), m_Fehler (), m_Verloren (), m_pAus (0), m_nAus (0), m_nGesehen (0), m_nGebraucht (0)
{
	SetName ("streaming");
	s_pIch = this;
}
boolean CStromDienst::Puffer (void)
{
	m_nGebraucht = CTimer::Get ()->GetUptime ();
	if (!m_pPuffer) m_Spotify.puffer (m_pPuffer = new char[PUFFER]);
	if (!m_pAus && (m_pAus = new char[AUSGABE])) m_pAus[0] = 0;
	return m_pPuffer && m_pAus;
}
void CStromDienst::Merken (void)
{
	if (!m_Spotify.neu || !Puffer ()) return;
	Schreiber s{m_pPuffer, PUFFER};
	if (m_Spotify.neu && m_Spotify.merke (s)) DateiSchreiben (SPOTIFY, s.z, s.n), m_Spotify.neu = false;
}
void CStromDienst::Tun (void)
{
	const auto ist = [&] (const char *p) { return !strcmp (m_Was, p); };
	if (!Puffer ()) { strcpy (m_Fehler, "Der Speicher reicht nicht."); return; }
	Schreiber s{m_pAus, AUSGABE};
	m_pAus[0] = m_Fehler[0] = 0;
	boolean bGut = FALSE;
	if (ist ("yt-neu"))
	{
		static YouTube::Link L;
		L = YouTube::Link ();
		if (!YouTube::lies (m_A, L.id, sizeof L.id)) { strcpy (m_Fehler, "Das ist kein Link zu einem Lied, einem Album oder einer Playlist bei YouTube Music."); return; }
		for (int i = 0; i < m_YouTube.n; i++) if (!strcmp (m_YouTube.l[i].id, L.id)) { strcpy (m_Fehler, "Diesen Link gibt es hier schon."); return; }
		if (m_YouTube.n == YouTube::kMax) { strcpy (m_Fehler, "Es passen höchstens 60 Links hinein."); return; }
		kopiere (L.name, sizeof L.name, m_B);
		YouTube::frage (m_Http, m_pPuffer, PUFFER, &L);
		if (!L.name[0]) { strcpy (m_Fehler, "YouTube nennt dazu keinen Namen. Ist die Playlist öffentlich? Trag sonst selbst einen Namen ein."); return; }
		m_YouTube.l[m_YouTube.n++] = L;
		Schreiber m{m_pPuffer, PUFFER};
		if (!m_YouTube.merke (m) || !DateiSchreiben (YOUTUBE, m.z, m.n)) strcpy (m_Fehler, "Die SD-Karte nimmt nichts an.");
		return;
	}
	if (ist ("sp-code")) bGut = m_Spotify.code (m_A) && (m_Verloren[0] = 0, m_Spotify.schaue (), TRUE);
	else if (ist ("sp-tu")) { bGut = m_Spotify.tu (m_A); if (bGut && strcmp (m_A, "pause")) CScheduler::Get ()->MsSleep (400), m_Spotify.schaue (); }
	else if (ist ("sp-spiele")) bGut = m_Spotify.spiele (m_A);
	else if (ist ("sp-geraet")) bGut = m_Spotify.nimm (m_A, m_B);
	else if (ist ("sp-listen")) bGut = m_Spotify.listen (s);
	else if (ist ("sp-suche")) bGut = m_Spotify.suche (m_A, s);
	else if (ist ("sp-geraete")) bGut = m_Spotify.geraete (s);
	if (!bGut || !s.passt ()) kopiere (m_Fehler, sizeof m_Fehler, m_Spotify.fehler ()[0] ? m_Spotify.fehler () : "Das geht gerade nicht."), m_pAus[0] = 0;
	Merken ();
}
void CStromDienst::Run (void)
{
	const unsigned MAX = YouTube::kMax * 330;
	char *t = new char[MAX];
	t[DateiLesen (SPOTIFY, t, 2000)] = 0;
	m_Spotify.lade (t);
	t[DateiLesen (YOUTUBE, t, MAX - 1)] = 0;
	m_YouTube.lade (t);
	delete [] t;
	m_nLage = Frei;
	unsigned nSchau = 0;
	while (1)
	{
		CScheduler::Get ()->MsSleep (30);
		if (m_nLage == Wartet) { Tun (); m_nLage = Fertig; nSchau = CTimer::Get ()->GetUptime () + 4; continue; }
		const unsigned n = CTimer::Get ()->GetUptime ();
		if (m_nLage == Frei && m_pPuffer && n > m_nGebraucht + 15) m_Spotify.puffer (0), delete [] m_pPuffer, delete [] m_pAus, m_pPuffer = m_pAus = 0;
		if (m_nLage != Frei || !m_Spotify.da () || !modul::An (modul::Musik) || !m_nGesehen || n > m_nGesehen + 12 || n < nSchau) continue;
		if (!Puffer ()) { nSchau = n + 30; continue; }
		m_nLage = Belegt;
		nSchau = CTimer::Get ()->GetUptime () + (m_Spotify.schaue () ? 5 : 30);
		if (!m_Spotify.da ()) kopiere (m_Verloren, sizeof m_Verloren, m_Spotify.fehler ());
		Merken ();
		m_nLage = Frei;
	}
}
// Aus der Aufgabe eines Besuchers der Seite. Einer nach dem anderen
const char *CStromDienst::Rufe (const char *pWas, const char *pA, const char *pB, char *pZiel, unsigned nMax)
{
	static char Fehler[sizeof m_Fehler];
	static const char Voll[] = "Einen Moment, ich frage noch nach.";
	if (strlen (pA) >= sizeof m_A) return "Diese Angabe ist zu lang.";
	const unsigned nAb = CTimer::Get ()->GetTicks ();
	while (m_nLage != Frei) { if (CTimer::Get ()->GetTicks () - nAb > 20 * HZ) return Voll; CScheduler::Get ()->MsSleep (20); }
	m_nLage = Belegt;
	strcpy (m_Was, pWas), strcpy (m_A, pA), kopiere (m_B, sizeof m_B, pB);
	m_nLage = Wartet;
	while (m_nLage != Fertig) CScheduler::Get ()->MsSleep (20);
	strcpy (Fehler, m_Fehler);
	if (pZiel) kopiere (pZiel, nMax, m_pAus ? m_pAus : "");
	m_nLage = Frei;
	return Fehler;
}
const char *CStromDienst::Befehl (const char *pWas, const char *pForm, TFeld *pFeld, char *pAntwort)
{
	static const char Nicht[] = "Das geht gerade nicht.";
	char b[80];
	const auto ist = [&] (const char *p) { return !strcmp (pWas, p); };
	b[0] = 0;
	if (ist ("sp-start")) return pFeld (pForm, "kennung", b, sizeof b) && m_Spotify.anmeldung (b, pAntwort, 512) ? "" : m_Spotify.fehler ();
	if (ist ("sp-aus")) { while (m_nLage != Frei) CScheduler::Get ()->MsSleep (20); m_nLage = Belegt; m_Spotify.vergiss (), m_Verloren[0] = 0; Merken (); m_nLage = Frei; return ""; }
	if (ist ("yt-weg"))
	{
		const int n = pFeld (pForm, "nr", b, sizeof b) && *b >= '0' && *b <= '9' ? atoi (b) : -1;
		if (n < 0 || n >= m_YouTube.n || m_nLage != Frei || !Puffer ()) return Nicht;
		m_nLage = Belegt;
		m_YouTube.n--;
		for (int i = n; i < m_YouTube.n; i++) m_YouTube.l[i] = m_YouTube.l[i + 1];
		Schreiber s{m_pPuffer, PUFFER};
		const boolean bGut = m_YouTube.merke (s) && DateiSchreiben (YOUTUBE, s.z, s.n);
		m_nLage = Frei;
		return bGut ? "" : "Die SD-Karte nimmt nichts an.";
	}
	static const struct { const char *pWas, *pA, *pB; } F[] = {{"sp-code", "adresse", 0}, {"sp-tu", "was", 0}, {"sp-spiele", "uri", 0}, {"sp-geraet", "id", "name"}, {"yt-neu", "link", "name"}};
	for (const auto &f : F)
	{
		if (!ist (f.pWas)) continue;
		char *a = new char[sizeof m_A];
		const char *r = pFeld (pForm, f.pA, a, sizeof m_A) && (!f.pB || pFeld (pForm, f.pB, b, sizeof b)) ? Rufe (pWas, a, b, 0, 0) : "Diese Angabe fehlt oder ist zu lang.";
		delete [] a;
		return r;
	}
	return Nicht;
}
unsigned CStromDienst::Auskunft (const char *pWas, const char *pSuche, char *pZiel, unsigned nMax)
{
	if (nMax < AUSGABE + 300) return 0;
	strcpy (pZiel, "{\"l\":");
	const char *f = Rufe (pWas, pSuche, "", pZiel + 5, nMax - 300);
	Schreiber s{pZiel, nMax};
	s.n = strlen (pZiel);
	if (*f) s.n = 0, s.f ("{\"l\":[],\"fehler\":"), s.text (f);
	s.f ("}");
	return s.n;
}
void CStromDienst::Stand (Schreiber &s)
{
	m_nGesehen = CTimer::Get ()->GetUptime ();
	const Spotify::Stand &t = m_Spotify.stand;
	s.f (",\"sp\":{\"lage\":\"%s\",\"text\":", m_Spotify.da () ? "da" : m_Verloren[0] ? "fehler" : "aus"), s.text (m_Verloren);
	s.f (",\"spielt\":%s,\"titel\":", t.spielt ? "true" : "false"), s.text (t.titel), s.f (",\"kuenstler\":"), s.text (t.kuenstler), s.f (",\"bild\":"), s.text (t.bild);
	s.f (",\"geraet\":"), s.text (m_Spotify.geraetName), s.f (",\"kennung\":"), s.text (m_Spotify.kennung), s.f ("},\"yt\":[");
	for (int i = 0; i < m_YouTube.n; i++)
	{
		const YouTube::Link &l = m_YouTube.l[i];
		s.f ("%s{\"n\":", i ? "," : ""), s.text (l.name), s.f (",\"k\":"), s.text (l.art), s.f (",\"l\":"), s.text (l.id), s.f (",\"bild\":"), s.text (l.bild), s.f ("}");
	}
	s.f ("]");
}
