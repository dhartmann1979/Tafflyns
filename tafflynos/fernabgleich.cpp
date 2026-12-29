// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
#include "fernabgleich.h"
#include "bruecke.h"
#include "lager.h"
#include "minibasis.h"
#include "zustand.h"
#include <circle/logger.h>
#include <circle/net/in.h>
#include <circle/net/netconfig.h>
#include <circle/sched/scheduler.h>
#include <circle/timer.h>
#include <circle/util.h>

#define DATEI "SD:/module/basen.txt"
static const char Von[] = "basen";
CFernabgleich *CFernabgleich::s_pIch;

static u32 Ms (void) { return (u32) (CTimer::GetClockTicks64 () / 1000); }
static u32 Hol32 (const u8 *p) { return p[0] | p[1] << 8 | p[2] << 16 | (u32) p[3] << 24; }

CFernabgleich::CFernabgleich (CNetSubSystem *pNetz)
:	CTask (0x20000), m_pNetz (pNetz), m_pSocket (0), m_Leitung (pNetz), m_pServer (0), m_pFern (0), m_ID (0), m_Code (), m_Name ("TafflynOS"), m_nServer (Keiner), m_bNeu (TRUE), m_bServerNeu (FALSE),
	m_Wo (), m_nWo (0), m_pStand (0), m_nStand (0), m_nStandSeit (0), m_nStandKennung (0), m_nStandZeit (0), m_Fehler ()
{
	SetName ("basen");
	Laden ();
}

// Zeilen: Kennung, Code (leer = aus), Name, Server, Host, Port, TLS, Nutzer, Passwort
void CFernabgleich::Laden (void)
{
	static char t[400];
	t[DateiLesen (DATEI, t, sizeof t - 1)] = 0;
	char *f[9] = {};
	unsigned n = 0;
	for (char *p = t; n < 9 && *p;)
	{
		f[n++] = p;
		while (*p && *p != '\n') p++;
		if (*p) *p++ = 0;
	}
	const auto Nimm = [&] (unsigned i, char *z, unsigned nMax) { if (i < n && strlen (f[i]) < nMax) strcpy (z, f[i]); };
	const auto Zahl = [&] (unsigned i) { u32 v = 0; if (i < n) for (const char *p = f[i]; *p >= '0' && *p <= '9'; p++) v = v * 10 + *p - '0'; return v; };
	m_ID = Zahl (0);
	Nimm (1, m_Code, sizeof m_Code), Nimm (2, m_Name, sizeof m_Name);
	m_nServer = Zahl (3) <= Eigener ? Zahl (3) : Keiner;
	Nimm (4, m_Eigen.host, sizeof m_Eigen.host), Nimm (7, m_Eigen.nutzer, sizeof m_Eigen.nutzer), Nimm (8, m_Eigen.passwort, sizeof m_Eigen.passwort);
	if (Zahl (5)) m_Eigen.port = Zahl (5);
	m_Eigen.tls = Zahl (6);
	while (!m_ID) ZufallsBytes ((u8 *) &m_ID, sizeof m_ID);
}
boolean CFernabgleich::Sichern (void)
{
	CString T;
	T.Format ("%u\n%s\n%s\n%u\n%s\n%u\n%u\n%s\n%s\n", m_ID, m_Code, m_Name, m_nServer, m_Eigen.host, m_Eigen.port, m_Eigen.tls ? 1 : 0, m_Eigen.nutzer, m_Eigen.passwort);
	return DateiSchreiben (DATEI, (const char *) T, T.GetLength ());
}

static boolean Sauber (const char *p) { for (; *p; p++) if ((u8) *p < ' ') return FALSE; return TRUE; }
const char *CFernabgleich::Befehl (const char *pWas, const char *pForm, TFeld *pFeld)
{
	static const char Fehlt[] = "Angaben fehlen oder sind zu lang.", Karte[] = "Die SD-Karte nimmt nichts an.";
	if (!strcmp (pWas, "jetzt")) { if (m_pFern) m_pFern->melde (); return ""; }
	if (!strcmp (pWas, "neu"))
	{
		if (m_Code[0]) return "Diese Basis hat schon einen Code.";
		u8 r[13];
		ZufallsBytes (r, sizeof r);
		Fern::neuerCode (r, m_Code);
	}
	else if (!strcmp (pWas, "code"))
	{
		char t[48], z[sizeof m_Code];
		if (!pFeld (pForm, "code", t, sizeof t) || !Fern::ordne (t, z)) return "Der Code hat 20 Zeichen, Buchstaben und Ziffern, ohne I, O, 0 und 1.";
		strcpy (m_Code, z);
	}
	else if (!strcmp (pWas, "aus")) m_Code[0] = 0;
	else if (!strcmp (pWas, "name"))
	{
		char t[sizeof m_Name];
		if (!pFeld (pForm, "name", t, sizeof t) || !t[0] || !Sauber (t)) return "Der Name hat 1 bis 32 Zeichen.";
		strcpy (m_Name, t);
	}
	else if (!strcmp (pWas, "weg"))
	{
		char Art[2], Port[6], Tls[2];
		if (!pFeld (pForm, "art", Art, sizeof Art) || Art[0] < '0' || Art[0] > '2') return Fehlt;
		if (Art[0] == '1' && (!CMeshDienst::Get () || !CMeshDienst::Get ()->ModulZiel ().host[0])) return "Im Funkland ist noch kein MQTT-Server eingetragen.";
		if (Art[0] == '2')
		{
			MqttZiel z;
			if (!pFeld (pForm, "host", z.host, sizeof z.host) || !z.host[0] || !pFeld (pForm, "port", Port, sizeof Port) || !pFeld (pForm, "nutzer", z.nutzer, sizeof z.nutzer)) return Fehlt;
			for (const char *p = z.host; *p; p++) if (!strchr ("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789.-", *p)) return "Der Server ist ein Name oder eine IP-Adresse, ohne Leerzeichen und ohne „https“.";
			unsigned nPort = 0;
			for (const char *p = Port; *p >= '0' && *p <= '9'; p++) nPort = nPort * 10 + *p - '0';
			if (!nPort || nPort > 65535) return "Der Port stimmt nicht.";
			z.port = nPort;
			z.tls = pFeld (pForm, "tls", Tls, sizeof Tls) && *Tls == '1';
			// Ein leeres Passwort lässt das alte stehen, solange Server und Nutzer dieselben sind
			if (!pFeld (pForm, "passwort", z.passwort, sizeof z.passwort)) return Fehlt;
			if (!z.passwort[0] && !strcmp (z.host, m_Eigen.host) && !strcmp (z.nutzer, m_Eigen.nutzer)) strcpy (z.passwort, m_Eigen.passwort);
			if (!Sauber (z.nutzer) || !Sauber (z.passwort)) return Fehlt;
			m_Eigen = z;
		}
		m_nServer = Art[0] - '0';
	}
	else return "Das kann diese Basis nicht.";
	m_bNeu = TRUE;
	return Sichern () ? "" : Karte;
}

void CFernabgleich::Angaben (CString *pZiel) const
{
	CString T;
	const u32 ms = Ms ();
	pZiel->Append ("{\"name\":");
	JsonText (pZiel, m_Name);
	const boolean bModul = CMeshDienst::Get () && CMeshDienst::Get ()->ModulZiel ().host[0];
	T.Format (",\"code\":\"%s\",\"weg\":%u,\"lage\":%u,\"holt\":%s,\"modul\":", m_Code, m_nServer, m_pServer ? (unsigned) m_pServer->lage () : 0, m_pFern && m_pFern->holt () ? "true" : "false");
	pZiel->Append (T);
	JsonText (pZiel, bModul ? CMeshDienst::Get ()->ModulZiel ().host : "");
	pZiel->Append (",\"host\":");
	JsonText (pZiel, m_Eigen.host);
	T.Format (",\"port\":%u,\"tls\":%s,\"nutzer\":", m_Eigen.port, m_Eigen.tls ? "true" : "false");
	pZiel->Append (T);
	JsonText (pZiel, m_Eigen.nutzer);
	pZiel->Append (",\"fehler\":");
	JsonText (pZiel, m_Fehler);
	pZiel->Append (",\"liste\":[");
	for (int i = 0; m_pFern && i < m_pFern->basen (); i++)		// Zeiten in Sekunden vor jetzt, fertig -1 = noch nie
	{
		const Fern::Basis &b = m_pFern->basis (i);
		T.Format ("%s{\"heim\":%s,\"vor\":%u,\"fertig\":%d,\"name\":", i ? "," : "", b.weg == Fern::Heimnetz ? "true" : "false", (ms - b.gehoert) / 1000, b.fertig ? (int) ((ms - b.fertig) / 1000) : -1);
		pZiel->Append (T);
		JsonText (pZiel, b.name);
		pZiel->Append ("}");
	}
	pZiel->Append ("]}");
}

// ---------------------------------------------------------------- Was die anderen von hier brauchen und umgekehrt
int CFernabgleich::liste (Fern::Eintrag *z, int nMax)
{
	static lager::TStand L[Fern::kListe];
	const int n = lager::Liste (L, nMax < Fern::kListe ? nMax : Fern::kListe);
	for (int i = 0; i < n; i++) z[i] = {L[i].nKennung, L[i].nFassung, L[i].nZeit, L[i].nBytes, (bool) L[i].bApp};
	return n;
}
bool CFernabgleich::lies (uint32_t nKennung, uint32_t nAb, uint8_t *z, size_t n)
{
	Fern::Eintrag L[Fern::kListe];
	const Fern::Eintrag *e = 0;
	for (int i = 0, k = liste (L, Fern::kListe); i < k; i++) if (L[i].kennung == nKennung) e = &L[i];
	if (!e) return false;
	if (!m_pStand || m_nStandKennung != nKennung || m_nStandZeit != e->zeit || m_nStand != e->bytes)
	{
		delete [] m_pStand;
		m_pStand = new u8[m_nStand = e->bytes];
		m_nStandKennung = nKennung, m_nStandZeit = e->zeit;
		if (m_pStand && lager::Lies (nKennung, m_pStand, m_nStand) != m_nStand) { delete [] m_pStand; m_pStand = 0; }
	}
	m_nStandSeit = CTimer::Get ()->GetUptime ();
	if (!m_pStand || nAb > m_nStand || n > m_nStand - nAb) return false;
	memcpy (z, m_pStand + nAb, n);
	return true;
}
bool CFernabgleich::fehlt (const Fern::Eintrag &e) { return lager::Fehlt (e.kennung, e.fassung, e.zeit); }
void CFernabgleich::nimm (const Fern::Eintrag &e, const uint8_t *p)
{
	const char *pFehler = lager::Nimm (p, e.bytes, 0, e.app, e.zeit ? e.zeit : 1);
	m_Fehler[0] = 0;
	if (strlen (pFehler) < sizeof m_Fehler) strcpy (m_Fehler, pFehler);
}
size_t CFernabgleich::wahl (bool bOrt, uint8_t *z, size_t nMax)
{
	if (!CModulDienst::Get ()) return 0;
	CString A;
	CModulDienst::Get ()->AbgleichJson (&A, bOrt);
	if (A.GetLength () > nMax) return 0;
	memcpy (z, (const char *) A, A.GetLength ());
	return A.GetLength ();
}
void CFernabgleich::wahlDa (const uint8_t *p, size_t n, bool bOrt)
{
	if (!n) return;
	char *t = new char[n + 1];
	if (!t) return;
	memcpy (t, p, n), t[n] = 0;
	CString Hin[2];		// Was dort fehlt, sagt schon die eigene Vorstellung
	if (bOrt || !strstr (t, "\"ort\"")) CMiniBasis::Uebernimm (t, Hin);
	delete [] t;
}
void CFernabgleich::zufall (uint8_t *z, size_t n) { ZufallsBytes (z, n); }

// ---------------------------------------------------------------- Wege
void CFernabgleich::sende (uint8_t nWege, const uint8_t *p, size_t n)
{
	if (nWege & Fern::Heimnetz)
	{
		CIPAddress An;
		An.Set (*m_pNetz->GetConfig ()->GetBroadcastAddress ());
		const u32 nAn = Hol32 (p + 8);
		for (unsigned i = 0; nAn && i < m_nWo; i++) if (m_Wo[i].nID == nAn) An.Set (m_Wo[i].nIP);
		m_pSocket->SendTo (p, n, MSG_DONTWAIT, An, Anschluss);
	}
	if (nWege & Fern::Server && m_pServer && m_pServer->mqtt.da ())
	{
		char Thema[64] = "tafflyn/abgleich/";
		strcat (Thema, m_pFern->treffpunkt ());
		m_pServer->mqtt.sende (Thema, p, n);
	}
}
void CFernabgleich::Gekommen (void *pWer, const char *, const uint8_t *p, size_t n)
{
	CFernabgleich *q = (CFernabgleich *) pWer;
	if (!q->m_pFern) return;
	q->m_bDrin = TRUE;		// Speichern gibt zwischendurch ab, Neu() darf ihn solange nicht wegwerfen
	q->m_pFern->empfang (Fern::Server, p, n, Ms (), plattform::uhrzeit ());
	q->m_bDrin = FALSE;
}
void CFernabgleich::Neu (void)
{
	m_bNeu = FALSE, m_bServerNeu = TRUE;
	delete m_pFern, m_pFern = 0;
	m_nWo = 0, m_Fehler[0] = 0;
	if (!m_Code[0]) return;
	m_pFern = new Fern (*this, m_ID, m_Name);
	if (!m_pFern->code (m_Code)) delete m_pFern, m_pFern = 0;
}
void CFernabgleich::ServerNeu (void)
{
	m_bServerNeu = FALSE;
	if (m_pServer) m_pServer->trenne ();
	delete m_pServer, m_pServer = 0;
	m_Ziel = MqttZiel ();
	if (!m_pFern) return;
	if (m_nServer == Keiner || (m_nServer == Modul && !CMeshDienst::Get ())) return;	// ohne das Modul TafflynMesh gibt es den Dienst nicht
	m_Ziel = m_nServer == Modul ? CMeshDienst::Get ()->ModulZiel () : m_Eigen;
	m_Ziel.unterschrift = false;
	if (!m_Ziel.host[0]) return;
	m_pServer = new MqttZugang (m_Leitung, m_Ziel);
	m_pServer->mqtt.empfaenger (Gekommen, this);
}
void CFernabgleich::Servertakt (u32 ms)
{
	if (m_nServer == Modul && CMeshDienst::Get ())		// im Funkland geändert?
	{
		const MqttZiel &z = CMeshDienst::Get ()->ModulZiel ();
		if (strcmp (z.host, m_Ziel.host) || z.port != m_Ziel.port || z.tls != m_Ziel.tls || z.ws != m_Ziel.ws || strcmp (z.nutzer, m_Ziel.nutzer) || strcmp (z.passwort, m_Ziel.passwort)) { m_bServerNeu = TRUE; return; }
	}
	if (!m_pServer) return;
	char Kennung[40];
	CString T;
	T.Format ("tafflyn_abgleich_%08x", m_ID);
	strcpy (Kennung, T);
	if (!m_pServer->takt (ms, Kennung) || !m_pFern || m_bServerNeu) return;
	char Thema[64] = "tafflyn/abgleich/";
	strcat (Thema, m_pFern->treffpunkt ());
	m_pServer->mqtt.abonniere (Thema);
	m_pFern->melde ();
}

void CFernabgleich::Serverlauf (void)
{
	while (1)
	{
		if (m_bServerNeu) ServerNeu ();
		if (m_pFern) Servertakt (Ms ());
		CScheduler::Get ()->MsSleep (m_pServer ? 10 : 200);
	}
}
class CFernServer : public CTask
{
public:
	CFernServer (CFernabgleich *p) : CTask (0x20000), m_p (p) { SetName ("basenserver"); }
	void Run (void) override { m_p->Serverlauf (); }
private:
	CFernabgleich *m_p;
};

void CFernabgleich::Run (void)
{
	m_pSocket = new CSocket (m_pNetz, IPPROTO_UDP);
	if (m_pSocket->Bind (Anschluss) < 0 || m_pSocket->SetOptionBroadcast (TRUE) < 0) { CLogger::Get ()->Write (Von, LogError, "Anschluss belegt"); return; }
	new CFernServer (this);
	static u8 p[FRAME_BUFFER_SIZE];
	u32 nTakt = 0;
	while (1)
	{
		CIPAddress IP;
		u16 nPort;
		int n;
		if (m_bNeu && !m_bDrin) Neu ();
		while ((n = m_pSocket->ReceiveFrom (p, sizeof p, MSG_DONTWAIT, &IP, &nPort)) > 0)
		{
			if (!m_pFern || n < 24) continue;
			const u32 ms = Ms (), nID = Hol32 (p + 4);
			// Woher eine Basis kommt, zählt erst, wenn sie sich mit dem Code ausgewiesen hat
			m_pFern->empfang (Fern::Heimnetz, p, n, ms, plattform::uhrzeit ());
			for (int i = 0; i < m_pFern->basen (); i++)
			{
				if (m_pFern->basis (i).id != nID || m_pFern->basis (i).gehoert != ms) continue;
				unsigned k = 0;
				while (k < m_nWo && m_Wo[k].nID != nID) k++;
				if (k == m_nWo) k = m_nWo < Fern::kBasen ? m_nWo++ : 0;
				m_Wo[k] = {nID, (u32) IP};
			}
		}
		const u32 ms = Ms ();
		if (m_pFern && !m_bNeu && ms - nTakt >= 200) nTakt = ms, m_pFern->takt (ms, plattform::uhrzeit ());
		if (m_pStand && CTimer::Get ()->GetUptime () - m_nStandSeit > 30) delete [] m_pStand, m_pStand = 0;
		CScheduler::Get ()->MsSleep (m_pFern ? 10 : 200);
	}
}
