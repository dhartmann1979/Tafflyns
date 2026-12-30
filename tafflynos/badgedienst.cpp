// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
#include "badgedienst.h"
#include "aktualisieren.h"
#include "bluetoothchip.h"
#include "bruecke.h"
#include "module/badgedatei.h"
#include "module/badgefunk.h"
#include "module/badgeruf.h"
#include "module/wetter.h"
#include "updateliste.h"
#include "zustand.h"
#include <circle/logger.h>
#include <circle/sched/scheduler.h>
#include <circle/sched/task.h>
#include <circle/timer.h>
#include <circle/util.h>
#include <fatfs/ff.h>

#define SCHLUESSEL "SD:/badge.schluessel"	// gibt der Mensch auf der Seite ein, liegt nur hier: Was unter module/ steht, käme in die Sicherungen (datenbank.cpp)
#define BADGES "SD:/module/badges"	// unsere Badges mit ihrem letzten Stand, darf in Datenbank und Sicherungen
#define NAME "Tafflyns-Badge-BG02-v"
namespace badgedienst
{
static const char Von[] = "badge";
static const unsigned PLATZ = 0x130000, OFFEN = 20;	// größte Datei. So viele Sekunden nach der letzten Abfrage geht Bluetooth aus
static const unsigned SCHAU = 60, SCHAU_ALLEIN = 900, SUCHT_FERN = 50;	// Sekunden: so oft nach den Badges sehen, mit offener Startseite und ohne. So lange für einen Auftrag suchen
enum TLage { Ruhe, Sucht, Verbindet, Verbunden, SpieltEsAuf };	// kennt badge.js
enum TAuftrag { Nichts, Suchen, Verbinden, Aufspielen, Einstellen, Trennen, Neustart, Aus };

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
	boolean m_bStand = FALSE, m_bSchluessel = FALSE;
	unsigned m_nGefragt = 0, m_nGelesen = 0, m_nDatei = 0;	// Sekunden seit dem Start. m_nDatei: Firmware liegt entschlüsselt in m_pDatei
	u8 *m_pDatei = 0;
	CString m_Fassung, m_Pfad;			// Firmware im Vorrat, leer = keine

	TBuch m_Buch = {MAGISCH, 0, {}};
	unsigned m_nSeite = 0, m_nGeschaut = 0, m_nHalten = 0, m_nGesichert = 0, m_nFern = 0, m_nEile = 0;	// Sekunden: Startseite zuletzt offen, zuletzt nachgesehen, Verbindung halten bis
	u32 m_nEilig = 0;			// dieses Tafflyn sieht sich gerade jemand an
	boolean m_bBuchNeu = FALSE;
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
	m_pGut = *pFehler ? "" : pGut;
	if (*pFehler) CLogger::Get ()->Write (Von, LogWarning, "%s", m_Fehler);
}
const Badgeruf::Fund *CBadge::Gemeint (void) const
{
	const Badgeruf::Fund *f;
	for (unsigned n = m_Ruf.funde (f); n--; f++) if (!memcmp (f->adresse, m_Adresse, 6)) return f;
	return 0;
}
void CBadge::Nachsehen (void)
{
	CString Ordner, Fassung;
	DIR D;
	FILINFO I;
	m_Fassung = m_Pfad = "";
	u8 k[badgedatei::kSchluesselMax];
	const unsigned n = DateiLesen (SCHLUESSEL, k, sizeof k);
	m_bSchluessel = n && badgedatei::schluesselGut (k, n);
	memset (k, 0, sizeof k);
	if (!CAktualisierung::GeraeteOrdner (&Ordner, &Fassung) || f_opendir (&D, Ordner) != FR_OK) return;
	while (f_readdir (&D, &I) == FR_OK && I.fname[0])
	{
		const char *f = I.fname + sizeof NAME - 1;
		if (strncmp (I.fname, NAME, sizeof NAME - 1) || strcmp (f + 3, ".tbf") || f[1] != '.' || (*m_Fassung && strcmp (f, m_Fassung) < 0)) continue;
		const char v[4] = {f[0], f[1], f[2], 0};
		m_Fassung = v, m_Pfad = Ordner, m_Pfad.Append ("/"), m_Pfad.Append (I.fname);
	}
	f_closedir (&D);
}
const char *CBadge::DateiHolen (void)
{
	Nachsehen ();
	if (!*m_Pfad) return "Die Firmware für das Badge liegt noch nicht auf der SD-Karte. TafflynOS holt sie in den nächsten Stunden von selbst.";
	if (!m_pDatei) m_pDatei = new u8[PLATZ];
	if (!m_pDatei) return "Der Speicher reicht nicht.";
	const unsigned n = DateiLesen (m_Pfad, m_pDatei, PLATZ);
	u8 k[badgedatei::kSchluesselMax];
	const unsigned nk = DateiLesen (SCHLUESSEL, k, sizeof k);
	if (!nk) return "Es fehlt noch der Schlüssel für die Firmware.";
	m_nDatei = n ? badgedatei::oeffne (m_pDatei, n, k, nk) : 0;
	memset (k, 0, sizeof k);
	return m_nDatei ? "" : "Schlüssel und Firmware passen nicht zusammen. Nimm den Schlüssel noch einmal aus der App.";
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
	if (!m_bStand) m_Ruf.ruhe ();
	return pF;
}
// Nach jedem Lesen: Die Startseite zeigt, was hier steht, auch wenn das Badge längst dunkel ist
void CBadge::Merken (void)
{
	const Badgeruf::Stand &S = m_Stand;
	const u32 nNr = S.lesbar && S.sn >= 36 ? S.s[25] | S.s[26] << 8 | S.s[27] << 16 | (u32) S.s[28] << 24 : 0;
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
	if (B && m_Lage == Verbunden && !memcmp (m_Adresse, B->Adresse, 6) && m_Ruf.verbunden ())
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
			if (updateliste::Offen () && t - m_nArchiv > 60) m_nArchiv = t, Nachsehen ();	// seit dem letzten Mal kann Neues gekommen sein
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
				if (m_Buch.nZahl && t > 60 && (!m_nGefragt || t - m_nGefragt > OFFEN) && t - m_nGeschaut > (bOffen ? SCHAU : SCHAU_ALLEIN) && s_pFunk) Schauen ();
				continue;
			}
			if (t - m_nGefragt > OFFEN && t > m_nHalten) { m_Ruf.ruhe (), m_Lage = Ruhe; continue; }
			if (!m_Ruf.verbunden ()) { Sag ("Das Badge ist weg. Meist ist nur sein Bildschirm ausgegangen: antippen und neu verbinden."); m_Ruf.ruhe (), m_Lage = Ruhe; continue; }
			if (t - m_nGelesen >= 4) Lesen ();
			continue;
		}
		Sag ("");
		const Badgeruf::Fund *f = Gemeint ();
		switch (A)
		{
		case Suchen:
			m_Lage = Sucht;
			Nachsehen ();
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
			if (!f && Kennt (m_Adresse)) m_Ruf.suche (8), f = Gemeint ();	// aus der Update-Liste
			const char *pF = f ? DateiHolen () : "Das Badge ruht oder ist zu weit weg. Tippe es an oder steck es ans Ladekabel, dicht bei der Basis.";
			if (!*pF)
			{
				CLogger::Get ()->Write (Von, LogNotice, "Firmware %s wird aufgespielt", (const char *) m_Fassung);
				const unsigned nAb = t;
				pF = m_Ruf.spiele (*f, m_pDatei + badgedatei::kKopf, m_nDatei);
				if (!*pF) CLogger::Get ()->Write (Von, LogNotice, "Aufgespielt in %u s", CTimer::Get ()->GetUptime () - nAb);
				memset (m_pDatei, 0, PLATZ);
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
		CString T;
		T.Format ("\"lage\":%u,\"schritt\":%u,\"prozent\":%u,\"tut\":%s,\"bruecke\":%s,\"schluessel\":%s,\"firmware\":\"%s\",\"an\":\"", (unsigned) L, B.m_Ruf.schritt (), B.m_Ruf.prozent (),
			B.m_Auftrag ? "true" : "false", s_pFunk ? "true" : "false", B.m_bSchluessel ? "true" : "false", (const char *) B.m_Fassung);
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
		if (*B.m_Fassung && strcmp (K.Fassung, B.m_Fassung) < 0) E.Neu = B.m_Fassung, E.Lage = Bereit, E.bKnopf = B.m_bSchluessel && !SpieltAuf ();
		if (E.Lage == Bereit && !B.m_bSchluessel) E.Text = "Dafür fehlt noch der Schlüssel aus der App, siehe Badges.";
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
static unsigned AusBase64 (const char *p, u8 *pZiel, unsigned nMax)
{
	u32 w = 0;
	unsigned n = 0, b = 0;
	for (; *p; p++)
	{
		const char c = *p;
		const int v = c >= 'A' && c <= 'Z' ? c - 'A' : c >= 'a' && c <= 'z' ? c - 'a' + 26 : c >= '0' && c <= '9' ? c - '0' + 52 : c == '-' ? 62 : c == '_' ? 63 : -1;
		if (v < 0) return 0;
		w = w << 6 | v, b += 6;
		if (b < 8) continue;
		if (n == nMax) return 0;
		pZiel[n++] = w >> (b -= 8);
	}
	return n;
}
const char *Befehl (const char *pWas, const char *pForm, TFeld *pFeld)
{
	static const char Nicht[] = "Das geht gerade nicht.";
	if (!s_p) return Nicht;
	CBadge &B = *s_p;
	char t[16];
	unsigned n;
	if (!strcmp (pWas, "schluessel"))
	{
		static char h[badgedatei::kSchluesselMax * 4 / 3 + 4];	// base64url: Als Hex passte er nicht in eine Anfrage von 2 KB
		static u8 k[badgedatei::kSchluesselMax];
		const boolean bGut = pFeld (pForm, "schluessel", h, sizeof h) && (n = AusBase64 (h, k, sizeof k)) && badgedatei::schluesselGut (k, n);
		const char *pF = !bGut ? "In dieser Datei steckt kein passender Schlüssel." : DateiSchreiben (SCHLUESSEL, k, n) ? "" : "Die SD-Karte nimmt nichts an.";
		memset (h, 0, sizeof h), memset (k, 0, sizeof k);
		if (!*pF) B.m_bSchluessel = TRUE;
		return pF;
	}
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
	if (B.m_Auftrag != Nichts) return "Gerade läuft schon etwas. Warte einen Augenblick.";
	TAuftrag A;
	if (!strcmp (pWas, "suchen")) A = Suchen;
	else if (!strcmp (pWas, "trennen")) A = Trennen;
	else if (!strcmp (pWas, "neustart")) A = Neustart;
	else if (!strcmp (pWas, "aus")) A = Aus;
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
