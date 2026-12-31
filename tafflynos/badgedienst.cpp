// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
#include "badgedienst.h"
#include "aktualisieren.h"
#include "bluetoothchip.h"
#include "bruecke.h"
#include "hinweise.h"
#include "module/badgefunk.h"
#include "module/badgeruf.h"
#include "module/wetter.h"
#include "moduldienst.h"
#include "uhrdienst.h"
#include "updateliste.h"
#include "zustand.h"
#include <circle/logger.h>
#include <circle/sched/scheduler.h>
#include <circle/sched/task.h>
#include <circle/timer.h>
#include <circle/util.h>
#include <fatfs/ff.h>

#define BADGES "SD:/module/badges"	// unsere Badges mit ihrem letzten Stand, darf in Datenbank und Sicherungen
#define BUENDE "SD:/module/badgebund"	// Schlüssel der gekoppelten. Eigene Datei, damit die der Badges bleibt, wie sie ist
namespace badgedienst
{
static const char Von[] = "badge";
static const unsigned PLATZ = 0x130000, OFFEN = 20;	// größte Datei. So viele Sekunden nach der letzten Abfrage geht Bluetooth aus
static const unsigned SCHAU = 60, SUCHT_FERN = 50;	// Sekunden: so oft nach den Badges sehen, mit offener Startseite (sonst SchauPause). So lange für einen Auftrag suchen
enum TLage { Ruhe, Sucht, Verbindet, Verbunden, SpieltEsAuf };	// kennt badge.js
enum TAuftrag { Nichts, Suchen, Verbinden, Aufspielen, Einstellen, Trennen, Neustart, Aus, Koppeln, Loesen };

// Ein Badge, das diese Basis kennt. So liegt es auch auf der SD-Karte
struct TBekannt
{
	u32 nNr;				// Nummer der Kapsel, zugleich die Kennung auf der Startseite. 0 = kennt „s“ noch nicht
	u8 Adresse[6], nAkku, nLaedt;
	char Name[25], Fassung[4];
	u8 nStand, Stand[Badgeruf::kStandMax], nFrei[2];
	u32 nZeit;				// Uhrzeit des Stands, 0 = noch keiner
	boolean Bewohnt (void) const { return nStand > 36 && Stand[0] & 1; }
};
enum { KENNEN = 8, MAGISCH = 0x31474442 };
struct TBuch { u32 nMagisch, nZahl; TBekannt B[KENNEN]; };
struct TBund { u32 nMagisch, nIch; struct { u32 nNr; u8 Key[32]; } B[KENNEN]; };	// nIch: Nummer dieser Basis, nNr: der Kapsel, 0 = frei
enum { BUNDMAGISCH = 0x31444E42 };
static const char Fremdes[] = "Dieses Badge gehört zu einer anderen Basis. Kopple es zuerst mit dieser hier.";
struct TFern { unsigned nNr, nSeit; u32 nID; u8 nArt, nLage; boolean bFertig; const char *pText; };	// Lagen wie CBruecke::FernFertig

static uint32_t Ms (void) { return CTimer::GetClockTicks64 () / 1000; }

static Badgefunk *s_pFunk;		// 0 = kein Bluetooth in diesem Rechner
static void VomFunk (const uint8_t *p, unsigned n);
// Bedient den Funkchip. Eigene Aufgabe, denn der Badgeruf wartet in seiner auf Antworten
class CBadgefunk : public CTask
{
public:
	CBadgefunk (void) : CTask (0x8000) { SetName ("bluetooth"); }
	void Run (void) override
	{
		for (unsigned i = 0; ; i++)
		{
			s_pFunk->lauf ();
			if (i % 200 == 0 && bluetoothchip::NachtragNeu ()) s_pFunk->neustart ();
			CScheduler::Get ()->MsSleep (s_pFunk->ruht () ? 50 : 5);
		}
	}
};

class CBadge : public CTask
{
public:
	CBadge (void) : CTask (0x10000), m_Ruf (Umwelt ()) { SetName (Von); }
	void Run (void) override;

	Badgeruf m_Ruf;
	TLage m_Lage = Ruhe;
	volatile TAuftrag m_Auftrag = Nichts;
	u8 m_Wert[4] = {}, m_Adresse[6] = {};
	const char *m_pText = "", *m_pGut = "";
	char m_Fehler[640] = "";
	Badgeruf::Stand m_Stand = {};
	boolean m_bStand = FALSE;
	unsigned m_nGefragt = 0, m_nGelesen = 0, m_nErzaehlt = 0, m_nDatei = 0;	// Sekunden seit dem Start. m_nDatei: So lang ist die Firmware in m_pDatei
	u8 *m_pDatei = 0;
	CString m_Fassung;			// die neueste auf GitHub, leer = noch nicht nachgesehen

	TBuch m_Buch = {MAGISCH, 0, {}};
	unsigned m_nSeite = 0, m_nGeschaut = 0, m_nHalten = 0, m_nGesichert = 0, m_nFern = 0, m_nEile = 0;	// Sekunden: Startseite zuletzt offen, zuletzt nachgesehen, Verbindung halten bis
	u32 m_nEilig = 0;			// dieses Tafflyn sieht sich gerade jemand an
	boolean m_bBuchNeu = FALSE;
	TBund m_Buende = {};
	Badgeruf::Bund m_Bund = Badgeruf::Bund::ZuAlt;	// zum verbundenen Badge
	u8 m_Pech[6] = {};			// bei diesem Badge ging das letzte Aufspielen schief, m_PechText
	char m_PechText[256] = "";
	unsigned m_nArchiv = 0;
	TFern m_Fern[4] = {};

	TBekannt *Kennt (u32 nID) { for (unsigned i = 0; i < m_Buch.nZahl; i++) if (nID && m_Buch.B[i].nNr == nID) return &m_Buch.B[i]; return 0; }
	TBekannt *Kennt (const u8 *pAdresse) { for (unsigned i = 0; i < m_Buch.nZahl; i++) if (!memcmp (m_Buch.B[i].Adresse, pAdresse, 6)) return &m_Buch.B[i]; return 0; }
	void Nachsehen (void);
	const Badgeruf::Fund *Gemeint (void) const;
	void Sag (const char *pFehler, const char *pGut = "");

private:
	const char *DateiHolen (void);
	void Lesen (void);
	const char *Oeffnen (const Badgeruf::Fund *f);
	void Merken (void);
	void Erzaehlen (void);
	u32 Nummer (void) const { const u8 *s = m_Stand.s; return m_Stand.lesbar && m_Stand.sn >= 36 ? s[25] | s[26] << 8 | s[27] << 16 | (u32) s[28] << 24 : 0; }
	u8 *Schluessel (u32 nNr) { for (auto &x : m_Buende.B) if (nNr && x.nNr == nNr) return x.Key; return 0; }
	void Gruessen (void);
	const char *Binden (void);
	unsigned SchauPause (void) const;
	void Schauen (void);
	void Fernauftrag (TFern &F);
	static Badgeumwelt Umwelt (void)
	{
		return {Ms, [] (unsigned n) { CScheduler::Get ()->MsSleep (n); }, [] (const uint8_t *p, unsigned n) { if (s_pFunk) s_pFunk->empfangen (p, n); },
			[] () -> bool { return s_pFunk != 0; }, [] (uint8_t *p, unsigned n) { ZufallsBytes (p, n); }};
	}
};
static CBadge *s_p;

void CBadge::Sag (const char *pFehler, const char *pGut)
{
	strncpy (m_Fehler, pFehler, sizeof m_Fehler - 1);
	if (!strncmp (pFehler, "Bluetooth startet", 17) && *bluetoothchip::Befund ())	// steht mit in der Meldung: Ein Bild davon genügt zum Suchen
	{
		CString T;
		T.Format ("%s Befund: %s", pFehler, bluetoothchip::Befund ());
		strncpy (m_Fehler, T, sizeof m_Fehler - 1);
	}
	else if (*pFehler && s_pFunk && *s_pFunk->befund ())		// ebenso, woran das Verbinden scheiterte
	{
		CString T;
		T.Format ("%s Befund: %s%s, Start %c, %s", pFehler, s_pFunk->chip ().chip (), s_pFunk->chip ().zusatzGeladen () ? "" : " ohne Nachtrag", s_pFunk->chip ().startart (), s_pFunk->befund ());
		strncpy (m_Fehler, T, sizeof m_Fehler - 1);
	}
	m_pGut = *pFehler ? "" : pGut;
	if (*pFehler) CLogger::Get ()->Write (Von, LogWarning, "%s", m_Fehler);
}
const Badgeruf::Fund *CBadge::Gemeint (void) const
{
	const Badgeruf::Fund *f;
	for (unsigned n = m_Ruf.funde (f); n--; f++) if (!memcmp (f->adresse, m_Adresse, 6)) return f;
	return 0;
}
void CBadge::Nachsehen (void) { m_Fassung = CAktualisierung::BadgeFassung (); }
const char *CBadge::DateiHolen (void)
{
	if (!m_pDatei) m_pDatei = new u8[PLATZ];
	if (!m_pDatei) return "Der Speicher reicht nicht.";
	const char *pF = CAktualisierung::BadgeHolen (m_pDatei, PLATZ, &m_nDatei);
	Nachsehen ();
	return pF;
}
void CBadge::Lesen (void)
{
	Badgeruf::Stand S;
	const char *f = m_Ruf.lies (S);
	m_nGelesen = CTimer::Get ()->GetUptime ();
	if (*f) return Sag (f);
	m_Stand = S, m_bStand = TRUE;
	Merken ();
}
const char *CBadge::Oeffnen (const Badgeruf::Fund *f)
{
	memcpy (m_Adresse, f->adresse, 6);
	m_Lage = Verbindet, m_bStand = FALSE;
	const char *pF = m_Ruf.verbinde (*f);
	const u32 nUhr = CTimer::Get ()->GetUniversalTime ();
	if (!*pF && nUhr > 1780000000) pF = m_Ruf.stelle (nUhr, (int) (Wetter::ortszeit (nUhr) - nUhr) / 900);
	if (!*pF) Lesen (), pF = m_bStand ? "" : m_Fehler;
	m_Lage = m_bStand ? Verbunden : Ruhe;
	if (m_bStand) Gruessen (), Erzaehlen (); else m_Ruf.ruhe ();
	return pF;
}
void CBadge::Gruessen (void)
{
	if (*m_Ruf.gruesse (m_Stand, m_Buende.nIch, Schluessel (Nummer ()), m_Bund)) m_Bund = Badgeruf::Bund::ZuAlt;
}
const char *CBadge::Binden (void)
{
	const u32 nNr = Nummer ();
	u8 Key[32];
	if (m_Bund == Badgeruf::Bund::ZuAlt || !nNr) return "Koppeln geht ab Badge-Firmware 4.6. Aktualisiere das Badge zuerst.";
	const char *pF = m_Ruf.kopple (m_Buende.nIch, Key);
	if (*pF) return pF;
	auto *z = &m_Buende.B[0];
	for (auto &x : m_Buende.B) if (x.nNr == nNr) { z = &x; break; } else if (!x.nNr && z->nNr) z = &x;
	if (z->nNr && z->nNr != nNr)	// voll: Platz macht eines, das hier niemand mehr kennt
		for (auto &x : m_Buende.B) if (!Kennt (x.nNr)) z = &x;
	z->nNr = nNr, memcpy (z->Key, Key, 32);
	if (!DateiSchreiben (BUENDE, &m_Buende, sizeof m_Buende)) return "Die Kopplung ließ sich nicht speichern.";
	Gruessen (), Erzaehlen ();
	return "";
}
// Wetter und die Tafflyns, die gerade bei dieser Basis sind. Reißt es dabei ab, merkt es der nächste Blick
void CBadge::Erzaehlen (void)
{
	m_nErzaehlt = CTimer::Get ()->GetUptime ();
	if (m_Bund == Badgeruf::Bund::Fremd) return;
	Badgeruf::Infos *I = new Badgeruf::Infos ();
	TUhrWesen *W = new TUhrWesen[Badgeruf::kGaeste];
	if (I && W)
	{
		static_assert (Badgeruf::kHimmel == tafflyn::Himmel::kBytes);
		I->himmelDa = CModulDienst::Get () && CModulDienst::Get ()->Himmel (I->himmel);
		I->art = 1, strcpy (I->name, "TafflynOS");
		const unsigned n = CBruecke::Get () ? CBruecke::Get ()->FuerUhr (W, Badgeruf::kGaeste) : 0;
		for (unsigned i = 0; i < n; i++)
		{
			if (!W[i].nBild) continue;	// ein Ei, oder sein Aussehen ist noch nicht da
			Badgeruf::Gast &G = I->gast[I->gaeste++];
			strcpy (G.name, W[i].Name), G.schlaeft = W[i].bSchlaeft;
			memcpy (G.bild, W[i].Bild, G.n = W[i].nBild);
		}
		if (m_Bund == Badgeruf::Bund::Unser)
		{
			if (*m_Fassung && strcmp (m_Stand.fassung, m_Fassung) < 0) I->hinweis (Badgeruf::Hinweis::Update, "Neue Firmware");
			hinweise::FuerBadge (*I);
		}
		m_Ruf.erzaehle (*I, m_Stand);
	}
	delete [] W;
	delete I;
}
unsigned CBadge::SchauPause (void) const
{
	const u32 nUhr = CTimer::Get ()->GetUniversalTime ();
	for (unsigned i = 0; i < m_Buch.nZahl; i++)
		if (m_Buch.B[i].nLaedt && nUhr - m_Buch.B[i].nZeit < 2 * Badgeruf::kSchauAllein) return Badgeruf::kSchauKabel;
	return Badgeruf::kSchauAllein;
}
// Nach jedem Lesen: Die Startseite zeigt, was hier steht, auch wenn das Badge längst dunkel ist
void CBadge::Merken (void)
{
	const Badgeruf::Stand &S = m_Stand;
	const u32 nNr = Nummer ();
	TBekannt *B = Kennt (m_Adresse);
	if (!B) B = Kennt (nNr);
	if (!B)
	{
		if (m_Buch.nZahl == KENNEN) return;
		B = &m_Buch.B[m_Buch.nZahl++];
		*B = {};
		CString N;
		N.Format ("Tafflyn-%02X%02X", m_Adresse[4], m_Adresse[5]);
		strcpy (B->Name, N);
	}
	memcpy (B->Adresse, m_Adresse, 6), strcpy (B->Fassung, S.fassung);
	if (nNr) B->nNr = nNr;	// eine leere Kapsel behält ihre Nummer
	B->nAkku = S.akku, B->nLaedt = S.laedt, B->nStand = S.lesbar ? S.sn : 0, B->nZeit = CTimer::Get ()->GetUniversalTime ();
	memcpy (B->Stand, S.s, B->nStand);
	m_bBuchNeu = TRUE;
}
// Von selbst nach den bekannten Badges sehen. WLAN und Bluetooth teilen sich eine Antenne, darum kurz und selten
void CBadge::Schauen (void)
{
	m_nGeschaut = CTimer::Get ()->GetUptime ();
	if (*m_Ruf.suche (4)) return m_Ruf.ruhe ();
	Badgeruf::Fund Da[Badgeruf::kFunde];
	const Badgeruf::Fund *f;
	const unsigned n = m_Ruf.funde (f);
	memcpy (Da, f, n * sizeof *f);
	for (unsigned i = 0; i < n && m_Auftrag == Nichts && !m_nEilig; i++)
		if (Da[i].art == Badgeruf::Art::Tafflyn && Kennt (Da[i].adresse)) Oeffnen (&Da[i]), m_Ruf.ruhe (), m_Lage = Ruhe;
	m_Ruf.ruhe ();
	Sag ("");	// davon weiß der Mensch nichts
	m_nGeschaut = CTimer::Get ()->GetUptime ();
}
// Was jemand am geöffneten Tafflyn auf der Startseite tippt
void CBadge::Fernauftrag (TFern &F)
{
	static const char *const Text[] = {"", "lässt es sich schmecken", "mag das Obst", "knabbert zufrieden", "ist wieder sauber", "hatte Spaß", "genießt das", "hat die Medizin genommen", "macht die Augen zu", "ist wach"};
	const TBekannt *B = Kennt (F.nID);
	F.nLage = 2, F.pText = "Das Badge ruht. Tippe es an oder steck es ans Ladekabel, dicht bei der Basis.";
	if (B && m_Lage == Verbunden && m_Bund == Badgeruf::Bund::Fremd && !memcmp (m_Adresse, B->Adresse, 6)) F.pText = Fremdes;
	else if (B && m_Lage == Verbunden && !memcmp (m_Adresse, B->Adresse, 6) && m_Ruf.verbunden ())
	{
		bool bGing = false;
		const char *pF = m_Ruf.tu (F.nArt, 170, &bGing);
		if (*pF) F.pText = pF;
		else if (!bGing) F.pText = "Das mag es gerade nicht. Vielleicht schläft es, ist satt oder zu müde.";
		else F.nLage = 1, F.pText = F.nArt == 6 && m_Stand.s[0] & 2 ? "hat es schön warm" : Text[F.nArt];
		if (!*pF) Lesen ();
	}
	F.bFertig = TRUE;
}

void CBadge::Run (void)
{
	Nachsehen ();
	TBuch *pB = new TBuch;
	if (DateiLesen (BADGES, pB, sizeof *pB) == sizeof *pB && pB->nMagisch == MAGISCH && pB->nZahl <= KENNEN) m_Buch = *pB;
	delete pB;
	if (DateiLesen (BUENDE, &m_Buende, sizeof m_Buende) != sizeof m_Buende || m_Buende.nMagisch != BUNDMAGISCH)
	{
		m_Buende = {}, m_Buende.nMagisch = BUNDMAGISCH;		// gespeichert wird es mit der ersten Kopplung
		while (!m_Buende.nIch) ZufallsBytes ((u8 *) &m_Buende.nIch, 4);
	}
	while (1)
	{
		CScheduler::Get ()->MsSleep (100);
		const TAuftrag A = m_Auftrag;
		const unsigned t = CTimer::Get ()->GetUptime ();
		if (A == Nichts)
		{
			TFern *F = 0;
			for (TFern &x : m_Fern) if (x.nNr && !x.bFertig && (!F || x.nNr < F->nNr)) F = &x;
			if (F) m_nEilig = F->nID;
			if (strcmp (m_Fassung, CAktualisierung::BadgeFassung ())) Nachsehen ();
			// Wer hinsieht, soll die neueste Firmware auf GitHub sehen. Sonst kommt sie alle sechs Stunden mit der der Geräte
			if ((updateliste::Offen () || (m_nGefragt && t - m_nGefragt < OFFEN)) && (!m_nArchiv || t - m_nArchiv > (*m_Fassung ? 1800u : 60u))) m_nArchiv = t, CAktualisierung::BadgeSuchen ();
			// Höchstens alle zehn Minuten auf die SD-Karte, Neues sofort
			if (m_bBuchNeu && (!m_nGesichert || t - m_nGesichert > 600)) m_bBuchNeu = FALSE, m_nGesichert = t, DateiSchreiben (BADGES, &m_Buch, sizeof m_Buch);
			if (m_nEilig)
			{
				const TBekannt *B = Kennt (m_nEilig);
				const boolean bDa = B && m_Lage == Verbunden && !memcmp (m_Adresse, B->Adresse, 6);
				if (B && !bDa && s_pFunk)
				{
					if (m_Lage == Verbunden) m_Ruf.ruhe (), m_Lage = Ruhe;
					const u32 nID = m_nEilig;
					u8 a[6];
					memcpy (a, B->Adresse, 6);
					const char *pF = m_Ruf.suche (3);
					const Badgeruf::Fund *f = 0, *g;
					for (unsigned n = m_Ruf.funde (g); n--; g++) if (!memcmp (g->adresse, a, 6)) f = g;
					if (!*pF && f) Oeffnen (f), Sag (""); else m_Ruf.ruhe ();
					if (m_Lage != Verbunden && CTimer::Get ()->GetUptime () - (F ? F->nSeit : m_nEile) < (F ? SUCHT_FERN : 10) && m_nEilig == nID) continue;
				}
				m_nHalten = CTimer::Get ()->GetUptime () + OFFEN;
				if (F) Fernauftrag (*F);
				m_nEilig = 0;
				continue;
			}
			if (m_Lage != Verbunden)
			{
				const boolean bOffen = m_nSeite && t - m_nSeite < OFFEN;
				if (m_Buch.nZahl && t > 60 && (!m_nGefragt || t - m_nGefragt > OFFEN) && t - m_nGeschaut > (bOffen ? SCHAU : SchauPause ()) && s_pFunk) Schauen ();
				continue;
			}
			if (t - m_nGefragt > OFFEN && t > m_nHalten) { m_Ruf.ruhe (), m_Lage = Ruhe; continue; }
			if (!m_Ruf.verbunden ()) { Sag ("Das Badge ist weg. Meist ist nur sein Bildschirm ausgegangen: antippen und neu verbinden."); m_Ruf.ruhe (), m_Lage = Ruhe; continue; }
			if (t - m_nGelesen >= 4) Lesen ();
			if (t - m_nErzaehlt >= Badgeruf::kSchauKabel) Erzaehlen ();
			continue;
		}
		Sag ("");
		const Badgeruf::Fund *f = Gemeint ();
		if (m_Lage == Verbunden && m_Bund == Badgeruf::Bund::Fremd && (A == Einstellen || A == Neustart || A == Aus || A == Aufspielen)) { Sag (Fremdes); m_Auftrag = Nichts; continue; }
		switch (A)
		{
		case Suchen:
			m_Lage = Sucht;
			Sag (m_Ruf.suche (8));
			m_Ruf.ruhe ();
			m_Lage = Ruhe;
			break;
		case Verbinden: {
			if (!f && Kennt (m_Adresse)) m_Lage = Verbindet, m_Ruf.suche (8), f = Gemeint ();	// aus der Liste „Deine Badges“
			if (!f) { Sag ("Das Badge ruht oder ist zu weit weg. Tippe es an oder steck es ans Ladekabel, dicht bei der Basis."); m_Ruf.ruhe (), m_Lage = Ruhe; break; }
			Sag (Oeffnen (f));
			m_nGesichert = 0;
			break; }
		case Aufspielen: {
			m_Lage = SpieltEsAuf, m_PechText[0] = 0;
			// Erst laden, dann suchen: WLAN und Bluetooth teilen sich eine Antenne
			m_Ruf.ruhe ();
			const char *pF = DateiHolen ();
			if (!*pF) pF = m_Ruf.suche (40, m_Adresse), f = Gemeint ();	// inzwischen ist sein Bildschirm vielleicht aus
			if (!*pF && !f) pF = "Das Badge ruht oder ist zu weit weg. Tippe es an oder steck es ans Ladekabel, dicht bei der Basis.";
			if (!*pF)
			{
				CLogger::Get ()->Write (Von, LogNotice, "Firmware %s wird aufgespielt", (const char *) m_Fassung);
				const unsigned nAb = t;
				pF = m_Ruf.spiele (*f, m_pDatei, m_nDatei);
				if (!*pF) CLogger::Get ()->Write (Von, LogNotice, "Aufgespielt in %u s", CTimer::Get ()->GetUptime () - nAb);
			}
			delete [] m_pDatei, m_pDatei = 0, m_nDatei = 0;		// 1,2 MB, nur beim Aufspielen
			if (*pF) memcpy (m_Pech, m_Adresse, 6), strncpy (m_PechText, pF, sizeof m_PechText - 1);
			Sag (pF, "Die neue Firmware ist drauf. Das Badge startet neu.");
			m_Ruf.ruhe ();
			m_Lage = Ruhe, m_bStand = FALSE;
			break; }
		case Einstellen:
			if (m_Lage != Verbunden) { Sag ("Verbinde dich zuerst mit dem Badge."); break; }
			{
				Badgeruf::Stand S = m_Stand;
				S.anzeige = m_Wert[0], S.hell = m_Wert[1], S.ton = m_Wert[2], S.dimm = m_Wert[3];
				Sag (m_Ruf.stelleEin (S), "Eingestellt.");
			}
			if (m_Ruf.verbunden () && !*m_Fehler) Lesen ();
			break;
		case Neustart:
		case Aus: {
			if (m_Lage != Verbunden) { Sag ("Verbinde dich zuerst mit dem Badge."); break; }
			bool bGing = false;
			const char *pF = m_Ruf.strom (A == Neustart, &bGing);
			if (*pF || !bGing) { Sag (*pF ? pF : "Am Ladekabel bleibt das Badge an. Zieh es ab und versuch es noch einmal."); break; }
			Sag ("", A == Neustart ? "Das Badge startet neu." : "Das Badge schaltet sich aus. Ein geht es mit seiner Taste.");
			m_Ruf.ruhe (), m_Lage = Ruhe, m_bStand = FALSE;
			break; }
		case Koppeln:
			Sag (m_Lage == Verbunden ? Binden () : "Verbinde dich zuerst mit dem Badge.", "Gekoppelt. Das Badge zeigt jetzt, was hier anliegt.");
			break;
		case Loesen: {
			if (m_Lage != Verbunden || m_Bund != Badgeruf::Bund::Unser) { Sag ("Verbinde dich zuerst mit dem Badge."); break; }
			const char *pF = m_Ruf.loese ();
			if (*pF) { Sag (pF); break; }
			for (auto &x : m_Buende.B) if (x.nNr == Nummer ()) memset (&x, 0, sizeof x);
			DateiSchreiben (BUENDE, &m_Buende, sizeof m_Buende);
			Gruessen (), Sag ("", "Die Kopplung ist gelöst.");
			break; }
		case Trennen: m_Ruf.ruhe (), m_Lage = Ruhe, m_bStand = FALSE; break;
		case Nichts: break;
		}
		m_Auftrag = Nichts;
	}
}

// ---------------------------------------------------------------- für web.cpp und bruecke.cpp (Startseite)

static void VomFunk (const uint8_t *p, unsigned n) { if (s_p) s_p->m_Ruf.empfangen (p, n); }
void Starten (void)
{
	if (bluetoothchip::Da ()) s_pFunk = new Badgefunk (bluetoothchip::Umwelt (), VomFunk), new CBadgefunk;
	s_p = new CBadge;
}
boolean SpieltAuf (void) { return s_p && (s_p->m_Lage == SpieltEsAuf || s_p->m_Auftrag == Aufspielen); }

static unsigned Her (const TBekannt &B)
{
	const u32 t = CTimer::Get ()->GetUniversalTime ();
	return B.nZeit > 1780000000 && t >= B.nZeit ? t - B.nZeit : 0;
}
static void Hex (CString *pZiel, const u8 *p, unsigned n)
{
	CString H;
	while (n--) H.Format ("%02x", *p++), pZiel->Append (H);
}
void Json (CString *pZiel)
{
	pZiel->Append ("{");
	if (s_p)
	{
		CBadge &B = *s_p;
		B.m_nGefragt = CTimer::Get ()->GetUptime ();
		const boolean bNeu = B.m_Auftrag == Suchen || B.m_Auftrag == Verbinden || B.m_Auftrag == Aufspielen;	// noch nicht begonnen
		const TLage L = !bNeu || B.m_Lage != Ruhe ? B.m_Lage : B.m_Auftrag == Suchen ? Sucht : B.m_Auftrag == Verbinden ? Verbindet : SpieltEsAuf;
		const int nLaden = CAktualisierung::BadgeProzent ();
		CString T;
		T.Format ("\"lage\":%u,\"schritt\":%u,\"prozent\":%u,\"tut\":%s,\"bruecke\":%s,\"laden\":%u,\"firmware\":\"%s\",\"an\":\"", (unsigned) L, B.m_Ruf.schritt (), B.m_Ruf.prozent (),
			B.m_Auftrag ? "true" : "false", s_pFunk ? "true" : "false", nLaden < 0 ? 0 : nLaden ? (unsigned) nLaden : 1, (const char *) B.m_Fassung);
		pZiel->Append (T);
		Hex (pZiel, B.m_Adresse, 6);
		pZiel->Append ("\",\"fehler\":"), JsonText (pZiel, B.m_Fehler);
		pZiel->Append (",\"gut\":"), JsonText (pZiel, B.m_pGut);
		pZiel->Append (",\"funde\":[");
		const Badgeruf::Fund *f;
		for (unsigned n = B.m_Ruf.funde (f), i = 0, m = 0; i < n; i++, f++)
		{
			if (f->art == Badgeruf::Art::Fremd) continue;
			pZiel->Append (m++ ? ",{\"id\":\"" : "{\"id\":\""), Hex (pZiel, f->adresse, 6);
			T.Format ("\",\"art\":%u,\"rssi\":%d}", (unsigned) f->art, (int) f->rssi), pZiel->Append (T);
		}
		pZiel->Append ("],\"meine\":[");
		for (unsigned i = 0; i < B.m_Buch.nZahl; i++)
		{
			const TBekannt &K = B.m_Buch.B[i];
			pZiel->Append (i ? ",{\"id\":\"" : "{\"id\":\""), Hex (pZiel, K.Adresse, 6);
			T.Format ("\",\"her\":%u,\"akku\":%u,\"fassung\":\"%s\",\"zeigt\":%s,\"name\":", Her (K), (unsigned) K.nAkku, K.Fassung, K.nNr && K.Bewohnt () ? "true" : "false");
			pZiel->Append (T), JsonText (pZiel, K.Name), pZiel->Append ("}");
		}
		pZiel->Append ("]");
		if (B.m_bStand && B.m_Lage == Verbunden)
		{
			const Badgeruf::Stand &S = B.m_Stand;
			const char Dimm[] = {',', (char) ('0' + S.dimm % 10), 0};
			T.Format (",\"bund\":%u,\"zahl\":%d,\"ja\":%s", (unsigned) B.m_Bund, B.m_Ruf.zahl (), B.m_Ruf.zahlBejaht () ? "true" : "false");
			pZiel->Append (T);
			T.Format (",\"stand\":{\"fassung\":\"%s\",\"wahl\":[%u,%u,%u%s],\"akku\":%u,\"laedt\":%u,\"liest\":%s}", S.fassung, S.anzeige, S.hell, S.ton, S.fein ? Dimm : "", S.akku, S.laedt, S.lesbar ? "true" : "false");
			pZiel->Append (T);
		}
	}
	pZiel->Append ("}");
}
static const char *s_pID;
const char *SpielAuf (const char *pID)
{
	s_pID = pID;
	return Befehl ("aufspielen", "", [] (const char *, const char *, char *pZiel, unsigned nMax) -> boolean { if (strlen (s_pID) >= nMax) return FALSE; strcpy (pZiel, s_pID); return TRUE; });
}
void UpdateJson (CString *pZiel)
{
	using namespace updateliste;
	if (!s_p || !s_pFunk) return;
	CBadge &B = *s_p;
	for (unsigned i = 0; i < B.m_Buch.nZahl; i++)
	{
		const TBekannt &K = B.m_Buch.B[i];
		TEintrag E ("badge", "bt");
		const boolean bDran = SpieltAuf () && !memcmp (K.Adresse, B.m_Adresse, 6);
		Hex (&E.ID, K.Adresse, 6), E.Name = K.Name, E.Geraet = "Rundes Badge BG02", E.Fassung = K.Fassung;
		if (K.nZeit > 1780000000) E.nVor = Her (K);
		E.bDa = bDran || (E.nVor >= 0 && E.nVor < 1200);	// von selbst sieht die Basis jede Viertelstunde nach
		if (K.nAkku <= 100) E.nAkku = K.nAkku, E.bLaedtAkku = K.nLaedt && E.nVor < 300;
		if (*B.m_Fassung && strcmp (K.Fassung, B.m_Fassung) < 0) E.Neu = B.m_Fassung, E.Lage = Bereit, E.bKnopf = !SpieltAuf ();
		if (E.Lage == Bereit && B.m_PechText[0] && !memcmp (B.m_Pech, K.Adresse, 6)) E.Lage = Fehler, E.Text = B.m_PechText;
		if (bDran)
		{
			const unsigned s = B.m_Ruf.schritt (), n = s ? (s - 1) * 50 + B.m_Ruf.prozent () / 2 : 0;
			E.Lage = Laedt, E.Text = "", E.nProzent = s ? (n > 100 ? 100 : n) : -1;	// erst das Hilfsprogramm, dann die Firmware
			if (B.m_Fassung.GetLength ()) E.Neu = B.m_Fassung;
		}
		Dazu (pZiel, E);
	}
}
// ---- Startseite
static const char *const STIMME[] = {"ist zufrieden", "ist froh", "ist aufgeregt", "ist müde", "hat Hunger", "ist traurig", "hat Angst", "langweilt sich", "ist einsam", "ist krank", "schläft"};
static const char *Tut (const TBekannt &B) { return B.Stand[0] & 2 ? "ist noch im Ei" : B.Stand[0] & 4 ? "schläft" : B.Stand[2] < sizeof STIMME / sizeof *STIMME ? STIMME[B.Stand[2]] : "ist da"; }
void NachbarnJson (CString *pZiel)
{
	if (!s_p) return;
	boolean bErster = pZiel->GetLength () && ((const char *) *pZiel)[pZiel->GetLength () - 1] == '[';
	s_p->m_nSeite = CTimer::Get ()->GetUptime ();
	for (unsigned i = 0; i < s_p->m_Buch.nZahl; i++)
	{
		const TBekannt &B = s_p->m_Buch.B[i];
		if (!B.nNr || !B.Bewohnt ()) continue;
		CString T;
		const boolean bZu = B.Stand[0] & 4;
		T.Format ("%s{\"besuch\":\"Badge\",\"badge\":true,\"pflege\":true,\"ei\":%s,\"dunkel\":%s,\"rssi\":0,\"her\":%u,\"akku\":%u,\"schlaeft\":%s,\"laedt\":%s,\"art\":0,\"id\":%u,\"tut\":\"%s\",\"gedanke\":\"\",\"name\":",
			  bErster ? "" : ",", B.Stand[0] & 2 ? "true" : "false", bZu ? "true" : "false", Her (B), (unsigned) B.nAkku, bZu ? "true" : "false", B.nLaedt && Her (B) < 300 ? "true" : "false", (unsigned) B.nNr, Tut (B));
		bErster = FALSE;
		pZiel->Append (T);
		JsonText (pZiel, B.Name);
		pZiel->Append (",\"bild\":\"");
		const unsigned n = B.Stand[35];
		if (36 + n <= B.nStand) Hex (pZiel, B.Stand + 36, n);
		pZiel->Append ("\"}");
	}
}
boolean Kennt (u32 nID) { return s_p && s_p->Kennt (nID); }
unsigned Fern (u32 nID, unsigned nWas, const char *pAuftrag)
{
	// „pflege N“ wie am Gerät (wartung.cpp) auf die Zahlen des Badges (kapsel_app.h)
	static const u8 AUF[] = {0, 1, 2, 3, 5, 6, 0, 0, 4, 7, 8, 6};
	CBadge &B = *s_p;
	const TBekannt *K = B.Kennt (nID);
	TFern *F = 0;
	for (TFern &x : B.m_Fern) if ((!x.nNr || x.bFertig) && (!F || x.nNr < F->nNr)) F = &x;
	if (!K || !F) return 0;
	const unsigned t = CTimer::Get ()->GetUptime (), p = strncmp (pAuftrag, "pflege ", 7) ? 0 : atoi (pAuftrag + 7);
	const u8 nArt = p < sizeof AUF ? AUF[p] : 0;
	*F = {FernAb + ++B.m_nFern, t, nID, nArt, 1, FALSE, ""};
	if (nArt == 8 && K->Stand[0] & 4) F->nArt = 9;
	if (nWas == 1) F->nArt = 0, F->bFertig = TRUE, B.m_nEilig = nID, B.m_nEile = t;	// gleich den letzten Stand zeigen und einen neuen holen
	else if (!nArt) F->nLage = 2, F->bFertig = TRUE, F->pText = "Das kann ein Tafflyn auf dem Badge nicht.";
	return F->nNr;
}
void FernJson (unsigned nNr, CString *pZiel)
{
	CString T;
	const TFern *F = 0;
	if (s_p) for (const TFern &x : s_p->m_Fern) if (x.nNr == nNr) F = &x;
	if (!F) { pZiel->Append ("{\"lage\":4,\"fertig\":true,\"da\":0,\"antwort\":\"\"}"); return; }
	T.Format ("{\"lage\":%u,\"fertig\":%s,\"da\":0,\"antwort\":", (unsigned) F->nLage, F->bFertig ? "true" : "false");
	pZiel->Append (T);
	const TBekannt *B = s_p->Kennt (F->nID);
	if (F->nArt || F->nLage != 1 || !B || !B->Bewohnt ()) { JsonText (pZiel, F->pText), pZiel->Append ("}"); return; }
	// Dieselben Namen wie zustandJson im Kern, soweit das Badge sie kennt
	static const char *const BED[] = {"Hunger", "Energie", "Pflege", "Laune", "Sozial", "Neugier"}, *const STUFE[] = {"Ei", "Baby", "Kind", "Kind", "Kind"};
	const u8 *s = B->Stand;
	const boolean bEi = s[0] & 2, bHier = s[0] & 16;
	const u32 nAlter = s[13] | s[14] << 8 | s[15] << 16 | (u32) s[16] << 24;
	T.Format ("{\"stimmung\":\"%s\",\"stufe\":\"%s\",\"alterTage\":%u,\"schlaeft\":%s,\"krank\":%s,\"licht\":%s,\"gesundheit\":%.2f,\"vor\":%u,\"beduerfnisse\":[",
		  Tut (*B), bEi ? "Ei" : !bHier ? "zu Gast" : s[1] < 5 ? STUFE[s[1]] : s[1] < 11 ? "Teen" : "Erwachsen", (unsigned) (nAlter / 86400), s[0] & 4 ? "true" : "false", s[0] & 8 ? "true" : "false", s[0] & 4 ? "false" : "true", s[9] / 255.0, Her (*B));
	pZiel->Append (T);
	if (bEi) T.Format ("{\"name\":\"Wärme\",\"wert\":%.2f}", s[11] / 255.0), pZiel->Append (T);
	else for (unsigned i = 0; i < 6; i++) T.Format ("%s{\"name\":\"%s\",\"wert\":%.2f}", i ? "," : "", BED[i], s[3 + i] / 255.0), pZiel->Append (T);
	pZiel->Append ("]}}");
}

static boolean AusHex (const char *p, u8 *pZiel, unsigned nMax, unsigned *pn)
{
	const unsigned l = strlen (p);
	if (l % 2 || l / 2 > nMax) return FALSE;
	for (unsigned i = 0; i < l; i++)
	{
		const char c = p[i];
		const int v = c >= '0' && c <= '9' ? c - '0' : c >= 'a' && c <= 'f' ? c - 'a' + 10 : -1;
		if (v < 0) return FALSE;
		pZiel[i / 2] = i % 2 ? pZiel[i / 2] | v : v << 4;
	}
	return *pn = l / 2, TRUE;
}
const char *Befehl (const char *pWas, const char *pForm, TFeld *pFeld)
{
	static const char Nicht[] = "Das geht gerade nicht.";
	if (!s_p) return Nicht;
	CBadge &B = *s_p;
	char t[16];
	unsigned n;
	if (!strcmp (pWas, "name") || !strcmp (pWas, "vergessen"))
	{
		u8 a[6];
		char Neu[25] = "";
		TBekannt *K = pFeld (pForm, "id", t, sizeof t) && AusHex (t, a, 6, &n) && n == 6 ? B.Kennt (a) : 0;
		if (!K) return Nicht;
		if (*pWas == 'n')
		{
			if (!pFeld (pForm, "name", Neu, sizeof Neu) || !*Neu) return "Der Name hat ein bis 24 Zeichen.";
			strcpy (K->Name, Neu);
		}
		else
		{
			if (B.m_Auftrag != Nichts) return "Gerade läuft schon etwas. Warte einen Augenblick.";
			if (B.m_Lage == Verbunden && !memcmp (a, B.m_Adresse, 6)) B.m_Auftrag = Trennen;
			*K = B.m_Buch.B[--B.m_Buch.nZahl];
		}
		B.m_bBuchNeu = TRUE, B.m_nGesichert = 0;
		return "";
	}
	if (!strcmp (pWas, "zahl"))		// beim Koppeln: Steht dort dieselbe?
	{
		if (B.m_Ruf.zahl () < 0) return "Die Zahl gilt nicht mehr. Fang noch einmal an.";
		B.m_Ruf.zahlStimmt (pFeld (pForm, "ja", t, sizeof t) && *t == '1');
		return "";
	}
	if (B.m_Auftrag != Nichts) return "Gerade läuft schon etwas. Warte einen Augenblick.";
	TAuftrag A;
	if (!strcmp (pWas, "suchen")) A = Suchen;
	else if (!strcmp (pWas, "trennen")) A = Trennen;
	else if (!strcmp (pWas, "neustart")) A = Neustart;
	else if (!strcmp (pWas, "aus")) A = Aus;
	else if (!strcmp (pWas, "koppeln")) A = Koppeln;
	else if (!strcmp (pWas, "loesen")) A = Loesen;
	else if (!strcmp (pWas, "verbinden") || !strcmp (pWas, "aufspielen"))
	{
		u8 a[6];
		if (!pFeld (pForm, "id", t, sizeof t) || !AusHex (t, a, 6, &n) || n != 6) return Nicht;
		memcpy (B.m_Adresse, a, 6);
		A = *pWas == 'v' ? Verbinden : Aufspielen;
	}
	else if (!strcmp (pWas, "einstellen"))
	{
		static const char *const F[] = {"anzeige", "hell", "ton", "dimm"};
		const bool bFein = B.m_bStand && B.m_Stand.fein;		// ab Firmware 4.3
		for (unsigned i = 0; i < (bFein ? 4 : 3); i++) { if (!pFeld (pForm, F[i], t, sizeof t) || atoi (t) < 0 || atoi (t) > (bFein && (i == 1 || i == 2) ? 8 : 4)) return Nicht; B.m_Wert[i] = atoi (t); }
		A = Einstellen;
	}
	else return Nicht;
	B.m_nGefragt = CTimer::Get ()->GetUptime ();
	B.m_Auftrag = A;
	return "";
}
}
