// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
// Neue Firmware für das Funkmodem übers WLAN, aus dem Vorrat auf der SD-Karte. Eigene Modems ab 1.0.0 prüfen die Unterschrift des
// Releases selbst (pi/modem/quelle/erneuern.cpp). openHop Modem bekommt sie über seine eigene Update-Seite und ist danach unseres:
// WLAN, Name und Token übernimmt die neue Firmware aus dem Speicher des Boards
#include "meshdienst.h"
#include "aktualisieren.h"
#include "bruecke.h"
#include "einstellung.h"
#include "kernel.h"
#include "mesh/tafflynmesh.h"
#include "zustand.h"
#include <circle/logger.h>
#include <circle/sched/scheduler.h>
#include <circle/timer.h>
#include <circle/util.h>
#include <fatfs/ff.h>

#define ORDNER SD "/vorrat/" TAFFLYN_VERSION
static const char Von[] = "modemupdate";
static void Schlaf (unsigned n) { CScheduler::Get ()->MsSleep (n); }
static u32 Ms (void) { return CTimer::GetClockTicks64 () / 1000; }

static u16 Pruef (u16 c, const u8 *p, unsigned n) { for (; n; n--) { c ^= *p++ << 8; for (int i = 0; i < 8; i++) c = c & 0x8000 ? c << 1 ^ 0x1021 : c << 1; } return c; }
static unsigned Zahlen (const char *p)		// „1.2.3“, 0 = keine
{
	unsigned v = 0;
	for (unsigned i = 0; i < 3; i++)
	{
		unsigned z = 0;
		if (*p < '0' || *p > '9') return 0;
		for (; *p >= '0' && *p <= '9'; p++) z = z * 10 + *p - '0';
		if (z > 255 || (i < 2 && *p++ != '.')) return 0;
		v = v << 8 | z;
	}
	return v;
}
// Datei für dieses Board, leer = keine. Ohne Board: irgendeine, für die Fassung
static unsigned Suche (const char *pBoard, char *pDatei, unsigned nMax)
{
	DIR D;
	FILINFO I;
	unsigned v = 0;
	static const char Anfang[] = "tafflynmesh-modem-";
	if (f_opendir (&D, ORDNER) != FR_OK) return 0;
	while (!v && f_readdir (&D, &I) == FR_OK && I.fname[0])
	{
		const char *p = I.fname + sizeof Anfang - 1, *q = strstr (I.fname, "-v");
		const unsigned l = strlen (I.fname);
		if (strncmp (I.fname, Anfang, sizeof Anfang - 1) || l < 11 || l >= nMax || strcmp (I.fname + l - 11, "-update.bin")) continue;
		for (const char *r; q && (r = strstr (q + 2, "-v")); q = r) ;	// auch Boards heißen „-v3“
		if (!q || (*pBoard && (strlen (pBoard) != (unsigned) (q - p) || strncmp (p, pBoard, q - p)))) continue;
		v = Zahlen (q + 2);
		if (v && pDatei) strcpy (pDatei, I.fname);
	}
	f_closedir (&D);
	return v;
}
static unsigned Fassung (void)			// des verbundenen Modems, 0 = fremd oder nicht verbunden
{
	const char *p = tafflynmesh::modemFassung ();
	return strncmp (p, "tafflyn-", 8) ? 0 : Zahlen (p + 8);
}
static unsigned ImVorrat (void)
{
	static unsigned nVorrat, nUm;			// die Karte nicht bei jeder Anfrage durchsuchen
	const unsigned t = CTimer::Get ()->GetUptime ();
	if (!nUm || t - nUm > 60) nUm = t ? t : 1, nVorrat = Suche ("", 0, 100);
	return nVorrat;
}
boolean CMeshDienst::NeueFassung (void) const
{
	const unsigned nVorrat = ImVorrat ();
	return nVorrat && (Fassung () ? Fassung () < nVorrat : tafflynmesh::modemFassung ()[0] != 0);
}
const char *CMeshDienst::ModemErneuern (const char *pPasswort, const char *pIP)
{
	if (m_Neu == NeuWartet || m_Neu == NeuLaeuft) return "Das läuft schon.";
	if (*pIP)		// gefundenes openHop-Modem: Es muss nicht verbunden sein, oft hält es noch ein openHop Repeater besetzt
	{
		unsigned i = 0;
		while (i < m_nFunde && (strcmp (m_Fund[i].IP, pIP) || !m_Fund[i].bOpenHop)) i++;
		if (i == m_nFunde) return "Dieses Modem ist gerade nicht zu finden.";
		if (strlen (pPasswort) >= sizeof m_Passwort) return "Das Passwort ist zu lang.";
		strcpy (m_NeuIP, m_Fund[i].IP);
		strcpy (m_Passwort, pPasswort);
		m_Neu = NeuWartet, m_nNeuProzent = 0;
		return "";
	}
	if (!tafflynmesh::modemFassung ()[0]) return "Das Funkmodem ist nicht verbunden.";
	if (!NeueFassung ()) return "Dafür habe ich gerade nichts Neueres.";
	if (Fassung () && Fassung () < 0x010000) return "Diese Fassung kann sich noch nicht übers WLAN erneuern. Spiel die neue einmal über USB auf, danach geht es von selbst.";
	if (strlen (pPasswort) >= sizeof m_Passwort) return "Das Passwort ist zu lang.";
	strcpy (m_Passwort, pPasswort);
	strcpy (m_NeuIP, Fassung () ? "" : m_IP);
	m_Neu = NeuWartet, m_nNeuProzent = 0;
	return "";
}
void CMeshDienst::ErneuernTakt (void)
{
	const unsigned t = CTimer::Get ()->GetUptime ();
	// Von selbst nur eigene Modems, wenn Updates von selbst laufen, höchstens alle sechs Stunden
	if (m_Neu != NeuWartet)
	{
		if (t < 120 || !einstellung::Auto () || CAktualisierung::Probe ()) return;
		if ((m_nNeuVersuch && t - m_nNeuVersuch < 21600) || Fassung () < 0x010000 || !NeueFassung ()) return WeitereErneuern ();
		m_Passwort[0] = m_NeuIP[0] = 0;
	}
	m_nNeuVersuch = t;
	m_nNeuProzent = 0;
	const boolean bEigen = !m_NeuIP[0];
	m_Neu = NeuLaeuft;
	m_Leitung.trenne ();
	tafflynmesh::takt ();
	m_pNeuFehler = bEigen ? Erneuern (m_IP, m_nPort, m_Token) : OpenHop ();
	m_Leitung.trenne ();
	memset (m_Passwort, 0, sizeof m_Passwort);
	if (!bEigen && !*m_pNeuFehler)
	{
		for (unsigned i = 0; i < m_nFunde; i++) if (!strcmp (m_Fund[i].IP, m_NeuIP)) { m_Fund[i] = m_Fund[--m_nFunde]; break; }	// meldet sich gleich als unseres
		if (!m_IP[0]) Modem (m_NeuIP, 5055, "");
	}
	m_Neu = *m_pNeuFehler ? NeuFehler : NeuFertig;
	CLogger::Get ()->Write (Von, *m_pNeuFehler ? LogWarning : LogNotice, *m_pNeuFehler ? "Modem: %s" : "Das Modem hat die neue Firmware%s", m_pNeuFehler);
}
// Modems mit unserer Firmware, die hier gefunden, aber nicht verbunden sind. Gehört eins einer anderen Basis, nimmt es keinen zweiten
// Auftraggeber an und bekommt sie von dort. Mit Token geht es nicht, das kennt nur sein Besitzer
void CMeshDienst::WeitereErneuern (void)
{
	static struct { char IP[16]; unsigned nUm; } Versuch[8];	// auch Gescheiterte erst nach sechs Stunden wieder
	static unsigned nNaechster;
	const unsigned t = CTimer::Get ()->GetUptime ();
	for (unsigned i = 0; i < m_nFunde; i++)
	{
		const TFund &F = m_Fund[i];
		if (F.bOpenHop || F.bToken || !strcmp (F.IP, m_IP) || strncmp (F.Version, "tafflyn-", 8)) continue;
		const unsigned v = Zahlen (F.Version + 8);
		if (v < 0x010000 || v >= ImVorrat ()) continue;
		boolean bSchon = FALSE;
		for (const auto &q : Versuch) bSchon |= !strcmp (q.IP, F.IP) && t - q.nUm < 21600;
		if (bSchon) continue;
		auto &V = Versuch[nNaechster++ % 8];
		strcpy (V.IP, F.IP), V.nUm = t;
		const unsigned nPort = F.nPort;
		m_Leitung.trenne ();			// eine Leitung für alles, das eigene Modem kommt danach von selbst wieder
		tafflynmesh::takt ();
		const char *pFehler = Erneuern (V.IP, nPort, "");
		m_Leitung.trenne ();
		CLogger::Get ()->Write (Von, *pFehler ? LogWarning : LogNotice, *pFehler ? "Modem %s: %s" : "Modem %s hat die neue Firmware%s", V.IP, pFehler);
		return;
	}
}

// ---------------------------------------------------------------- eigenes Modem
boolean CMeshDienst::Rahmen (u8 c, const void *p, unsigned n, u8 nAntwort, u8 *pZiel, unsigned *pLang, unsigned nFrist)
{
	u8 b[320] = {0xAA, c, (u8) n, (u8) (n >> 8)};
	if (n > 300) return FALSE;
	memcpy (b + 4, p, n);
	const u16 k = Pruef (0xFFFF, b + 1, n + 3);
	b[4 + n] = (u8) k, b[5 + n] = (u8) (k >> 8);
	if (!m_Leitung.schreibe (b, n + 6)) return FALSE;
	unsigned nDa = 0;
	for (const u32 t = Ms (); Ms () - t < nFrist;)
	{
		u8 z;
		if (m_Leitung.lies (&z, 1) < 1) { if (!m_Leitung.verbunden ()) return FALSE; Schlaf (1); continue; }
		if (!nDa && z != 0xAA) continue;
		b[nDa++] = z;
		const unsigned l = nDa >= 4 ? b[2] | b[3] << 8 : 0;
		if (l > 300) { nDa = 0; continue; }
		if (nDa < 6 || nDa < l + 6) continue;
		nDa = 0;
		if (Pruef (0xFFFF, b + 1, l + 3) != (b[l + 4] | b[l + 5] << 8)) continue;
		if (b[1] == 0xFE) return FALSE;
		if (b[1] != nAntwort) continue;		// gehörte Pakete kommen dazwischen
		if (pLang) *pLang = l;
		if (pZiel) memcpy (pZiel, b + 4, l);
		return TRUE;
	}
	return FALSE;
}
const char *CMeshDienst::Schicken (u8 nWas, const u8 *p, unsigned n)
{
	static const char Weg[] = "Das Modem antwortet nicht mehr. Es behält seine alte Firmware.";
	static const char *const Text[] = {"", "Dieses Modem nimmt so keine neue Firmware an.", "Die Firmware ist zu groß für dieses Modem.", "Das Modem hält die Firmware nicht für echt.", "", "Das Modem konnte die Firmware nicht speichern.", "Die Firmware kam beschädigt an."};
	u8 a[300], b[300] = {1, nWas, (u8) n, (u8) (n >> 8), (u8) (n >> 16), (u8) (n >> 24)};
	unsigned l, nAb = 0, nStockt = 0;
	if (!Rahmen (0xB8, b, 6, 0xB9, a, &l) || l != 5) return Weg;
	while (!a[0] && nAb < n)
	{
		const unsigned k = n - nAb < 280 ? n - nAb : 280;
		b[0] = 2, b[1] = (u8) nAb, b[2] = (u8) (nAb >> 8), b[3] = (u8) (nAb >> 16), b[4] = (u8) (nAb >> 24);
		memcpy (b + 5, p + nAb, k);
		if (!Rahmen (0xB8, b, 5 + k, 0xB9, a, &l) || l != 5) return Weg;
		const unsigned nNeu = a[1] | a[2] << 8 | a[3] << 16 | (unsigned) a[4] << 24;
		if (nNeu <= nAb && ++nStockt > 20) return Weg;
		nAb = nNeu;
		if (nWas) m_nNeuProzent = (u64) nAb * 100 / n;
	}
	b[0] = 3;
	if (!a[0] && (!Rahmen (0xB8, b, 1, 0xB9, a, &l, 15000) || l != 5)) return Weg;
	return a[0] == 4 ? "aktuell" : a[0] < 7 ? Text[a[0]] : Text[1];
}
const char *CMeshDienst::Erneuern (const char *pIP, unsigned nPort, const char *pToken)
{
	u8 IP[4], a[300];
	unsigned l;
	if (!IPLesen (pIP, IP) || !m_Leitung.Verbinden (CIPAddress (IP), nPort)) return "Das Modem ist nicht erreichbar.";
	if (!Rahmen (0x50, pToken, strlen (pToken), 0x51, 0, 0)) return "Das Token stimmt nicht.";
	if (!Rahmen (0xB6, "", 0, 0xB7, a, &l) || l > 100) return "Dieses Modem nimmt so keine neue Firmware an.";
	a[l] = 0;
	char *pBoard = (char *) a, *e = strchr (pBoard, '|');
	if (!e || strcmp (strchr (e + 1, '|') ? strchr (e + 1, '|') : "", "|1")) return "Dieses Modem nimmt so keine neue Firmware an.";
	*e = 0;
	char Datei[100];
	if (!Suche (pBoard, Datei, sizeof Datei)) return "Für dieses Board habe ich keine Firmware.";
	CString P (ORDNER "/");
	P.Append (Datei);
	const unsigned nMax = 4u << 20;
	u8 *p = new u8[nMax];
	const char *pFehler = "Die Firmware fehlt auf der SD-Karte.";
	unsigned n = DateiLesen (ORDNER "/pruefsummen.txt", p, 8192);
	if (n && !*(pFehler = Schicken (0, p, n)))
	{
		n = DateiLesen (P, p, nMax);
		pFehler = n ? Schicken (1, p, n) : "Die Firmware fehlt auf der SD-Karte.";
	}
	delete [] p;
	return strcmp (pFehler, "aktuell") ? pFehler : "";
}

// ---------------------------------------------------------------- openHop Modem: POST /update, Anmeldung admin und Passwort
static void Base64 (const char *p, char *z)
{
	static const char A[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
	for (unsigned n = strlen (p); n;)
	{
		const unsigned k = n < 3 ? n : 3;
		const u32 v = (u32) (u8) p[0] << 16 | (k > 1 ? (u32) (u8) p[1] << 8 : 0) | (k > 2 ? (u8) p[2] : 0);
		*z++ = A[v >> 18], *z++ = A[v >> 12 & 63], *z++ = k > 1 ? A[v >> 6 & 63] : '=', *z++ = k > 2 ? A[v & 63] : '=';
		p += k, n -= k;
	}
	*z = 0;
}
const char *CMeshDienst::OpenHop (void)
{
	static const struct { const char *pName, *pBoard; } B[] = {{"Heltec V3", "heltec-v3"}, {"Heltec V4", "heltec-v4"}, {"Heltec V4.2", "heltec-v4"}, {"Heltec V4.3", "heltec-v4"}};	// so nennt openHop sie
	char Wer[80] = "admin:", Kopf[300] = "Authorization: Basic ", Name[40] = "", Datei[100];
	strcat (Wer, m_Passwort[0] ? m_Passwort : "openhop");
	Base64 (Wer, Kopf + strlen (Kopf));
	strcat (Kopf, "\r\n");
	static char z[4096];
	size_t n = 0;
	Http H (m_Leitung);
	CString Url;
	Url.Format ("http://%s/api/system", m_NeuIP);
	const int s = H.hole (Url, Kopf, z, sizeof z, &n, 8000);
	if (s == 401) return "Das Passwort stimmt nicht. Es ist das von der Webseite des Modems.";
	if (s != 200 || !::Json (z)["board"].text (Name, sizeof Name)) return "Dieses openHop-Modem hat keine Webseite für Updates. Spiel die Firmware einmal über USB auf.";
	const char *pBoard = 0;
	for (const auto &b : B) if (!strcmp (b.pName, Name)) pBoard = b.pBoard;
	if (!pBoard || !Suche (pBoard, Datei, sizeof Datei)) return "Für dieses Board habe ich keine Firmware.";
	CString P (ORDNER "/");
	P.Append (Datei);
	const unsigned nMax = 4u << 20;
	char *p = new char[nMax];
	const unsigned l = DateiLesen (P, p, nMax);
	if (!l) return delete [] p, "Die Firmware fehlt auf der SD-Karte.";
	static const char Vor[] = "--tafflynos-7d1c\r\nContent-Disposition: form-data; name=\"firmware\"; filename=\"firmware.bin\"\r\nContent-Type: application/octet-stream\r\n\r\n", Nach[] = "\r\n--tafflynos-7d1c--\r\n";
	const Http::Teil T[] = {{Vor, sizeof Vor - 1}, {p, l}, {Nach, sizeof Nach - 1}};
	strcat (Kopf, "Content-Type: multipart/form-data; boundary=tafflynos-7d1c\r\n");
	Url.Format ("http://%s/update", m_NeuIP);
	m_nNeuProzent = 50;
	const int r = H.ruf ("POST", Url, Kopf, T, 3, z, sizeof z, &n, 180000);
	delete [] p;
	if (r != 200) return r == 401 ? "Das Passwort stimmt nicht. Es ist das von der Webseite des Modems." : "Das Modem hat die Firmware nicht angenommen. Es behält seine alte.";
	m_nNeuProzent = 100;
	return "";
}
