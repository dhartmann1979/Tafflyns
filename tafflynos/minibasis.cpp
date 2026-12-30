// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
#include "minibasis.h"
#include "bruecke.h"
#include "lager.h"
#include "mesh/openhopsuche.h"
#include "mesh/tafflynmesh.h"
#include "moduldienst.h"
#include "postdienst.h"
#include "updateliste.h"
#include "zustand.h"
#include <circle/logger.h>
#include <circle/net/in.h>
#include <circle/sched/scheduler.h>
#include <circle/timer.h>
#include <circle/util.h>
#include <tafflyn/crypto.hpp>
#include <tafflyn/minitunnel.hpp>
#include <tafflyn/x25519.hpp>

#define DATEI "SD:/module/mini.bin"
#define NETZE "SD:/module/mini-netz.bin"
static const char Von[] = "mini";
static const char Fremd[] = "Dort antwortet kein TafflynOS Mini, das sich abgleichen kann. Es braucht Tafflyns 1.19.0 oder neuer.";
static const char Weg[] = "Sie antwortet nicht.", OhneServer[] = "Hier fehlt gerade die Verbindung zum MQTT-Server im Funkland.";
enum { AlleS = 900, NochmalS = 120, WarteS = 120, FernS = 15, FunkMax = 14000 };
CMiniBasis *CMiniBasis::s_pIch;

static unsigned Laufzeit (void) { return CTimer::Get ()->GetUptime (); }
static void Hex (const u8 *p, unsigned n, char *z) { for (unsigned i = 0; i < n; i++) for (unsigned k = 0; k < 2; k++) *z++ = "0123456789abcdef"[k ? p[i] & 15 : p[i] >> 4]; *z = 0; }
static boolean AusHex (const char *p, u8 *z, unsigned n)
{
	for (unsigned i = 0; i < 2 * n; i++)
	{
		const char c = p[i];
		const int v = c >= '0' && c <= '9' ? c - '0' : c >= 'a' && c <= 'f' ? c - 'a' + 10 : c >= 'A' && c <= 'F' ? c - 'A' + 10 : -1;
		if (v < 0) return FALSE;
		z[i / 2] = i & 1 ? z[i / 2] | v : v << 4;
	}
	return !p[2 * n];
}
static void AusHex8 (const char *p, u8 z[4]) { if (!AusHex (p, z, 4)) memset (z, 0, 4); }
static void Hmac (const u8 Schluessel[32], const char *pWas, const u8 a[32], const u8 b[32], u8 z[32])
{
	u8 t[80];
	const unsigned n = strlen (pWas);
	memcpy (t, pWas, n), memcpy (t + n, a, 32), memcpy (t + n + 32, b, 32);
	tafflyn::hmacSha256 (Schluessel, 32, t, n + 64, z);
}

CMiniBasis::CMiniBasis (CNetSubSystem *pNetz)
:	CTask (0x10000), m_pNetz (pNetz), m_Leitung (pNetz), m_Http (m_Leitung), m_pAntwort (new char[Puffer]), m_pText (new char[Puffer]), m_pBau (new char[2 * 2048]), m_pHin (new u8[2 * 2048 + tafflyn::minitunnel::kKopf]),
	m_Mini (), m_Lage (), m_Netz (), m_NeuNetz (), m_nMini (0), m_Fund (), m_nFunde (0), m_bSucht (FALSE), m_ZielIP (), m_Zahl (), m_Fehler (), m_Neu (), m_nNeuSeit (0), m_Werte (), m_Funk (), m_pFunk (new char[FunkMax]), m_nNachsehen (0), m_nWeg (0)
{
	SetName ("mini");
	Laden ();
}
void CMiniBasis::Laden (void)
{
	const unsigned n = DateiLesen (DATEI, (u8 *) m_Mini, sizeof m_Mini);
	m_nMini = n % sizeof (TMini) ? 0 : n / sizeof (TMini);
	for (unsigned i = 0; i < m_nMini; i++) m_Mini[i].k[8] = m_Mini[i].Name[32] = m_Mini[i].IP[15] = 0;
	TNetz N[Plaetze];
	const unsigned nN = DateiLesen (NETZE, (u8 *) N, sizeof N) / sizeof (TNetz);
	for (unsigned i = 0; i < nN; i++)
		for (unsigned k = 0; k < m_nMini; k++) if (N[i].Netz[8] = 0; !strncmp (N[i].k, m_Mini[k].k, 9)) strcpy (m_Netz[k], N[i].Netz);
}
boolean CMiniBasis::Sichern (void)
{
	TNetz N[Plaetze] = {};
	for (unsigned i = 0; i < m_nMini; i++) strcpy (N[i].k, m_Mini[i].k), strcpy (N[i].Netz, m_Netz[i]);
	DateiSchreiben (NETZE, N, m_nMini * sizeof (TNetz));
	return m_nMini ? DateiSchreiben (DATEI, m_Mini, m_nMini * sizeof (TMini)) : DateiWeg (DATEI);
}

const char *CMiniBasis::Befehl (const char *pWas, const char *pForm, TFeld *pFeld)
{
	char t[40];
	if (!strcmp (pWas, "suchen")) { m_Fehler[0] = 0; m_bSucht = TRUE; return ""; }
	if (!strcmp (pWas, "nein")) { m_Zahl[0] = 0; return ""; }
	if (!strcmp (pWas, "jetzt")) { for (unsigned i = 0; i < m_nMini; i++) m_Lage[i].nWieder = 0; return ""; }
	if (!strcmp (pWas, "weg"))
	{
		if (!pFeld (pForm, "k", t, sizeof t)) return "Angaben fehlen.";
		for (unsigned i = 0; i < m_nMini; i++) if (!strcmp (m_Mini[i].k, t)) m_nWeg |= 1 << i;	// erst, wenn gerade niemand damit arbeitet
		return "";
	}
	if (strcmp (pWas, "koppeln")) return "Das kann diese Basis nicht.";
	u32 nIP = 0;
	if (!pFeld (pForm, "ip", t, sizeof t)) return "Die Adresse fehlt.";
	u8 Netz[4];
	if (AusHex (t, Netz, 4))		// eine Mini aus dem Funkland
	{
		if (m_nMini >= Plaetze) return "Mehr als vier gehen nicht. Entferne zuerst eine.";
		m_Zahl[0] = m_Fehler[0] = 0;
		strcpy (m_ZielIP, t);
		return "";
	}
	const char *p = t;
	for (unsigned i = 0; i < 4; i++)
	{
		if (*p < '0' || *p > '9') return "Eine Adresse sieht aus wie 192.168.1.20.";
		unsigned v = 0;
		for (; *p >= '0' && *p <= '9' && v < 256; p++) v = v * 10 + *p - '0';
		if (v > 255 || *p != (i < 3 ? '.' : 0)) return "Eine Adresse sieht aus wie 192.168.1.20.";
		if (i < 3) p++;
		nIP = nIP << 8 | v;
	}
	const unsigned a = nIP >> 24, b = nIP >> 16 & 255;
	if (a != 10 && !(a == 172 && b >= 16 && b < 32) && !(a == 192 && b == 168) && !(a == 169 && b == 254)) return "Das ist keine Adresse im Heimnetz.";
	if (m_nMini >= Plaetze) return "Mehr als vier gehen nicht. Entferne zuerst eine.";
	if (strlen (t) >= sizeof m_ZielIP) return "Eine Adresse sieht aus wie 192.168.1.20.";
	m_Zahl[0] = m_Fehler[0] = 0;
	strcpy (m_ZielIP, t);
	return "";
}
void CMiniBasis::Angaben (CString *pZiel) const
{
	CString T;
	T.Format ("{\"sucht\":%s,\"fragt\":%s,\"zahl\":\"%s\",\"fehler\":", m_bSucht ? "true" : "false", m_ZielIP[0] ? "true" : "false", m_Zahl);
	pZiel->Append (T);
	JsonText (pZiel, m_Fehler);
	pZiel->Append (",\"liste\":[");
	for (unsigned i = 0; i < m_nMini; i++)
	{
		T.Format ("%s{\"k\":\"%s\",\"ip\":\"%s\",\"fern\":%s,\"um\":%u,\"name\":", i ? "," : "", m_Mini[i].k, m_Mini[i].IP, m_Lage[i].bZuletztFern ? "true" : "false", m_Lage[i].nUm);
		pZiel->Append (T);
		JsonText (pZiel, m_Mini[i].Name);
		pZiel->Append (",\"fehler\":");
		JsonText (pZiel, m_Lage[i].Fehler);
		pZiel->Append ("}");
	}
	pZiel->Append ("],\"funde\":[");
	for (unsigned i = 0, n = 0; i < m_nFunde; i++)
	{
		boolean bDa = FALSE;
		for (unsigned k = 0; k < m_nMini; k++) if (!strcmp (m_Mini[k].IP, m_Fund[i].IP)) bDa = TRUE;
		if (bDa) continue;
		T.Format ("%s{\"ip\":\"%s\",\"name\":", n++ ? "," : "", m_Fund[i].IP);
		pZiel->Append (T);
		JsonText (pZiel, m_Fund[i].Name);
		pZiel->Append ("}");
	}
	// Wer an derselben MQTT-Brücke steht. Ältere Minis stehen dabei, damit klar ist, was ihnen fehlt
	pZiel->Append ("],\"funk\":[");
	char k[9], Name[33];
	boolean bTaugt;
	const CMeshDienst *const pM = CMeshDienst::Get ();
	for (int i = 0, n = 0; pM && pM->MiniFund (i, k, Name, &bTaugt); i++)
	{
		boolean bDa = !bTaugt;
		for (unsigned m = 0; m < m_nMini; m++) if (!strcmp (m_Netz[m], k)) bDa = TRUE;
		if (bDa) continue;
		T.Format ("%s{\"netz\":\"%s\",\"name\":", n++ ? "," : "", k);
		pZiel->Append (T);
		JsonText (pZiel, Name);
		pZiel->Append ("}");
	}
	pZiel->Append ("]}");
}

// ---------------------------------------------------------------- Netz
// Fragt per mDNS nach _tafflyns._tcp.local, so meldet sich jede Basis auf ESP32 (namensdienst.cpp)
void CMiniBasis::Suche (void)
{
	static const u8 kFrage[] = {0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 9, '_', 't', 'a', 'f', 'f', 'l', 'y', 'n', 's', 4, '_', 't', 'c', 'p', 5, 'l', 'o', 'c', 'a', 'l', 0, 0, 12, 0, 1};
	static const u8 Gruppe[] = {224, 0, 0, 251};
	CSocket S (m_pNetz, IPPROTO_UDP);
	if (S.Bind (0) < 0) return;
	m_nFunde = 0;
	static u8 b[FRAME_BUFFER_SIZE];
	for (unsigned nRunde = 0; nRunde < 3; nRunde++)
	{
		S.SendTo (kFrage, sizeof kFrage, MSG_DONTWAIT, CIPAddress (Gruppe), 5353);
		for (unsigned t = 0; t < 40; t++)
		{
			CIPAddress IP;
			u16 nPort;
			char Name[33];
			CScheduler::Get ()->MsSleep (20);
			const int n = S.ReceiveFrom (b, sizeof b, MSG_DONTWAIT, &IP, &nPort);
			if (n < 13 || nPort != 5353 || !openhopsuche::antwort (b, n, Name, sizeof Name, "_tafflyns._tcp.local")) continue;
			CString T;
			IP.Format (&T);
			boolean bDa = !strcmp (T, g_Zustand.IP) || strlen (T) >= sizeof m_Fund[0].IP;
			for (unsigned i = 0; i < m_nFunde; i++) if (!strcmp (m_Fund[i].IP, T)) bDa = TRUE;
			if (bDa || m_nFunde == Funde) continue;
			TFund &F = m_Fund[m_nFunde];
			openhopsuche::kopiere (F.Name, sizeof F.Name, Name);
			strcpy (F.IP, T);
			m_nFunde++;
		}
	}
}
// Dieselbe Frage über den MQTT-Server. Ohne pMini offen, so läuft nur das Koppeln
int CMiniBasis::PostFern (const char *pNetz, const char *pText, const TMini *pMini)
{
	using namespace tafflyn::minitunnel;
	m_pAntwort[0] = 0;
	const unsigned n = strlen (pText);
	if (!CMeshDienst::Get () || !CMeshDienst::Get ()->MiniWeg () || n > 2 * 2048) return 0;
	memset (m_pHin, 0, 4);
	if (pMini) AusHex8 (pMini->k, m_pHin);
	ZufallsBytes (m_pHin + 4, 8);
	memcpy (m_pHin + kKopf, pText, n);
	if (pMini) strom (pMini->Schluessel, 'h', m_pHin + 4, m_pHin + kKopf, n);
	CMeshDienst::TMiniFrage F = {};
	strcpy (F.Mini, pNetz);
	F.pHin = m_pHin, F.nHin = kKopf + n, F.pHer = (u8 *) m_pAntwort, F.nMax = Puffer - 1;
	CMeshDienst::Get ()->MiniFragen (&F);
	for (const unsigned nAb = Laufzeit (); !F.nStatus && Laufzeit () - nAb < FernS;) CScheduler::Get ()->MsSleep (20);
	if (CMeshDienst::Get ()) CMeshDienst::Get ()->MiniFragen (0);
	if (!F.nStatus) return m_pAntwort[0] = 0;
	u8 Null[4] = {};
	const boolean bOffen = F.nHer < kKopf || !memcmp (m_pAntwort, Null, 4);
	const unsigned nText = F.nHer < kKopf ? 0 : F.nHer - kKopf;
	if (!bOffen && pMini) strom (pMini->Schluessel, 'r', (u8 *) m_pAntwort + 4, (u8 *) m_pAntwort + kKopf, nText);
	memmove (m_pAntwort, m_pAntwort + kKopf, nText);
	m_pAntwort[nText] = 0;
	return F.nStatus;
}
int CMiniBasis::Post (const char *pWo, const char *pText, const TMini *pMini)
{
	if (!strchr (pWo, '.')) return *pWo ? PostFern (pWo, pText, pMini) : 0;
	const char *const pIP = pWo;
	CString Url;
#ifdef TAFFLYN_EMULATOR		// dort steht sie auf dem PC
	Url.Format ("http://%s:%u/api/uhr", pIP, strcmp (pIP, "10.0.2.2") ? 80 : 8088);
#else
	Url.Format ("http://%s/api/uhr", pIP);
#endif
	m_pAntwort[0] = 0;
	return m_Http.sende (Url, "", pText, m_pAntwort, Puffer, 10000);
}

// ---------------------------------------------------------------- Anmelden (Protokoll in tafflyn_web/src/uhrzugang.hpp)
void CMiniBasis::Koppeln (void)
{
	const auto Aus = [this] (const char *p) { openhopsuche::kopiere (m_Fehler, sizeof m_Fehler, p); };
	const auto Satz = [this] (void) { if (!Json (m_pAntwort)["fehler"].text (m_pText, sizeof m_Fehler)) strcpy (m_pText, Fremd); return (const char *) m_pText; };
	char IP[16];
	strcpy (IP, m_ZielIP);
	u8 Geheim[32], Pub[32], PubB[32], Fest[32], g[32], z[32];
	char H[65];
	ZufallsBytes (Geheim, sizeof Geheim);
	tafflyn::x25519Basis (Pub, Geheim);
	tafflyn::Sha256 S;
	S.update (Pub, 32), S.final (Fest);
	CString T;
	Hex (Fest, 32, H);
	T.Format ("{\"art\":\"tafflynos\",\"fest\":\"%s\"}", H);
	int nStatus = Post (IP, T);
	if (!nStatus) return Aus (Weg);
	if (nStatus != 200) return Aus (Satz ());
	if (!Json (m_pAntwort)["pub"].text (H, sizeof H) || !AusHex (H, PubB, 32)) return Aus (Fremd);
	tafflyn::x25519 (g, Geheim, PubB);
	u8 nOder = 0;
	for (u8 x : g) nOder |= x;
	if (!nOder) return Aus (Fremd);
	Hex (Pub, 32, H);
	T.Format ("{\"pub\":\"%s\"}", H);
	nStatus = Post (IP, T);
	if (nStatus != 200) return Aus (nStatus ? Satz () : Weg);
	memset (&m_Neu, 0, sizeof m_Neu);
	if (!Json (m_pAntwort)["rechner"].text (m_Neu.Name, sizeof m_Neu.Name)) strcpy (m_Neu.Name, "TafflynOS Mini");
	const boolean bFern = !strchr (IP, '.');
	strcpy (m_Neu.IP, bFern ? "" : IP), strcpy (m_NeuNetz, bFern ? IP : "");
	Hmac (g, "kennung", PubB, Pub, z), Hex (z, 4, m_Neu.k);
	Hmac (g, "tafflyn-uhr", PubB, Pub, m_Neu.Schluessel);
	Hmac (g, "zahl", PubB, Pub, z);
	const unsigned nZahl = ((z[0] & 127u) << 24 | z[1] << 16 | z[2] << 8 | z[3]) % 10000;
	m_nNeuSeit = Laufzeit ();
	T.Format ("%04u", nZahl);
	strcpy (m_Zahl, T);
}
void CMiniBasis::Warten (void)
{
	CString T;
	T.Format ("{\"k\":\"%s\",\"f\":\"\",\"z\":0,\"d\":\"\",\"m\":\"\"}", m_Neu.k);
	const int nStatus = Post (m_NeuNetz[0] ? m_NeuNetz : m_Neu.IP, T);
	if (!m_Zahl[0]) return;		// inzwischen abgebrochen
	if (nStatus == 401 || Laufzeit () - m_nNeuSeit > WarteS)
	{
		m_Zahl[0] = 0;
		strcpy (m_Fehler, nStatus == 401 ? "Dort wurde abgelehnt, oder es hat zu lange gedauert." : "Dort hat niemand bestätigt.");
		return;
	}
	if (nStatus != 200 || !Json (m_pAntwort)["frage"]) return;
	m_Zahl[0] = 0;
	if (m_nMini >= Plaetze) return;
	memset (&m_Lage[m_nMini], 0, sizeof m_Lage[0]);
	m_Werte[m_nMini] = {}, m_Funk[m_nMini] = {};
	strcpy (m_Netz[m_nMini], m_NeuNetz);
	m_Mini[m_nMini++] = m_Neu;
	if (!Sichern ()) strcpy (m_Fehler, "Die SD-Karte nimmt nichts an.");
}

const char *CMiniBasis::Frage (int i, const char *pWas)
{
	TMini &M = m_Mini[i];
	TLage &L = m_Lage[i];
	CString T;
	for (unsigned nVersuch = 0; nVersuch < 2; nVersuch++)
	{
		u8 m[32];
		char H[65], Soll[65];
		L.z++;
		T.Format ("U|%s|%u|", L.Frage, L.z);
		T.Append (pWas);
		tafflyn::hmacSha256 (M.Schluessel, 32, (const u8 *) (const char *) T, T.GetLength (), m);
		Hex (m, 32, H);
		unsigned n = strlen (strcpy (m_pBau, "{\"d\":"));
		n = jsonText (m_pBau, n, 3900, pWas);
		if (!n) return "Das ist zu lang.";
		T.Format (",\"k\":\"%s\",\"f\":\"%s\",\"z\":%u,\"m\":\"%s\"}", M.k, L.Frage, L.z, H);
		strcpy (m_pBau + n, T);
		const int nStatus = Post (L.bFern ? m_Netz[i] : M.IP, m_pBau, &M);
		if (!nStatus) return L.bFern && !(CMeshDienst::Get () && CMeshDienst::Get ()->MiniWeg ()) ? OhneServer : Weg;
		const Json A (m_pAntwort);
		if (nStatus == 401) return "Sie kennt dieses TafflynOS nicht mehr. Entferne sie hier und verbinde sie neu.";
		if (nStatus != 200) return "Sie hat gerade keine Zeit.";
		if (A["frage"]) { A["frage"].text (L.Frage, sizeof L.Frage), L.z = A["z"].zahl (0); continue; }
		if (!A["d"].text (m_pText, Puffer) || !A["m"].text (H, sizeof H)) return "Die Antwort ist unlesbar.";
		// Unterschrieben mit unserem Schlüssel, sonst hat ein anderes Gerät ihre Adresse bekommen
		static char Kopf[64];
		CString K;
		K.Format ("B|%s|%u|", L.Frage, L.z);
		strcpy (Kopf, K);
		tafflyn::HmacSha256 Pr (M.Schluessel, 32);
		Pr.update (Kopf, strlen (Kopf)), Pr.update (m_pText, strlen (m_pText)), Pr.final (m);
		Hex (m, 32, Soll);
		if (strcmp (Soll, H)) return Weg;
		static char Fehler[100];
		return Json (m_pText)["fehler"].text (Fehler, sizeof Fehler) ? Fehler : "";
	}
	return "Die Antwort ist unlesbar.";
}
void CMiniBasis::Finde (int i)
{
	Suche ();
	for (unsigned k = 0; k < m_nFunde; k++)
	{
		if (!strcmp (m_Fund[k].IP, m_Mini[i].IP)) continue;
		char Alt[16];
		strcpy (Alt, m_Mini[i].IP);
		strcpy (m_Mini[i].IP, m_Fund[k].IP);
		m_Lage[i].Frage[0] = 0;
		if (!*Frage (i, "{\"t\":\"stand\"}")) { Sichern (); return; }
		strcpy (m_Mini[i].IP, Alt);
	}
}

// ---------------------------------------------------------------- Abgleich
static int Ziffer (char c) { return c >= 'A' && c <= 'Z' ? c - 'A' : c >= 'a' && c <= 'z' ? c - 'a' + 26 : c >= '0' && c <= '9' ? c - '0' + 52 : c == '+' ? 62 : c == '/' ? 63 : -1; }
const char *CMiniBasis::Hole (int i, const char *pK, u32 nNr, unsigned nBytes, u32 nZeit)
{
	static const char Kaputt[] = "Eine Sicherung kam nicht heil an.";
	if (!nBytes || nBytes > 200u << 10) return Kaputt;
	u8 *p = new u8[nBytes];
	if (!p) return "Dafür fehlt der Speicher.";
	const char *pFehler = "";
	for (unsigned n = 0; n < nBytes && !*pFehler;)
	{
		CString T;
		T.Format ("{\"t\":\"stueck\",\"k\":\"%s\",\"nr\":%u,\"ab\":%u}", pK, nNr, n);
		if (*(pFehler = Frage (i, T))) break;
		static char Daten[8192];
		if (!Json (m_pText)["daten"].text (Daten, sizeof Daten)) { pFehler = Kaputt; break; }
		const unsigned nVorher = n;
		unsigned nWort = 0, nBits = 0;
		for (const char *q = Daten; *q && *q != '='; q++)
		{
			const int v = Ziffer (*q);
			if (v < 0) break;
			nWort = nWort << 6 | v;
			if ((nBits += 6) < 8) continue;
			nBits -= 8;
			if (n < nBytes) p[n++] = (u8) (nWort >> nBits);
		}
		if (n == nVorher) pFehler = Kaputt;
	}
	if (!*pFehler) pFehler = lager::Nimm (p, nBytes, 0, FALSE, nZeit ? nZeit : 1);
	delete [] p;
	return pFehler;
}
static int Auf100 (const char *p)		// Grad als Text, genauer führt sie ihn nicht
{
	const boolean bMinus = *p == '-';
	int n = 0, nStellen = -1;
	for (p += bMinus; ((*p >= '0' && *p <= '9') || *p == '.') && nStellen < 3; p++)
		if (*p == '.') nStellen = 0;
		else n = n * 10 + *p - '0', nStellen += nStellen >= 0;
	for (nStellen = nStellen < 0 ? 0 : nStellen; nStellen < 3; nStellen++) n *= 10;
	n = (n + 5) / 10;
	return bMinus ? -n : n;
}
static boolean AusJson (const char *pForm, const char *pName, char *pZiel, unsigned nMax) { return Json (pForm)[pName].text (pZiel, nMax); }
// pStand: was die andere Basis hat. Die jüngste Änderung gewinnt, wie in companion/app/src/abgleich.ts. pHin: was sie von hier braucht, erst der Ort, dann die Zeitungen
const char *CMiniBasis::Uebernimm (const char *pStand, CString *pHin)
{
	CModulDienst *pD = CModulDienst::Get ();
	const Json S (pStand), O = S["ort"], Z = S["zeitungen"];
	if (!pD) return "";
	CString T;
	char Name[33], Breite[16], Laenge[16], t[16];
	const auto Zeit = [&t] (const Json &j) { return j["seit"].roh (t, sizeof t) ? (unsigned) strtoul (t, 0, 10) : 0; };
	const boolean bDort = O["breite"].text (Breite, sizeof Breite) && O["laenge"].text (Laenge, sizeof Laenge);
	const unsigned nDort = Zeit (O), nHier = pD->OrtSeit (), nJetzt = plattform::uhrzeit () ? plattform::uhrzeit () : 1;
	const Wetter::Ort &W = pD->DerOrt ();
	if (bDort && W.da () && Auf100 (Breite) == Auf100 (W.breite) && Auf100 (Laenge) == Auf100 (W.laenge)) {}	// derselbe
	else if (bDort && (nDort > nHier || !W.da ()))
	{
		if (!O["name"].text (Name, sizeof Name) || !Name[0]) strcpy (Name, "Zuhause");
		CString F ("{\"name\":");
		JsonText (&F, Name);
		T.Format (",\"land\":\"\",\"breite\":\"%s\",\"laenge\":\"%s\",\"seit\":\"%u\"}", Breite, Laenge, nDort ? nDort : nJetzt);
		F.Append (T);
		if (const char *p = pD->Befehl ("ort", F, AusJson); *p) return p;
	}
	else if (O && W.da ())
	{
		pHin[0] = "{\"t\":\"ort\",\"name\":";
		JsonText (&pHin[0], W.name);
		T.Format (",\"breite\":\"%s\",\"laenge\":\"%s\",\"seit\":%u}", W.breite, W.laenge, nHier ? nHier : 1);
		pHin[0].Append (T);
	}
	if (Z)
	{
		const unsigned nDort = Zeit (Z), nHier = pD->ZeitungSeit ();
		const Zeitung &B = pD->DieZeitung ();
		const boolean bErst = !nDort && !nHier;		// beim ersten Mal kommt zusammen, was beide haben
		CString F ("{\"liste\":\"");
		unsigned nDa = 0;
		char u[Zeitung::kUrl];
		if (bErst) for (int k = 0; k < B.n; k++) F.Append (nDa++ ? " " : ""), F.Append (B.quelle[k].url);
		if (nDort > nHier || bErst)
		{
			for (int k = 0; Z["liste"][k].text (u, sizeof u); k++) if (!strchr (u, 0x20) && !strchr (u, 0x22) && !strchr (u, 0x5C)) F.Append (nDa++ ? " " : ""), F.Append (u);
			T.Format ("\",\"seit\":\"%u\"}", nDort ? nDort : nJetzt);
			F.Append (T);
			if (nDort || nDa) if (const char *p = pD->Befehl ("zeitung-liste", F, AusJson); *p) return p;
		}
		if (pD->ZeitungSeit () > nDort)
		{
			pHin[1] = "{\"t\":\"zeitungen\",\"liste\":[";
			for (int k = 0; k < B.n; k++) { if (k) pHin[1].Append (","); JsonText (&pHin[1], B.quelle[k].url); }
			T.Format ("],\"seit\":%u}", pD->ZeitungSeit ());
			pHin[1].Append (T);
		}
	}
	return "";
}
// Schalter und Radiosender. Hat noch nie jemand etwas geändert, führt TafflynOS: Was hier an ist, geht dort an. Ausgeschaltet wird so nichts
const char *CMiniBasis::Gleiches (CString *pHin)
{
	CModulDienst *pD = CModulDienst::Get ();
	const Json S (m_pText), A = S["schalter"], R = S["sender"];
	if (!pD) return "";
	CString T;
	char t[16];
	const auto Zeit = [&t] (const Json &j) { return j["seit"].roh (t, sizeof t) ? (unsigned) strtoul (t, 0, 10) : 0; };
	for (unsigned i = 0; i < CModulDienst::GSender; i++)
	{
		const Json x = A[CModulDienst::GleichName (i)];
		if (!x) continue;		// ältere Minis und kleine Boards haben nicht alles
		const boolean bDort = x["an"].art () == 't', bHier = pD->GleichAn (i);
		const unsigned nDort = Zeit (x), nHier = pD->GleichSeit (i);
		if (bDort == bHier) continue;
		if (nDort > nHier) { if (const char *p = pD->GleichSetzen (i, bDort, nDort); *p) return p; continue; }
		if (!nHier && !bHier) continue;
		pHin[i].Format ("{\"t\":\"schalter\",\"k\":\"%s\",\"an\":%s,\"seit\":%u}", CModulDienst::GleichName (i), bHier ? "true" : "false", nHier ? nHier : 1);
	}
	if (!R) return "";
	const unsigned nDort = Zeit (R), nPlatz = R["platz"].zahl (8);
	const Json L = R["liste"];
	if (nDort > pD->GleichSeit (CModulDienst::GSender) || (!pD->GleichSeit (CModulDienst::GSender) && L[0]))
		if (const char *p = pD->SenderVonMini (L, nPlatz, nDort); *p) return p;
	const Radio &Ra = pD->DasRadio ();
	CString &H = pHin[CModulDienst::GSender];
	H = "{\"t\":\"sender\",\"liste\":[";
	static char Url[256];
	unsigned n = 0;
	boolean bGleich = TRUE;
	for (int i = 0; i < Ra.n && n < nPlatz; i++)
	{
		if (strlen (Ra.sender[i].url) > 240) continue;	// so lange Adressen merkt sie sich nicht
		if (!L[(int) n]["url"].text (Url, sizeof Url) || strcmp (Url, Ra.sender[i].url)) bGleich = FALSE;
		H.Append (n++ ? ",{\"name\":" : "{\"name\":");
		JsonText (&H, Ra.sender[i].name);
		H.Append (",\"url\":");
		JsonText (&H, Ra.sender[i].url);
		H.Append ("}");
	}
	if (L[(int) n]) bGleich = FALSE;
	const unsigned nSeit = pD->GleichSeit (CModulDienst::GSender);
	T.Format ("],\"seit\":%u}", nSeit ? nSeit : 1);
	H.Append (T);
	if (bGleich) H = "";
	return "";
}
void CMiniBasis::NetzMerken (int i, const char *pNetz)
{
	u8 x[4];
	if (!AusHex (pNetz, x, 4) || !strcmp (m_Netz[i], pNetz)) return;
	strcpy (m_Netz[i], pNetz);
	Sichern ();
}
const char *CMiniBasis::Einstellungen (int i)
{
	CString Hin[2 + CModulDienst::Gleiche];		// erst alles ausrechnen, jede Frage überschreibt m_pText
	if (const char *p = Uebernimm (m_pText, Hin); *p) return p;
	if (const char *p = Gleiches (Hin + 2); *p) return p;
	for (const CString &H : Hin) if (H.GetLength ()) if (const char *p = Frage (i, H); *p) return p;
	return "";
}
const char *CMiniBasis::Abgleich (int i)
{
	static const char Stand[] = "{\"t\":\"stand\"}";
	m_Lage[i].bFern = FALSE;
	const char *pFehler = m_Mini[i].IP[0] ? Frage (i, Stand) : Weg;
	if (pFehler == Weg) Finde (i), pFehler = m_Mini[i].IP[0] ? Frage (i, Stand) : Weg;
	if (pFehler == Weg && m_Netz[i][0]) m_Lage[i].bFern = TRUE, pFehler = Frage (i, Stand);	// nicht im Heimnetz, dann über das Funkland
	if (*pFehler) return pFehler;
	char Netz[9];
	if (Json (m_pText)["netz"].text (Netz, sizeof Netz)) NetzMerken (i, Netz);
	struct { char k[9]; u32 nNr, nZeit; unsigned nBytes; } H[40];
	unsigned n = 0;
	for (const Json L = Json (m_pText)["lager"]; n < 40;)
	{
		const Json e = L[(int) n];
		if (!e || !e["k"].text (H[n].k, sizeof H[n].k)) break;
		char t[16];
		const auto Wert = [&] (const char *p) { return e[p].roh (t, sizeof t) ? (u32) strtoul (t, 0, 10) : 0; };
		H[n].nNr = Wert ("nr"), H[n].nZeit = Wert ("zeit"), H[n].nBytes = Wert ("bytes");
		if (!lager::Fehlt (strtoul (H[n].k, 0, 16), Wert ("fassung"), H[n].nZeit)) H[n].nBytes = 0;
		n++;
	}
	pFehler = Einstellungen (i);
	for (unsigned k = 0; k < n; k++)
		if (H[k].nBytes)
			if (const char *p = Hole (i, H[k].k, H[k].nNr, H[k].nBytes, H[k].nZeit); *p) pFehler = p;	// die anderen trotzdem
	return pFehler;
}

// Nur, solange jemand die Update-Liste ansieht. Minis vor Tafflyns 1.29.0 kennen die Frage nicht
void CMiniBasis::Werte (int i)
{
	TWerte &W = m_Werte[i];
	const unsigned t = Laufzeit ();
	if (m_nNachsehen >> i & 1)
	{
		m_nNachsehen &= ~(1 << i);
		W.nWieder = 0;
		openhopsuche::kopiere (W.Ging, sizeof W.Ging, Frage (i, "{\"t\":\"nachsehen\"}"));
		if (W.Ging[0]) { W.nWieder = t + 30; return; }		// der Satz soll erst einmal stehen bleiben
	}
	if (!updateliste::Offen () || t < W.nWieder || (m_Lage[i].Fehler[0] && !W.nUm)) return;
	const char *p = Frage (i, "{\"t\":\"geraet\"}");
	W.nWieder = Laufzeit () + (*p ? 20 : m_Lage[i].bFern ? 30 : 5);
	W.bWeg = p == Weg || p == OhneServer;
	if (*p)
	{
		if (!W.bWeg) W.nWieder += 600;
		return;
	}
	const Json J (m_pText);
	const auto Text = [&J] (const char *k, char *z, unsigned n) { if (!J[k].text (z, n)) *z = 0; };
	const auto Wert = [&J] (const char *k) { return J[k] ? J[k].zahl () : (int) updateliste::Ohne; };
	Text ("fw", W.Fassung, sizeof W.Fassung), Text ("neu", W.Neu, sizeof W.Neu), Text ("board", W.Board, sizeof W.Board), Text ("ging", W.Ging, sizeof W.Ging);
	W.nProzent = J["prozent"].zahl (-1);
	W.nLast = Wert ("last"), W.nGrad = Wert ("grad"), W.nFrei = Wert ("frei"), W.nRSSI = Wert ("rssi"), W.nSeit = Wert ("seit");
	W.nUm = Laufzeit ();
}
const char *CMiniBasis::Nachsehen (const char *pK)
{
	for (unsigned i = 0; i < m_nMini; i++) if (!strcmp (m_Mini[i].k, pK)) return m_nNachsehen |= 1 << i, "";
	return "Diese Basis gibt es hier nicht mehr.";
}
void CMiniBasis::UpdateJson (CString *pZiel) const
{
	using namespace updateliste;
	const unsigned t = Laufzeit ();
	const u32 nUhr = plattform::uhrzeit ();
	for (unsigned i = 0; i < m_nMini; i++)
	{
		const TWerte &W = m_Werte[i];
		const TLage &L = m_Lage[i];
		TEintrag E ("mini", "internet");
		E.ID = m_Mini[i].k, E.Name = m_Mini[i].Name, E.Geraet = W.nUm ? W.Board : "TafflynOS Mini", E.Fassung = W.Fassung;
		E.bDa = W.nUm ? !W.bWeg : !L.Fehler[0];
		if (W.nUm) E.nVor = t - W.nUm;
		else if (L.nUm && nUhr >= L.nUm) E.nVor = nUhr - L.nUm;
		if (Zahl (W.Neu) > Zahl (W.Fassung)) E.Neu = W.Neu, E.Lage = Bereit, E.bKnopf = E.bDa;
		if (E.bDa && W.nUm)
		{
			E.nLast = W.nLast, E.nGrad = W.nGrad, E.nFrei = W.nFrei, E.nRSSI = W.nRSSI;
			if (W.nSeit != Ohne) E.nSeit = W.nSeit + (int) (t - W.nUm);
			if (W.nProzent >= 0) E.nProzent = W.nProzent, E.Lage = W.nProzent >= 100 ? StartetNeu : Laedt;
		}
		if (W.Ging[0] && E.Lage < Laedt) E.Lage = updateliste::Fehler, E.Text = W.Ging;
		Dazu (pZiel, E);
	}
}

// ---------------------------------------------------------------- Funkland
static u32 Marke (const char *p) { u32 n = 2166136261u; for (; *p; p++) n = (n ^ (u8) *p) * 16777619u; return n ? n : 1; }
// Ein Text in so vielen Fragen, wie er braucht. Was darin maskiert wird, zählt doppelt, denn er steckt zweimal in JSON
const char *CMiniBasis::Schicken (int i, char cWas, const char *pText, u32 nMarke)
{
	static char Stueck[3300], Wort[3400];
	const unsigned n = strlen (pText);
	for (unsigned nAb = 0;;)
	{
		unsigned l = 0, nPlatz = 0;
		for (; nAb + l < n && nPlatz < 3200; l++)
		{
			const u8 c = pText[nAb + l];
			nPlatz += c == '"' || c == '\\' ? 4 : c < 32 || c == 127 ? 7 : 1;
		}
		while (nAb + l < n && l && ((u8) pText[nAb + l] & 0xC0) == 0x80) l--;	// kein Zeichen zerschneiden
		memcpy (Stueck, pText + nAb, l), Stueck[l] = 0;
		if (jsonText (Wort, 0, sizeof Wort, Stueck) >= sizeof Wort) return "Das ist zu lang.";
		CString T;
		T.Format ("{\"t\":\"funkland_teil\",\"was\":\"%c\",\"ab\":%u,\"von\":%u,\"marke\":%u,\"d\":", cWas, nAb, n, nMarke);
		T.Append (Wort), T.Append ("}");
		if (const char *p = Frage (i, T); *p) return p;
		if ((nAb += l) >= n) return "";
	}
}
// Zeilen mit ~, Felder mit |. K: diese Basis. S: Station, zuletzt gehörte zuerst. W: b hat a gehört. Was nicht mehr passt, fehlt
unsigned CMiniBasis::Stationen (char *pZiel, unsigned nMax, boolean bOrt)
{
	using namespace tafflynmesh;
	const CMeshDienst *const pM = CMeshDienst::Get ();
	const Funkwerte f = funkwerte ();
	const Ich I = ich ();
	const auto Name = [] (const char *p, char *z, unsigned nPlatz)
	{
		unsigned n = 0;
		for (; *p && n + 1 < nPlatz; p++) z[n++] = *p == '|' || *p == '~' || (u8) *p < 32 ? ' ' : *p;
		while (n && *p && ((u8) *p & 0xC0) == 0x80) { const u8 c = z[--n]; if ((c & 0xC0) == 0xC0) break; }
		z[n] = 0;
	};
	CString T;
	char N[33], ID[13];
	unsigned n = 0;
	const auto Dazu = [&] (void) -> boolean
	{
		const unsigned l = T.GetLength ();
		if (n + l >= nMax) return FALSE;
		memcpy (pZiel + n, (const char *) T, l + 1);
		return n += l, TRUE;
	};
	Name (name (), N, sizeof N);
	openhopsuche::kopiere (ID, sizeof ID, kennung ());
	T.Format ("K|%s|%s|%u|%u|%d|%d|%d|%d|%u|%u|%d|%d", N, ID, f.hz / 1000, f.bandbreite, f.sf, f.cr, f.dbm, f.weitergeben ? 1 : 0, I.heute, I.promille, f.bereit ? 1 : 0, stationen ());
	int nLat, nLon;
	CString O;
	if (bOrt && pM && pM->Ort (&nLat, &nLon)) O.Format ("|%d|%d", nLat, nLon), T.Append (O);
	T.Append ("~");
	Dazu ();
	static u32 Her[400];
	static u16 Reihe[400];
	int nZahl = stationen ();
	if (nZahl > 400) nZahl = 400;
	for (int i = 0; i < nZahl; i++)
	{
		const u32 h = station (i).her;
		int k = i;
		for (; k > 0 && Her[k - 1] > h; k--) Her[k] = Her[k - 1], Reihe[k] = Reihe[k - 1];
		Her[k] = h, Reihe[k] = i;
	}
	const unsigned nWege = nMax / 5;		// so viel bleibt für die Funkwege frei
	nMax -= nWege;
	for (int i = 0; i < nZahl; i++)
	{
		const Station s = station (Reihe[i]);
		Hex (s.id, 6, ID), Name (s.name, N, sizeof N);
		T.Format ("S|%s|%s|%u|%u|%d|%u|", ID, N, s.art, s.stationen, s.mqtt ? 1 : 0, s.her);
		if (s.nah) O.Format ("%u|%d|%d|", s.nahHer, s.rssi, s.snr), T.Append (O); else T.Append ("|||");
		if (s.ort) O.Format ("%d|%d", s.lat, s.lon), T.Append (O);
		T.Append ("~");
		if (!Dazu ()) break;
	}
	nMax += nWege;
	for (int i = 0; i < wege (); i++)
	{
		const Weg2 w = weg (i);
		if (w.mqtt || w.her > 7 * 86400 || (w.mal < 3 && w.a[0] && w.b[0])) continue;	// einmal gehört kann auch eine verwechselte Kennung sein
		T.Format ("W|%s|%s|%d|%d~", w.a, w.b, w.rssi, w.snr);
		if (!Dazu ()) break;
	}
	return n;
}
void CMiniBasis::Funkland (int i)
{
	TFunk &F = m_Funk[i];
	const TLage &L = m_Lage[i];
	const unsigned t = Laufzeit ();
	if (L.Fehler[0] || !L.nUm) { F.bWar |= t > 60; return; }
	const CMeshDienst *const pM = CMeshDienst::Get ();
	if (t < F.nWieder) return;
	if (!pM || !pM->Laeuft ()) { F.bWar |= t > 60; return; }
	const boolean bFern = L.bFern;
	F.nWieder = t + (bFern ? 60 : 10);
	CString T ("{\"t\":\"funkland\",\"id\":\"");
	T.Append (tafflynmesh::kurz ()), T.Append ("\",\"name\":");
	JsonText (&T, tafflynmesh::name ());
	T.Append ("}");
	const char *p = Frage (i, T);
	F.bWar = TRUE;
	if (*p)
	{
		if (p == Weg || p == OhneServer) m_Lage[i].nWieder = 0, F.nWieder = t + 60;	// sucht sie auch über den anderen Weg
		else F.nWieder = t + 600;		// Minis vor Tafflyns 1.32.0 kennen die Frage nicht
		return;
	}
	char Wort[24];
	const Json J (m_pText);
	const auto Zahl = [&] (const Json &x) { return x.roh (Wort, sizeof Wort) ? (u32) strtoul (Wort, 0, 10) : 0; };
	const auto Kennung = [&] (const Json &x) { return x.text (Wort, sizeof Wort) ? (u32) strtoul (Wort, 0, 16) : 0; };
	if (J["belegt"].art () == 't') return;		// sie zeigt schon das Funkland eines anderen TafflynOS
	const boolean bOffen = J["offen"].art () == 't';
	const u32 nF = Zahl (J["f"]), nB = Zahl (J["b"]);
	unsigned nPlatz = Zahl (J["platz"]);
	const boolean bAlt = !Zahl (J["s"]) || !F.nStationen || t - F.nStationen >= (bFern ? 120u : 30u);
	// Wer dort wohnt, gehört für die Freunde zu diesem Haushalt
	unsigned n = 0;
	for (const Json W = J["wer"]; n < 16; n++)
	{
		char Name[33];
		const u32 nID = Kennung (W[(int) n]["id"]);
		if (!nID || !W[(int) n]["name"].text (Name, sizeof Name)) break;
		postdienst::Gast (i, n, nID, Name);
	}
	postdienst::Gast (i, n, 0, "");
	// Einer je Runde, denn die Quittung überschreibt m_pText
	if (const Json B = J["brief"])
	{
		static char Text[2100];
		const u32 nNr = Zahl (B["nr"]), nFreund = Kennung (B["freund"]), nVon = Kennung (B["von"]), nAn = Kennung (B["an"]);
		boolean bSchon = FALSE;
		for (u32 x : F.Fertig) bSchon |= x == nNr;
		const char *pFehler = "";
		if (!nNr) pFehler = "Der Brief ist unlesbar.";
		else if (!bSchon)
		{
			pFehler = B["text"].text (Text, sizeof Text) ? postdienst::Schreiben (nFreund, nVon, nAn, Text) : "Der Brief ist zu lang.";
			if (!*pFehler) F.Fertig[F.nFertig++ % 8] = nNr;	// kommt die Quittung nicht an, geht er trotzdem nur einmal hinaus
		}
		T.Format ("{\"t\":\"funkland_brief\",\"nr\":%u,\"fehler\":", nNr);
		JsonText (&T, pFehler);
		T.Append ("}");
		if (*Frage (i, T)) return;
		F.nWieder = t + 1;
	}
	postdienst::Freunde (m_pFunk, 5000);
	if (const u32 nMarke = Marke (m_pFunk); nMarke != nF && *Schicken (i, 'f', m_pFunk, nMarke)) return;
	if (!bOffen) return;
	if (F.nWieder > t + 1) F.nWieder = t + (bFern ? 20 : 5);
	postdienst::Briefe (m_pFunk, 5000);
	if (const u32 nMarke = Marke (m_pFunk); nMarke != nB && *Schicken (i, 'b', m_pFunk, nMarke)) return;
	if (!bAlt) return;
	if (nPlatz < 2000) nPlatz = 2000;
	if (nPlatz > FunkMax) nPlatz = FunkMax;
	Stationen (m_pFunk, nPlatz, !bFern);
	if (!*Schicken (i, 's', m_pFunk, Marke (m_pFunk))) F.nStationen = Laufzeit ();
}

void CMiniBasis::Run (void)
{
	unsigned nWandel = 0;
	while (1)
	{
		CScheduler::Get ()->MsSleep (1000);
		if (g_Zustand.bEinrichten) continue;
		if (CModulDienst::Get () && CModulDienst::Get ()->Wandel () != nWandel)	// hier hat jemand etwas geändert: gleich weitersagen
		{
			nWandel = CModulDienst::Get ()->Wandel ();
			for (unsigned i = 0; i < m_nMini; i++) if (!m_Lage[i].Fehler[0]) m_Lage[i].nWieder = 0;
		}
		for (unsigned i = m_nMini; m_nWeg && i--;)
		{
			if (!(m_nWeg >> i & 1)) continue;
			m_nMini--;
			for (unsigned k = i; k < m_nMini; k++) m_Mini[k] = m_Mini[k + 1], m_Lage[k] = m_Lage[k + 1], m_Werte[k] = m_Werte[k + 1], m_Funk[k] = m_Funk[k + 1], strcpy (m_Netz[k], m_Netz[k + 1]);
			Sichern ();
			for (unsigned k = 0; k < Plaetze; k++) postdienst::Gast (k, 0, 0, "");	// die übrigen melden ihre gleich wieder
		}
		m_nWeg = 0;
		if (m_bSucht) Suche (), m_bSucht = FALSE;
		if (m_ZielIP[0]) Koppeln (), m_ZielIP[0] = 0;
		if (m_Zahl[0] && Laufzeit () % 2 == 0) Warten ();
		for (unsigned i = 0; i < m_nMini && !m_nWeg; i++)
		{
			if (Laufzeit () < m_Lage[i].nWieder || !plattform::uhrzeit ()) continue;
			const char *p = Abgleich (i);
			openhopsuche::kopiere (m_Lage[i].Fehler, sizeof m_Lage[i].Fehler, p);
			if (!*p) m_Lage[i].bZuletztFern = m_Lage[i].bFern, m_Lage[i].nUm = plattform::uhrzeit ();
			else CLogger::Get ()->Write (Von, LogWarning, "%s: %s", m_Mini[i].Name, p);
			m_Lage[i].nWieder = Laufzeit () + (*p ? NochmalS : AlleS);
		}
		for (unsigned i = 0; i < m_nMini && !m_nWeg && plattform::uhrzeit (); i++) Werte (i), Funkland (i);
		boolean bOffen = FALSE;
		for (unsigned i = 0; i < m_nMini; i++) bOffen |= !m_Funk[i].bWar;
		postdienst::GaesteWarten (bOffen);
	}
}
