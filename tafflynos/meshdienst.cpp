// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
#include "meshdienst.h"
#include "mesh/openhopsuche.h"
#include "mesh/tafflynmesh.h"
#include "bruecke.h"
#include "monitor.h"
#include "postdienst.h"
#include "zustand.h"
#include <circle/cputhrottle.h>
#include <circle/logger.h>
#include <circle/net/dnsclient.h>
#include <circle/net/in.h>
#include <circle/sched/scheduler.h>
#include <circle/timer.h>
#include <circle/util.h>
#include <fatfs/ff.h>
#include <tafflyn/minitunnel.hpp>

#define ORDNER "SD:/mesh"
#define MODEM ORDNER "/modem.txt"
#define MQTT ORDNER "/mqtt.txt"
#define FUNKLAND ORDNER "/funkland.txt"
#define ORT ORDNER "/ort.txt"
#define APRS ORDNER "/aprs.txt"
static const char Von[] = "mesh";
CMeshDienst *CMeshDienst::s_pIch = 0;
CNetSubSystem *CMeshDienst::s_pNetz = 0;

// ---------------------------------------------------------------- was TafflynMesh vom System braucht
static const char *Pfad (const char *p)
{
	static char z[80];
	strcpy (z, ORDNER "/");
	unsigned n = strlen (z);
	for (p += *p == '/'; *p && n < sizeof z - 1; p++) z[n++] = *p == '/' ? '_' : *p;
	z[n] = 0;
	return z;
}
namespace ablage {
bool da (const char *p) { return DateiDa (Pfad (p)); }
size_t lies (const char *p, uint8_t *z, size_t n) { return DateiLesen (Pfad (p), z, n); }
bool schreibe (const char *p, const uint8_t *d, size_t n) { return DateiSchreiben (Pfad (p), d, n); }
bool loesche (const char *p) { return DateiWeg (Pfad (p)); }
}
unsigned long micros (void) { return CTimer::GetClockTicks64 (); }
unsigned long millis (void) { return CTimer::GetClockTicks64 () / 1000; }
void delay (unsigned long ms) { CScheduler::Get ()->MsSleep (ms); }
namespace plattform {
void zufall (uint8_t *z, size_t n) { ZufallsBytes (z, n); }
uint32_t uhrzeit () { const unsigned t = CTimer::Get ()->GetUniversalTime (); return t > 1780000000 ? t : 0; }	// davor hat noch kein Zeitserver geantwortet
float grad () { return CCPUThrottle::Get ()->GetTemperature (); }
void neustart () { g_Zustand.bNeustart = TRUE; }
void protokoll (const char *z) { CLogger::Get ()->Write (Von, LogNotice, "%s", z); }
}

// ---------------------------------------------------------------- Leitung zum Modem
boolean CModemLeitung::Verbinden (const CIPAddress &rIP, u16 nPort)
{
	trenne ();
	CSocket *p = new CSocket (m_pNetz, IPPROTO_TCP);
	if (p->Connect (rIP, nPort) < 0) { delete p; return FALSE; }
	m_nDa = m_nAb = 0;
	m_pSocket = p;
	return TRUE;
}
bool CModemLeitung::verbinde (const char *pHost, uint16_t nPort)
{
	CIPAddress IP;
	CDNSClient DNS (m_pNetz);
	return DNS.Resolve (pHost, &IP) && Verbinden (IP, nPort);
}
void CModemLeitung::trenne (void) { CSocket *p = m_pSocket; m_pSocket = 0; delete p; }
int CModemLeitung::lies (uint8_t *pZiel, int nMax)
{
	if (m_nAb == m_nDa)
	{
		if (!m_pSocket) return 0;
		m_nAb = 0;
		m_nDa = m_pSocket->Receive (m_Puffer, sizeof m_Puffer, MSG_DONTWAIT);
		if (m_nDa < 0) { m_nDa = 0; trenne (); return 0; }
	}
	const int n = m_nDa - m_nAb < nMax ? m_nDa - m_nAb : nMax;
	memcpy (pZiel, m_Puffer + m_nAb, n);
	m_nAb += n;
	return n;
}
bool CModemLeitung::schreibe (const uint8_t *p, int n) { return m_pSocket && m_pSocket->Send (p, n, MSG_DONTWAIT) == n; }

// ---------------------------------------------------------------- Aufgabe
CMeshDienst::CMeshDienst (CNetSubSystem *pNetz)
:	CTask (0x20000), m_pNetz (pNetz), m_Leitung (pNetz), m_pSuche (0), m_nFunde (0), m_pObserver (), m_ModulLeitung (pNetz), m_pModul (0), m_pFrage (0), m_nLauf (0),
	m_bModulNeu (FALSE), m_bLuecke (FALSE), m_IP (), m_Token (), m_nPort (0), m_Owner (), m_Mail (), m_nTage (30), m_bZeigen (FALSE), m_pAprs (0), m_bLaeuft (FALSE), m_bNeu (FALSE), m_nGleich (0), m_Neu (NeuNichts), m_nNeuProzent (0), m_nNeuVersuch (0), m_pNeuFehler (""), m_Passwort (), m_NeuIP (), m_Werte (), m_WeiterIP ()
{
	SetName ("mesh");
}

// ---------------------------------------------------------------- MQTT
CObserverDienst::CObserverDienst (CNetSubSystem *pNetz, const Observer::Wahl &rWahl)
:	CTask (0x20000), m_Leitung (pNetz), m_pObserver (new Observer (m_Leitung, rWahl)), m_bEnde (FALSE)
{
	SetName ("observer");
}
void CObserverDienst::Run (void)
{
	while (!m_bEnde)
	{
		m_pObserver->takt (millis ());
		CScheduler::Get ()->MsSleep (20);
	}
	m_pObserver->ende ();
	CScheduler::Get ()->MsSleep (200);	// die Abmeldung soll noch hinaus
}

// Je Zeile ein Server, Felder mit Tabulator getrennt: Platz (0 bis 3, M für das Modul), Host, Port, Schalter, Ort oder Brücke, Nutzer, Passwort, Geheimwort
boolean CMeshDienst::MqttSpeichern (void)
{
	CString Text, Z;
	for (unsigned i = 0; i <= Observers; i++)
	{
		const boolean bM = i == Observers;
		const MqttZiel &q = bM ? m_Modul.ziel : m_Wahl[i].ziel;
		if (!q.host[0]) continue;
		Z.Format ("%c\t%s\t%u\t%u\t%s\t%s\t%s\t%s\n", bM ? 'M' : '0' + i, q.host, q.port, (unsigned) (q.tls | q.ws << 1 | q.unterschrift << 2 | (!bM && m_Wahl[i].bleibt) << 3),
			  bM ? m_Modul.bruecke : m_Wahl[i].ort, q.nutzer, q.passwort, bM ? m_Modul.geheim : "");
		Text.Append (Z);
	}
	return DateiSchreiben (MQTT, (const char *) Text, Text.GetLength ());
}

static unsigned Zahl (const char *p) { unsigned v = 0; for (; *p >= '0' && *p <= '9' && v < 100000; p++) v = v * 10 + *p - '0'; return v; }

void CMeshDienst::MqttLaden (void)
{
	static char t[1600];
	t[DateiLesen (MQTT, t, sizeof t - 1)] = 0;
	for (char *z = t, *pNaechste; *z; z = pNaechste)
	{
		pNaechste = strchr (z, '\n');
		if (!pNaechste) return;
		*pNaechste++ = 0;
		char *f[8] = {z};
		unsigned n = 1;
		for (char *p = z; *p && n < 8; p++) if (*p == '\t') *p = 0, f[n++] = p + 1;
		Observer::Wahl w;
		MqttModul::Wahl m;
		const boolean bM = *f[0] == 'M';
		if (n < 8 || strlen (f[1]) >= sizeof w.ziel.host || strlen (f[4]) >= (bM ? sizeof m.bruecke : sizeof w.ort) || strlen (f[7]) >= sizeof m.geheim || strlen (f[5]) >= sizeof w.ziel.nutzer || strlen (f[6]) >= sizeof w.ziel.passwort) continue;
		strcpy (w.ziel.host, f[1]), strcpy (bM ? m.bruecke : w.ort, f[4]), strcpy (m.geheim, f[7]), strcpy (w.ziel.nutzer, f[5]), strcpy (w.ziel.passwort, f[6]);
		w.ziel.port = Zahl (f[2]);
		const unsigned s = Zahl (f[3]);
		w.ziel.tls = s & 1, w.ziel.ws = s & 2, w.ziel.unterschrift = s & 4, w.bleibt = s & 8;
		if (bM) m.ziel = w.ziel, m_Modul = m;
		else if (*f[0] >= '0' && *f[0] < '0' + (int) Observers) m_Wahl[*f[0] - '0'] = w;
	}
}

// Für das Funkland: Besitzer, E-Mail und wie viele Tage eine stille Station bleibt, je eine Zeile
void CMeshDienst::FunklandLaden (void)
{
	char t[160];
	t[DateiLesen (FUNKLAND, t, sizeof t - 1)] = 0;
	char *f[3] = {t, 0, 0};
	unsigned i = 0;
	for (char *p = t; *p; p++) if (*p == '\n') { *p = 0; if (i < 2) f[++i] = p + 1; }
	if (f[2])
	{
		if (strlen (f[0]) < sizeof m_Owner) strcpy (m_Owner, f[0]);
		if (strlen (f[1]) < sizeof m_Mail) strcpy (m_Mail, f[1]);
		m_nTage = Zahl (f[2]);
	}
	tafflynmesh::besitzer (m_Owner, m_Mail);
	tafflynmesh::behalte (m_nTage);
}
const char *CMeshDienst::FunklandSetzen (const char *pOwner, const char *pMail, unsigned nTage)
{
	char o[65];
	const unsigned n = strlen (pOwner);
	if (n && n != 64) return "Der Schlüssel hat genau 64 Zeichen. Du findest ihn in der MeshCore-App in deinem Profil.";
	for (unsigned i = 0; i <= n; i++)
	{
		const char c = pOwner[i];
		if (c && !strchr ("0123456789abcdefABCDEF", c)) return "Im Schlüssel stehen nur Ziffern und die Buchstaben A bis F.";
		o[i] = c >= 'a' ? c - 32 : c;
	}
	if (strlen (pMail) >= sizeof m_Mail || (*pMail && !strchr (pMail, '@'))) return "Die E-Mail-Adresse stimmt nicht.";
	for (const char *p = pMail; *p; p++) if (*p <= ' ' || strchr ("\"\\<>", *p)) return "Die E-Mail-Adresse stimmt nicht.";
	if (nTage > 3650) return "Höchstens 3650 Tage.";
	const boolean bNeu = strcmp (o, m_Owner) || strcmp (pMail, m_Mail);
	strcpy (m_Owner, o), strcpy (m_Mail, pMail), m_nTage = nTage;
	tafflynmesh::besitzer (m_Owner, m_Mail);
	tafflynmesh::behalte (m_nTage);
	CString T;
	T.Format ("%s\n%s\n%u\n", m_Owner, m_Mail, m_nTage);
	if (!DateiSchreiben (FUNKLAND, (const char *) T, T.GetLength ())) return "Die SD-Karte nimmt nichts an.";
	// Der Besitzer steht in der Anmeldung: Observer melden sich damit neu an, Schalter() startet sie wieder
	if (bNeu) for (unsigned i = 0; i < Observers; i++) if (m_pObserver[i] && m_Wahl[i].ziel.unterschrift) m_pObserver[i]->Beenden (), m_pObserver[i] = 0;
	return "";
}

// ---------------------------------------------------------------- eigener Ort und APRS
CAprsDienst::CAprsDienst (CNetSubSystem *pNetz, const Aprs::Wahl &rWahl)
:	CTask (0x20000), m_Leitung (pNetz), m_pAprs (new Aprs (m_Leitung, rWahl)), m_bEnde (FALSE)
{
	SetName ("aprs");
}
void CAprsDienst::Run (void)
{
	u64 nArbeit = 0, nZeit = 0;
	CMonitor::Arbeit (&nArbeit, &nZeit);
	Aprs::Werte w = {};
	for (unsigned nAb = 0; !m_bEnde; )
	{
		const unsigned t = CTimer::Get ()->GetUptime ();
		if (t >= nAb)		// Prozessorlast über eine Minute gemittelt
		{
			u64 a, z;
			CMonitor::Arbeit (&a, &z);
			w.last = z > nZeit ? (a - nArbeit) * 100 / (z - nZeit) : 0;
			nArbeit = a, nZeit = z, nAb = t + 60;
			w.grad = plattform::grad ();
			w.speicher = CMonitor::Get () ? CMonitor::Get ()->Speicher () : 0;
		}
		m_pAprs->takt (millis (), w);
		CScheduler::Get ()->MsSleep (50);
	}
	m_pAprs->ende ();
}

static int Ganz (const char *p) { const boolean bMinus = *p == '-'; int v = 0; for (p += bMinus; *p >= '0' && *p <= '9' && v < 200000000; p++) v = v * 10 + *p - '0'; return bMinus ? -v : v; }
void CMeshDienst::OrtLaden (void)	// ort.txt: Breite, Länge, zeigen. aprs.txt: Host, Port, Rufzeichen, Passcode, Umkreis, Schalter. Je eine Zeile
{
	char t[200];
	auto Zeilen = [&] (const char *pDatei, char **f, unsigned nMax)
	{
		t[DateiLesen (pDatei, t, sizeof t - 1)] = 0;
		unsigned n = 0;
		for (char *p = t, *q; n < nMax && (q = strchr (p, '\n')); p = q + 1) *q = 0, f[n++] = p;
		return n == nMax;
	};
	char *f[6];
	if (Zeilen (ORT, f, 3)) m_Aprs.lat = Ganz (f[0]), m_Aprs.lon = Ganz (f[1]), m_bZeigen = *f[2] == '1', m_Aprs.ort = TRUE;
	if (Zeilen (APRS, f, 6) && strlen (f[0]) < sizeof m_Aprs.host && strlen (f[2]) < sizeof m_Aprs.ruf && strlen (f[3]) < sizeof m_Aprs.code)
	{
		strcpy (m_Aprs.host, f[0]), strcpy (m_Aprs.ruf, f[2]), strcpy (m_Aprs.code, f[3]);
		m_Aprs.port = Zahl (f[1]), m_Aprs.umkreis = Zahl (f[4]);
		const unsigned s = Zahl (f[5]);
		m_Aprs.eigene = s & 1, m_Aprs.mesh = s & 2, m_Aprs.teilnehmer = s & 4;
	}
}
void CMeshDienst::AprsNeu (void)
{
	if (m_pAprs) m_pAprs->Beenden (), m_pAprs = 0;		// Schalter() startet ihn wieder
}
boolean CMeshDienst::AprsSetzen (Aprs::Wahl w)
{
	if (!strcmp (w.code, "*")) strcpy (w.code, m_Aprs.code);
	w.ort = m_Aprs.ort, w.lat = m_Aprs.lat, w.lon = m_Aprs.lon;
	CString T;
	T.Format ("%s\n%u\n%s\n%s\n%u\n%u\n", w.host, w.port, w.ruf, w.code, w.umkreis, (unsigned) (w.eigene | w.mesh << 1 | w.teilnehmer << 2));
	if (!DateiSchreiben (APRS, (const char *) T, T.GetLength ())) return FALSE;
	m_Aprs = w;
	AprsNeu ();
	return TRUE;
}
boolean CMeshDienst::OrtSetzen (boolean bDa, int nLat, int nLon, boolean bZeigen)
{
	bZeigen = bZeigen && bDa;
	CString T;
	T.Format ("%d\n%d\n%u\n", nLat, nLon, bZeigen ? 1 : 0);
	if (bDa ? !DateiSchreiben (ORT, (const char *) T, T.GetLength ()) : !DateiWeg (ORT)) return FALSE;
	m_Aprs.ort = bDa, m_Aprs.lat = nLat, m_Aprs.lon = nLon;
	if (bZeigen || m_bZeigen)		// MeshCore bekommt nur den groben Ort, und nur solange er gezeigt werden soll
	{
		static char Antwort[220];
		const int l[2] = {bZeigen ? Aprs::grob (nLat) / 10000 : 0, bZeigen ? Aprs::grob (nLon) / 10000 : 0};
		for (unsigned i = 0; i < 2; i++)
		{
			const int a = l[i] < 0 ? -l[i] : l[i];
			T.Format ("set %s %s%d.%02d", i ? "lon" : "lat", l[i] < 0 ? "-" : "", a / 100, a % 100);
			tafflynmesh::befehl (T, Antwort);
		}
		tafflynmesh::befehl (bZeigen ? "set advert.loc prefs" : "set advert.loc none", Antwort);
	}
	m_bZeigen = bZeigen;
	AprsNeu ();
	return TRUE;
}

boolean CMeshDienst::ObserverSetzen (unsigned nNr, const Observer::Wahl &rWahl)
{
	if (nNr >= Observers) return FALSE;
	m_Wahl[nNr] = rWahl;
	if (!MqttSpeichern ()) return FALSE;
	if (m_pObserver[nNr]) m_pObserver[nNr]->Beenden ();
	m_pObserver[nNr] = rWahl.ziel.host[0] && modul::An (modul::Observer) ? new CObserverDienst (m_pNetz, rWahl) : 0;
	return TRUE;
}
boolean CMeshDienst::ModulSetzen (const MqttModul::Wahl &rWahl) { m_Modul = rWahl; m_bModulNeu = TRUE; return MqttSpeichern (); }

// Wer aus ist, meldet nichts mehr und hält keine Verbindung
void CMeshDienst::Schalter (void)
{
	const boolean bO = modul::An (modul::Observer), bL = modul::An (modul::Luecke);
	for (unsigned i = 0; i < Observers; i++)
	{
		if (!bO && m_pObserver[i]) m_pObserver[i]->Beenden (), m_pObserver[i] = 0;
		else if (bO && !m_pObserver[i] && m_Wahl[i].ziel.host[0]) m_pObserver[i] = new CObserverDienst (m_pNetz, m_Wahl[i]);
	}
	const boolean bA = modul::An (modul::Aprs) && m_Aprs.ruf[0];
	if (!bA) AprsNeu (); else if (!m_pAprs) m_pAprs = new CAprsDienst (m_pNetz, m_Aprs);
	if (bL != m_bLuecke) m_bLuecke = bL, m_bModulNeu = TRUE;
}

void CMeshDienst::Laden (void)	// IP, Port und Token, je eine Zeile
{
	char t[100];
	const unsigned n = DateiLesen (MODEM, t, sizeof t - 1);
	t[n] = 0;
	char *pZeile[3] = {t, 0, 0};
	unsigned i = 0;
	for (char *p = t; *p; p++) if (*p == '\n' || *p == '\r') { if (*p == '\n' && i < 2) pZeile[++i] = p + 1; *p = 0; }
	if (!pZeile[1] || strlen (pZeile[0]) >= sizeof m_IP) return;
	strcpy (m_IP, pZeile[0]);
	m_nPort = 0;
	for (const char *p = pZeile[1]; *p >= '0' && *p <= '9' && m_nPort < 65536; p++) m_nPort = m_nPort * 10 + *p - '0';
	if (pZeile[2] && strlen (pZeile[2]) < sizeof m_Token) strcpy (m_Token, pZeile[2]);
}

boolean IPLesen (const char *p, u8 *pZiel)
{
	for (unsigned i = 0; i < 4; i++)
	{
		unsigned v = 0, n = 0;
		for (; *p >= '0' && *p <= '9' && n < 4; p++, n++) v = v * 10 + *p - '0';
		if (!n || v > 255 || *p != (i < 3 ? '.' : 0)) return FALSE;
		pZiel[i] = v;
		p++;
	}
	return TRUE;
}

boolean CMeshDienst::Modem (const char *pIP, unsigned nPort, const char *pToken)
{
	u8 IP[4];
	if (*pIP && (!IPLesen (pIP, IP) || !nPort || nPort > 65535 || strlen (pToken) >= sizeof m_Token)) return FALSE;
	if (*pIP)
	{
		CString Text;
		Text.Format ("%s\n%u\n%s\n", pIP, nPort, pToken);
		if (!DateiSchreiben (MODEM, (const char *) Text, Text.GetLength ())) return FALSE;
	}
	else DateiWeg (MODEM);
	strcpy (m_IP, pIP);
	strcpy (m_Token, *pIP ? pToken : "");
	m_nPort = nPort;
	m_bNeu = TRUE;
	return TRUE;
}

CMeshDienst::TFund *CMeshDienst::Fund (const char *pIP)
{
	unsigned i = 0;
	while (i < m_nFunde && strcmp (m_Fund[i].IP, pIP)) i++;
	if (i == sizeof m_Fund / sizeof m_Fund[0] || strlen (pIP) >= sizeof m_Fund[0].IP) return 0;
	if (i == m_nFunde) memset (&m_Fund[m_nFunde++], 0, sizeof m_Fund[0]), strcpy (m_Fund[i].IP, pIP);
	return &m_Fund[i];
}
void CMeshDienst::OpenHopFund (const u8 *p, unsigned n, const char *pIP)
{
	static struct { char IP[16], Board[20]; unsigned nBis; } Kennt[16];	// die Webseite nur alle zehn Minuten fragen, solange wartet der Funk
	static unsigned nNaechster = 0;
	char Name[33], Board[20] = "";
	if (strlen (pIP) >= sizeof Kennt[0].IP || !openhopsuche::antwort (p, n, Name, sizeof Name)) return;
	const unsigned t = CTimer::Get ()->GetUptime ();
	unsigned i = 0;
	while (i < 16 && strcmp (Kennt[i].IP, pIP)) i++;
	if (i == 16 || t >= Kennt[i].nBis)
	{
		if (i == 16) i = nNaechster++ % 16;
		CModemLeitung L (m_pNetz);
		if (!openhopsuche::istOpenHop (L, pIP, Board, sizeof Board)) Board[0] = 0;
		strcpy (Kennt[i].IP, pIP), strcpy (Kennt[i].Board, Board);
		Kennt[i].nBis = t + (Board[0] ? 600 : 120);
	}
	TFund *pF = Kennt[i].Board[0] ? Fund (pIP) : 0;
	if (!pF || (pF->nGesehen && !pF->bOpenHop)) return;		// antwortet schon als unseres
	strcpy (pF->Name, Name);
	strcpy (pF->Version, Kennt[i].Board);
	pF->nPort = 5055, pF->bToken = FALSE, pF->bOpenHop = TRUE;
	pF->nGesehen = t ? t : 1;
}

void CMeshDienst::Suchen (void)
{
	const unsigned t = CTimer::Get ()->GetUptime ();
	static unsigned nWieder = 0;
	if (t >= nWieder)
	{
		nWieder = t + (m_IP[0] ? 60 : 5);
		CIPAddress Alle;
		Alle.SetBroadcast ();
		m_pSuche->SendTo ("TMODEM?", 7, MSG_DONTWAIT, Alle, 5055);
		static const u8 Gruppe[] = {224, 0, 0, 251};
		m_pSuche->SendTo (openhopsuche::kFrage, sizeof openhopsuche::kFrage, MSG_DONTWAIT, CIPAddress (Gruppe), 5353);
	}
	for (unsigned i = 0; i < m_nFunde;) if (t - m_Fund[i].nGesehen > 150) m_Fund[i] = m_Fund[--m_nFunde]; else i++;
	static char b[FRAME_BUFFER_SIZE + 1];
	CIPAddress Von2;
	u16 nPort;
	const int n = m_pSuche->ReceiveFrom (b, FRAME_BUFFER_SIZE, MSG_DONTWAIT, &Von2, &nPort);
	if (n > 0 && nPort == 5353)
	{
		CString Wer;
		Von2.Format (&Wer);
		OpenHopFund ((const u8 *) b, n, Wer);
		return;
	}
	if (n < 9 || n > 100 || memcmp (b, "TMODEM!", 7)) return;
	b[n] = 0;
	char *p[4] = {b + 7, 0, 0, 0};	// Port|Name|Version|Token nötig
	for (unsigned i = 1; i < 4; i++) { p[i] = strchr (p[i-1], '|'); if (!p[i]) return; *p[i]++ = 0; }
	CString IP;
	Von2.Format (&IP);
	if (strlen (p[1]) >= sizeof m_Fund[0].Name || strlen (p[2]) >= sizeof m_Fund[0].Version) return;
	TFund *pF = Fund (IP);
	if (!pF) return;
	TFund &F = *pF;
	F.bOpenHop = FALSE;
	strcpy (F.Name, p[1]);
	strcpy (F.Version, p[2]);
	F.nPort = 0;
	for (const char *q = p[0]; *q >= '0' && *q <= '9'; q++) F.nPort = F.nPort * 10 + *q - '0';
	F.bToken = *p[3] == '1';
	F.nGesehen = t;
	if (!m_IP[0] && t < m_nGleich && !F.bToken) m_nGleich = 0, Modem (F.IP, F.nPort, "");
}
void CMeshDienst::Erwarten (void) { if (!m_IP[0]) m_nGleich = CTimer::Get ()->GetUptime () + 300; }

// ---------------------------------------------------------------- TafflynOS Mini über den MQTT-Server
boolean CMeshDienst::MiniFund (int i, char *pKennung, char *pName, boolean *pTaugt) const
{
	if (!m_pModul || i >= m_pModul->funde ()) return FALSE;
	strcpy (pKennung, m_pModul->fund (i).kennung), strcpy (pName, m_pModul->fund (i).name);
	*pTaugt = m_pModul->istMini (i);
	return TRUE;
}
void CMeshDienst::MiniTakt (void)
{
	if (!m_pFrage || m_pFrage->bUnterwegs || !m_pModul->da ()) return;
	ZufallsBytes ((u8 *) &m_nLauf, sizeof m_nLauf);
	tafflyn::minitunnel::Paket P;
	P.lauf = m_nLauf, P.zeit = plattform::uhrzeit ();
	m_pFrage->bUnterwegs = TRUE;
	static u8 b[tafflyn::minitunnel::kPaket];
	for (; m_pFrage && P.nr * tafflyn::minitunnel::kStueck < m_pFrage->nHin; P.nr++)	// beim Senden kommen andere Aufgaben dran
	{
		const unsigned n = tafflyn::minitunnel::packe (m_pModul->geheim (), m_pFrage->Mini, P, m_pFrage->pHin, m_pFrage->nHin, b);
		if (!m_pModul->zurMini (m_pFrage->Mini, b, n)) return;
	}
}
void CMeshDienst::MiniAntwort (void *pIch, const char *pMini, const uint8_t *p, size_t n)
{
	CMeshDienst &D = *(CMeshDienst *) pIch;
	TMiniFrage *const F = D.m_pFrage;
	static tafflyn::minitunnel::Sammler S (0, 0);
	tafflyn::minitunnel::Paket P;
	if (!F || !F->bUnterwegs || F->nStatus || strcmp (F->Mini, pMini) || !tafflyn::minitunnel::lies (D.m_pModul->geheim (), pMini, 'r', p, n, plattform::uhrzeit (), P) || P.lauf != D.m_nLauf) return;
	if (!P.nr) S = tafflyn::minitunnel::Sammler (F->pHer, F->nMax);
	if (S.nimm (P)) F->nHer = S.n (), F->nStatus = P.status;
}

void CMeshDienst::Run (void)
{
	Laden ();
	MqttLaden ();
	FunklandLaden ();
	OrtLaden ();
	m_bModulNeu = TRUE;
	m_pSuche = new CSocket (m_pNetz, IPPROTO_UDP);
	if (m_pSuche->Bind (5056) < 0 || m_pSuche->SetOptionBroadcast (TRUE) < 0) CLogger::Get ()->Write (Von, LogWarning, "Modemsuche geht nicht");
	// Ohne Uhr wären die eigenen Vorstellungen für andere veraltet: kurz auf den Zeitserver warten
	for (unsigned i = 0; i < 100 && !plattform::uhrzeit (); i++) CScheduler::Get ()->MsSleep (200);
	tafflynmesh::starte (&m_Leitung, m_Token);
	postdienst::Starten ();
	m_bLaeuft = TRUE;
	unsigned nWieder = 0;
	while (1)
	{
		Schalter ();
		if (m_bNeu)
		{
			m_bNeu = FALSE;
			m_Leitung.trenne ();
			tafflynmesh::takt ();
			tafflynmesh::neuesModem (&m_Leitung, m_Token);
			nWieder = 0;
		}
		if (m_bModulNeu)
		{
			m_bModulNeu = FALSE;
			tafflynmesh::zweites (0);
			if (m_pModul) m_pModul->ende ();
			delete m_pModul;
			m_pModul = m_bLuecke && m_Modul.ziel.host[0] ? new MqttModul (m_ModulLeitung, m_Modul) : 0;
			if (m_pModul) m_pModul->hoerer (MiniAntwort, this);
			tafflynmesh::zweites (m_pModul);
		}
		if (!modul::An (modul::Mesh))	// ruht. Das Modem ist dann für andere frei
		{
			if (m_Leitung.verbunden ()) m_Leitung.trenne (), tafflynmesh::takt ();
			m_nFunde = 0;
			nWieder = 0;
			CScheduler::Get ()->MsSleep (200);
			continue;
		}
		if (m_pModul) m_pModul->takt (millis ()), MiniTakt ();
		const unsigned t = CTimer::Get ()->GetUptime ();
		u8 IP[4];
		if (m_IP[0] && !m_Leitung.verbunden () && t >= nWieder && IPLesen (m_IP, IP))
		{
			nWieder = t + 5;
			m_Leitung.Verbinden (CIPAddress (IP), m_nPort);
		}
		tafflynmesh::takt ();
		postdienst::Takt ();
		Suchen ();
		ErneuernTakt ();
		WerteHolen ();
		CScheduler::Get ()->MsSleep (5);
	}
}

static void ZielJson (CString *pZiel, const MqttZiel &q, unsigned nLage)
{
	CString T;
	pZiel->Append ("\"host\":");
	JsonText (pZiel, q.host);
	T.Format (",\"port\":%u,\"tls\":%s,\"lage\":%u,\"nutzer\":", q.port, q.tls ? "true" : "false", nLage);
	pZiel->Append (T);
	JsonText (pZiel, q.nutzer);
}

void CMeshDienst::Json (CString *pZiel)
{
	CString T;
	T.Format ("{\"laeuft\":%s,\"port\":%u,\"ip\":", m_bLaeuft ? "true" : "false", m_nPort);
	pZiel->Append (T);
	JsonText (pZiel, m_IP);
	T.Format (",\"owner\":\"%s\",\"tage\":%u,\"mail\":", m_Owner, m_nTage);
	pZiel->Append (T);
	JsonText (pZiel, m_Mail);
	if (m_Aprs.ort) T.Format (",\"ort\":[%d,%d],\"zeigen\":%s", m_Aprs.lat, m_Aprs.lon, m_bZeigen ? "true" : "false"); else T = ",\"ort\":null,\"zeigen\":false";
	pZiel->Append (T);
	const Aprs *pA = AprsStand ();
	T.Format (",\"aprs\":{\"host\":\"%s\",\"port\":%u,\"ruf\":\"%s\",\"code\":%s,\"umkreis\":%u,\"eigene\":%s,\"mesh\":%s,\"teilnehmer\":%s,\"lage\":%u,\"darf\":%s,\"gesendet\":%u,\"gehoert\":%d}",
		  m_Aprs.host, m_Aprs.port, m_Aprs.ruf, m_Aprs.code[0] ? "true" : "false", m_Aprs.umkreis, m_Aprs.eigene ? "true" : "false", m_Aprs.mesh ? "true" : "false", m_Aprs.teilnehmer ? "true" : "false",
		  pA ? (unsigned) pA->lage () : 0, pA && pA->darf () ? "true" : "false", pA ? pA->gesendet () : 0, pA ? pA->gehoert () : 0);
	pZiel->Append (T);
	pZiel->Append (",\"funde\":[");
	const char *pTrenner = "";
	for (unsigned i = 0; i < m_nFunde; i++, pTrenner = ",")
	{
		T.Format ("%s{\"ip\":\"%s\",\"port\":%u,\"token\":%s,\"openhop\":%s,\"name\":", pTrenner, m_Fund[i].IP, m_Fund[i].nPort, m_Fund[i].bToken ? "true" : "false", m_Fund[i].bOpenHop ? "true" : "false");
		pZiel->Append (T);
		JsonText (pZiel, m_Fund[i].Name);
		pZiel->Append (",\"version\":");
		JsonText (pZiel, m_Fund[i].Version);
		pZiel->Append ("}");
	}
	T.Format ("],\"neu\":{\"da\":%s,\"lage\":%u,\"prozent\":%u,\"fehler\":", NeueFassung () ? "true" : "false", (unsigned) m_Neu, m_nNeuProzent);
	pZiel->Append (T);
	JsonText (pZiel, m_Neu == NeuFehler ? m_pNeuFehler : "");
	pZiel->Append ("},\"modul\":{");
	ZielJson (pZiel, m_Modul.ziel, m_pModul ? (unsigned) m_pModul->lage () : 0);
	pZiel->Append (",\"bruecke\":");
	JsonText (pZiel, m_Modul.bruecke);
	Faehrmann::Zahlen z = {};
	if (m_pModul) z = m_pModul->faehrmann ().zahlen ();
	T.Format (",\"hin\":%u,\"her\":%u,\"luft\":%u,\"doppelt\":%u,\"knapp\":%u,\"fremd\":%u,\"voll\":%u,\"andere\":[", z.hin, z.her, z.luft, z.doppelt, z.knapp, z.fremd,
		  m_pModul ? (unsigned) (m_pModul->faehrmann ().voll () * 1000) : 0);
	pZiel->Append (T);
	for (int i = 0; m_pModul && i < m_pModul->funde (); i++)
	{
		if (i) pZiel->Append (",");
		JsonText (pZiel, m_pModul->fund (i).name);
	}
	pZiel->Append ("]");
	pZiel->Append ("},\"observer\":[");
	pTrenner = "";
	for (unsigned i = 0; i < Observers; i++)
	{
		if (!m_pObserver[i]) continue;
		T.Format ("%s{\"nr\":%u,\"gemeldet\":%u,\"ws\":%s,\"schluessel\":%s,\"ort\":", pTrenner, i, m_pObserver[i]->Stand ().gemeldet (),
			  m_Wahl[i].ziel.ws ? "true" : "false", m_Wahl[i].ziel.unterschrift ? "true" : "false");
		pZiel->Append (T);
		JsonText (pZiel, m_Wahl[i].ort);
		pZiel->Append (",");
		ZielJson (pZiel, m_Wahl[i].ziel, (unsigned) m_pObserver[i]->Stand ().lage ());
		pZiel->Append ("}");
		pTrenner = ",";
	}
	pZiel->Append ("]}");
}
