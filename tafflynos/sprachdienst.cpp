// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
#include "sprachdienst.h"
#include "musikdienst.h"
#include "bruecke.h"
#include "sprache/ton.h"
#include "tafflyn/crypto.hpp"
#include "tafflynruf.h"
#include "kernel.h"
#include "zustand.h"
#include <circle/logger.h>
#include <circle/devicenameservice.h>
#include <circle/sound/usbsoundbasedevice.h>
#include <circle/usb/usbhcidevice.h>
#include <circle/net/in.h>
#include <circle/sched/scheduler.h>
#include <circle/sound/i2ssoundbasedevice.h>
#include <circle/timer.h>
#include <circle/util.h>

#define ORDNER SD "/sprache"
#define PORT_ANSAGE 8090
#define PUFFER 0xC0000	// eine Aufnahme als Base64 muss hineinpassen. Nur da, solange er gebraucht wird
#define ANSAGE_MAX (3 * 1024 * 1024)
#define TON_MAX (Ohr::kHz * 14)
#define SPRACHE_MAX (tafflyn::sprachfunk::kStuecke * tafflyn::sprachfunk::kWerte)
static const char Von[] = "sprache";
CSprachDienst *CSprachDienst::s_pIch = 0;

namespace plattform {
void warte (uint32_t ms) { CScheduler::Get ()->MsSleep (ms ? ms : 1); }
unsigned long ms (void) { return CTimer::GetClockTicks64 () / 1000; }
}

// ---------------------------------------------------------------- Mikrofon am I2S-Anschluss: Takt GPIO 18, Kanal GPIO 19, Daten GPIO 20
// Zwei Arten: I2S an den Stiftleisten oder USB (Mikrofon, Headset, Webcam). Beide liefern hier 48 kHz in einer Spur
class CTonquelle
{
public:
	virtual ~CTonquelle (void) {}
	virtual boolean Beginne (void) = 0;
	virtual void Hole (float *pZiel) = 0;		// 480 Werte, 10 ms. Wartet
};
class CI2SQuelle : public CTonquelle
{
public:
	CI2SQuelle (CInterruptSystem *p) : m_I2S (p, 48000, 384, FALSE, 0, 0, CI2SSoundBaseDevice::DeviceModeRXOnly) {}
	~CI2SQuelle (void) override { m_I2S.Cancel (); while (m_I2S.IsActive ()) CScheduler::Get ()->MsSleep (10); }
	boolean Beginne (void) override { m_I2S.SetReadFormat (SoundFormatSigned24_32, 2); return m_I2S.AllocateReadQueue (400) && m_I2S.Start (); }
	void Hole (float *pZiel) override
	{
		static s32 Roh[480 * 2];
		unsigned nDa = 0;
		while (nDa < sizeof Roh)
		{
			const int n = m_I2S.Read ((u8 *) Roh + nDa, sizeof Roh - nDa);
			if (n > 0) nDa += n; else CScheduler::Get ()->MsSleep (4);
		}
		// Ein Mikrofon liefert links oder rechts, der andere Kanal bleibt still: zusammenzählen
		for (unsigned i = 0; i < 480; i++) pZiel[i] = (Roh[i*2] + Roh[i*2+1]) * (6 / 256.f);	// diese Mikrofone sind leise
	}
private:
	CI2SSoundBaseDevice m_I2S;
};
#if RASPPI >= 4	// darunter schafft Circle keinen gleichmäßigen Ton über USB
class CUsbQuelle : public CTonquelle, public CUSBSoundBaseDevice
{
public:
	CUsbQuelle (void) : CUSBSoundBaseDevice (48000, DeviceModeRXOnly), m_nEin (0), m_nAus (0) {}
	~CUsbQuelle (void) override { Cancel (); while (IsActive ()) CScheduler::Get ()->MsSleep (10); }
	boolean Beginne (void) override { return Start (); }
	void PutChunk (const s16 *p, unsigned n) override	// im Interrupt, abwechselnd links und rechts
	{
		for (unsigned i = 0; i + 1 < n && m_nEin - m_nAus < Platz; i += 2) m_Ring[m_nEin % Platz] = (p[i] + p[i+1]) / 2, m_nEin = m_nEin + 1;
	}
	void Hole (float *pZiel) override
	{
		for (unsigned n = 0, nWarte = 0; n < 480;)
		{
			if (m_nEin == m_nAus) { if (nWarte++ > 50) { pZiel[n++] = 0; continue; } CScheduler::Get ()->MsSleep (4); continue; }	// abgezogen: Stille
			nWarte = 0;
			pZiel[n++] = m_Ring[m_nAus % Platz];
			m_nAus = m_nAus + 1;
		}
	}
private:
	enum { Platz = 9600 };				// 200 ms
	s16 m_Ring[Platz];
	volatile unsigned m_nEin, m_nAus;
};
boolean CSprachDienst::UsbDa (void)			// weckt USB erst, wenn jemand es braucht
{
	static CUSBHCIDevice *pUSB;
	if (!pUSB && !CDeviceNameService::Get ()->GetDevice ("uaudio1-1", FALSE) && !g_Zustand.bUsb)
	{
		pUSB = new CUSBHCIDevice (m_pInterrupt, CTimer::Get (), TRUE);
		g_Zustand.bUsb = TRUE;
		if (!pUSB->Initialize ()) CLogger::Get ()->Write (Von, LogWarning, "USB startet nicht");
	}
	for (unsigned i = 0; i < 15; i++)		// Geräte melden sich nacheinander
	{
		if (pUSB) pUSB->UpdatePlugAndPlay ();
		if (CDeviceNameService::Get ()->GetDevice ("uaudio1-1", FALSE)) return TRUE;
		CScheduler::Get ()->MsSleep (200);
	}
	return FALSE;
}
#else
boolean CSprachDienst::UsbDa (void) { return FALSE; }
#endif

class CMikrofon : public CTask
{
public:
	CMikrofon (CSprachDienst *p) : CTask (0x10000), m_p (p) { SetName ("mikrofon"); }
	CTonquelle *Oeffnen (boolean bUsb)
	{
		if (bUsb && !m_p->UsbDa ()) return 0;
#if RASPPI >= 4
		CTonquelle *q = bUsb ? static_cast<CTonquelle *> (new CUsbQuelle) : new CI2SQuelle (m_p->m_pInterrupt);
#else
		CTonquelle *q = new CI2SQuelle (m_p->m_pInterrupt);
#endif
		if (q->Beginne ()) { CLogger::Get ()->Write (Von, LogNotice, "Mikrofon: %s", bUsb ? "USB" : "I2S"); return q; }
		delete q;
		return 0;
	}
	void Run (void) override
	{
		static float Roh[480];
		static s16 Vor[15 * Ohr::kSchritt];	// was vor dem erkannten Anfang war
		unsigned nVor = 0, nStill = 0;
		boolean bNimmt = FALSE, bUsb = FALSE;
		CTonquelle *q = 0;
		float fSelbst = 1, fHoch = 0;
		float Gleich = 0, Tief[2] = {};
		while (m_p->m_bMikro)
		{
			// Andere Quelle gewählt, oder von selbst: I2S bleibt drei Sekunden ganz still, dann ist dort keins, und USB kommt an die Reihe
			const unsigned nWunsch = m_p->m_Mikro.nQuelle;
			if (q && ((nWunsch && nWunsch != (bUsb ? 2u : 1u)) || (!nWunsch && nStill > 300))) delete q, q = 0, bUsb = nWunsch ? nWunsch == 2 : !bUsb, nStill = 0;
			if (!q)
			{
				if (nWunsch) bUsb = nWunsch == 2;
				if (!(q = Oeffnen (bUsb)))
				{
					m_p->m_bMikroDa = FALSE;
					if (!nWunsch) bUsb = !bUsb;
					for (unsigned i = 0; i < 20 && m_p->m_bMikro && nWunsch == m_p->m_Mikro.nQuelle; i++) CScheduler::Get ()->MsSleep (100);
					continue;
				}
				Gleich = Tief[0] = Tief[1] = 0;
			}
			m_p->m_nMikroArt = bUsb ? 2 : 1;
			q->Hole (Roh);
			// Tiefpass und jeder dritte Wert
			s16 d[Ohr::kSchritt];
			float fSpitze = 0, fLaut = 0;
			const float fMal = m_p->m_Mikro.nStaerke ? m_p->m_Mikro.nStaerke / 100.f : fSelbst;
			for (unsigned i = 0; i < Ohr::kSchritt; i++)
			{
				float s = 0;
				for (unsigned k = 0; k < 3; k++)
				{
					const float x = Roh[i*3+k];
					if (x > fSpitze) fSpitze = x; else if (-x > fSpitze) fSpitze = -x;
					Gleich += (x - Gleich) * .001f;
					Tief[0] += ((x - Gleich) - Tief[0]) * .62f;
					Tief[1] += (Tief[0] - Tief[1]) * .62f;
					s += Tief[1];
				}
				s = s / 3 * fMal;
				if (s > fLaut) fLaut = s; else if (-s > fLaut) fLaut = -s;
				d[i] = s > 32767 ? 32767 : s < -32768 ? -32768 : (s16) s;
			}
			// Von selbst: Wird es zu laut, sofort leiser. Bleibt gesprochene Sprache zu leise, langsam lauter. Rauschen verstärkt es nicht
			if (fLaut > 26000) fSelbst *= .7f;
			else if (bNimmt && fLaut > fHoch) fHoch = fLaut;
			if (fSelbst < .25f) fSelbst = .25f;
			nStill = fSpitze ? 0 : nStill + 1;
			m_p->m_bMikroDa = nStill < 100;		// nur Nullen: Da steckt keins
			if (m_p->m_bTon || m_p->m_pS->lage == Sprache::Lage::Spricht) { bNimmt = FALSE; nVor = 0; continue; }	// nicht auf sich selbst hören
			m_p->m_Ohr.nachlauf = m_p->m_Mikro.nPause / 10;
			const Ohr::Was w = m_p->m_Ohr.hoere (d);
			if (!bNimmt)
			{
				if (nVor == 15) memmove (Vor, Vor + Ohr::kSchritt, 14 * Ohr::kSchritt * sizeof (s16)), nVor = 14;
				memcpy (Vor + nVor++ * Ohr::kSchritt, d, sizeof d);
			}
			if (w == Ohr::Was::Anfang)
			{
				bNimmt = TRUE;
				memcpy (m_p->m_pTon, Vor, nVor * Ohr::kSchritt * sizeof (s16));
				m_nTon = nVor * Ohr::kSchritt;
				nVor = 0;
			}
			else if (bNimmt && m_nTon + Ohr::kSchritt <= TON_MAX)
			{
				memcpy (m_p->m_pTon + m_nTon, d, sizeof d);
				m_nTon += Ohr::kSchritt;
			}
			if (w == Ohr::Was::Ende)
			{
				if (fHoch && fHoch < 9000) fSelbst *= fHoch < 4500 ? 1.4f : 1.15f;
				if (fSelbst > 6) fSelbst = 6;
				fHoch = 0;
			}
			if (w == Ohr::Was::Ende && bNimmt) bNimmt = FALSE, m_p->Satz (m_p->m_pTon, m_nTon);
		}
		delete q;
		m_p->m_bMikroDa = FALSE;
		m_p->m_bMikroAufgabe = FALSE;
	}
private:
	CSprachDienst *m_p;
	unsigned m_nTon = 0;
};

// ---------------------------------------------------------------- Gibt die Ansage an den Sonos. Nur den einen geheimen Namen, sonst nichts
class CAnsage : public CTask
{
public:
	CAnsage (CSprachDienst *p, CSocket *pSocket = 0) : m_p (p), m_pSocket (pSocket) { SetName ("ansage"); }
	~CAnsage (void) { delete m_pSocket; }
	void Run (void) override
	{
		if (!m_pSocket)
		{
			m_pSocket = new CSocket (m_p->m_pNetz, IPPROTO_TCP);
			if (m_pSocket->Bind (PORT_ANSAGE) < 0 || m_pSocket->Listen (4) < 0) return;
			while (1)
			{
				CIPAddress IP;
				u16 nPort;
				CSocket *p = m_pSocket->Accept (&IP, &nPort);
				if (p) new CAnsage (m_p, p); else CScheduler::Get ()->MsSleep (200);
			}
		}
		char b[FRAME_BUFFER_SIZE + 1];
		m_pSocket->SetOptionReceiveTimeout (3000000);
		const int n = m_pSocket->Receive (b, FRAME_BUFFER_SIZE, 0);
		if (n <= 0) return;
		b[n] = 0;
		const boolean bKopf = !strncmp (b, "HEAD ", 5);
		const char *pPfad = strchr (b, ' ');
		const unsigned l = strlen (m_p->m_Pfad);
		CString K;
		if (!pPfad || !l || strncmp (pPfad + 1, m_p->m_Pfad, l) || pPfad[1 + l] != ' ')
		{
			K = "HTTP/1.1 404 Not Found\r\nContent-Length: 0\r\nConnection: close\r\n\r\n";
			m_pSocket->Send ((const char *) K, K.GetLength (), 0);
			return;
		}
		struct THoert { unsigned &n; THoert (unsigned &z) : n (z) { n++; } ~THoert (void) { n--; } } Hoert (m_p->m_nHoeren);	// so lange bleibt sie
		const size_t nAlle = m_p->m_nAnsage;
		K.Format ("HTTP/1.1 200 OK\r\nContent-Type: audio/wav\r\nContent-Length: %u\r\nConnection: close\r\n\r\n", (unsigned) nAlle);
		m_pSocket->Send ((const char *) K, K.GetLength (), 0);
		for (size_t o = 0; !bKopf && o < nAlle && m_p->m_pAnsage;)
		{
			const size_t m = nAlle - o > 8192 ? 8192 : nAlle - o;
			if (m_pSocket->Send (m_p->m_pAnsage + o, m, 0) < 0) return;	// wartet, bis Platz ist
			o += m;
		}
	}
private:
	CSprachDienst *m_p;
	CSocket *m_pSocket;
};

// ---------------------------------------------------------------- Dienst
CSprachDienst::CSprachDienst (CNetSubSystem *pNetz, CInterruptSystem *pInterrupt)
:	CTask (0x20000), m_pNetz (pNetz), m_pInterrupt (pInterrupt), m_Leitung (pNetz), m_pS (new Sprache (m_Leitung, 0, PUFFER)),
	m_GoogleCode (), m_bGoogle (FALSE), m_pGast (0), m_bMikro (FALSE), m_bMikroStumm (FALSE), m_bMikroAufgabe (FALSE), m_bMikroDa (FALSE), m_bLaut (TRUE), m_bNeu (FALSE), m_bTon (FALSE), m_bSuche (FALSE), m_Hoer (Taub), m_nHorchtBis (0),
	m_Frage (), m_Antwort (), m_nNr (0), m_pTon (0), m_nTon (0), m_pPuffer (0), m_nGebraucht (0), m_nHoeren (0), m_pAnsage (0), m_nAnsage (0), m_Pfad (), m_nGelernt (0), m_nSonos (0), m_Mikro {0, 0, 1, 450}, m_nMikroArt (0)
{
	SetName ("sprache");
}

// Je Zeile „Teil<Tab>Adresse<Tab>Modell<Tab>Schlüssel“
void CSprachDienst::Laden (void)
{
	const unsigned MAX = 6000;
	char *const t = new char[MAX];
	t[DateiLesen (ORDNER "/wahl.txt", t, MAX - 1)] = 0;
	for (char *z = t, *pNaechste; *z; z = pNaechste)
	{
		pNaechste = strchr (z, '\n');
		if (!pNaechste) break;
		*pNaechste++ = 0;
		char *f[4] = {z};
		unsigned n = 1;
		for (char *p = z; *p && n < 4; p++) if (*p == '\t') *p = 0, f[n++] = p + 1;
		if (n == 4) Setzen (f[0], f[1], f[2], f[3]);
	}
	delete [] t;
	if (DateiLesen (ORDNER "/name.bin", m_Name, sizeof m_Name) == sizeof m_Name) m_nGelernt = Ohr::kMuster;
	m_pS->wesen[DateiLesen (SD "/wesen/stimme.txt", m_pS->wesen, sizeof m_pS->wesen - 1)] = 0;
}
boolean CSprachDienst::Sichern (void)
{
	const SpracheWahl &w = m_pS->wahl;
	CString T, Z;
	Z.Format ("hoeren\t%s\t%s\t%s\ndenken\t%s\t%s\t%s\n", w.hoeren.url, w.hoeren.modell, w.hoeren.schluessel, w.denken.url, w.denken.modell, w.denken.schluessel);
	T.Append (Z);
	Z.Format ("sprechen\t%s\t%s\t%s\nhaus\t%s\t\t%s\n", w.sprechen.url, w.sprechen.modell, w.sprechen.schluessel, w.haus, w.hausSchluessel);
	T.Append (Z);
	Z.Format ("sonos\t%s\t%u\t\nname\t%s\t\t\nmikro\t%s\t%u,%u,%u,%u\t\n", w.sonos, w.laut, w.name, modul::Gewaehlt (modul::Mikro) ? "an" : "", m_Mikro.nQuelle, m_Mikro.nStaerke, m_Mikro.nStreng, m_Mikro.nPause);
	T.Append (Z);
	static const char *const E[] = {"hoeren2", "denken2", "sprechen2"};
	for (unsigned i = 0; i < 3; i++) Z.Format ("%s\t%s\t%s\t%s\n", E[i], w.ersatz[i].url, w.ersatz[i].modell, w.ersatz[i].schluessel), T.Append (Z);
	Z.Format ("google\t%s\t\t%s\ngoogle-zugang\t%s\t\t\n", m_pS->google.id, m_pS->google.geheim, m_pS->google.dauer);
	T.Append (Z);
	return DateiSchreiben (ORDNER "/wahl.txt", (const char *) T, T.GetLength ());
}

const char *CSprachDienst::Setzen (const char *pTeil, const char *pUrl, const char *pModell, const char *pSchluessel)
{
	SpracheWahl &w = m_pS->wahl;
	const boolean bBehalten = !strcmp (pSchluessel, "-");
	unsigned nUrl = strlen (pUrl);
	while (nUrl && pUrl[nUrl-1] == '/') nUrl--;
	Dienst *d = !strcmp (pTeil, "hoeren") ? &w.hoeren : !strcmp (pTeil, "denken") ? &w.denken : !strcmp (pTeil, "sprechen") ? &w.sprechen : !strcmp (pTeil, "hoeren2") ? &w.ersatz[0] : !strcmp (pTeil, "denken2") ? &w.ersatz[1] : !strcmp (pTeil, "sprechen2") ? &w.ersatz[2] : 0;
	m_pS->neuGewaehlt ();
	Google &g = m_pS->google;
	if (d || !strcmp (pTeil, "haus"))
	{
		if (nUrl && strncmp (pUrl, "https://", 8) && strncmp (pUrl, "http://", 7)) return "Die Adresse beginnt mit http:// oder https://.";
		char *pU = d ? d->url : w.haus, *pS = d ? d->schluessel : w.hausSchluessel;
		if (nUrl >= sizeof w.haus || strlen (pSchluessel) >= (d ? sizeof d->schluessel : sizeof w.hausSchluessel) || (d && strlen (pModell) >= sizeof d->modell)) return "Eine Angabe ist zu lang.";
		// Neue Adresse, alter Schlüssel? Nie an jemand anderen schicken
		if (bBehalten && (strncmp (pU, pUrl, nUrl) || pU[nUrl])) return "Trag für die neue Adresse auch den Schlüssel ein.";
		memcpy (pU, pUrl, nUrl);
		pU[nUrl] = 0;
		if (d) strcpy (d->modell, pModell);
		if (!bBehalten) strcpy (pS, nUrl ? pSchluessel : "");
	}
	else if (!strcmp (pTeil, "google"))
	{
		if (strlen (pUrl) >= sizeof g.id || strlen (pSchluessel) >= sizeof g.geheim) return "Eine Angabe ist zu lang.";
		if (*pUrl && !strstr (pUrl, ".apps.googleusercontent.com")) return "Die Client-ID endet auf .apps.googleusercontent.com.";
		if (strcmp (g.id, pUrl))
		{
			if (bBehalten && *pUrl) return "Trag auch den Clientschlüssel ein.";
			g.vergiss ();
		}
		strcpy (g.id, pUrl);
		if (!bBehalten || !*pUrl) strcpy (g.geheim, *pUrl ? pSchluessel : "");
	}
	else if (!strcmp (pTeil, "google-zugang")) { if (!m_bNeu || strlen (pUrl) >= sizeof g.dauer) return "Das kenne ich nicht."; strcpy (g.dauer, pUrl); }
	else if (!strcmp (pTeil, "sonos"))
	{
		u8 IP[4];
		if (*pUrl && !IPLesen (pUrl, IP) && (!CMusikDienst::IstFremd (pUrl) || strlen (pUrl) >= sizeof w.sonos || strchr (pUrl, '\t') || strchr (pUrl, '\n') || strchr (pUrl, '\r'))) return "Den Lautsprecher kenne ich nicht.";
		strcpy (w.sonos, pUrl);
		unsigned v = 0;
		for (const char *p = pModell; *p >= '0' && *p <= '9' && v < 100; p++) v = v * 10 + *p - '0';
		w.laut = v > 100 ? 100 : v;
	}
	else if (!strcmp (pTeil, "name"))
	{
		if (strlen (pUrl) >= sizeof w.name) return "Der Name ist zu lang.";
		if (strcmp (w.name, pUrl) && w.name[0]) m_nGelernt = 0;	// neuer Name, neu beibringen
		strcpy (w.name, pUrl);
	}
	else if (!strcmp (pTeil, "mikro"))	// Quelle, Verstärkung in Prozent (0 = von selbst), wie genau der Name passen muss, Pause bis zum Satzende in ms
	{
		unsigned v[4] = {m_Mikro.nQuelle, m_Mikro.nStaerke, m_Mikro.nStreng, m_Mikro.nPause}, k = 0;
		for (const char *p = pModell; *p && k < 4; k++) { v[k] = 0; while (*p >= '0' && *p <= '9' && v[k] < 10000) v[k] = v[k] * 10 + *p++ - '0'; if (*p) p++; }
		if (v[0] > 2 || v[1] > 600 || v[2] > 2 || v[3] < 300 || v[3] > 2000) return "Das kenne ich nicht.";
		m_Mikro = {v[0], v[1], v[2], v[3]};
	}
	else return "Das kenne ich nicht.";
	return m_bNeu || Sichern () ? "" : "Die SD-Karte nimmt nichts an.";
}

const char *CSprachDienst::Mikrofon (boolean bAn)
{
#if defined TAFFLYN_EMULATOR || defined TAFFLYN_LINUX
	(void) bAn;
	return "Hier gibt es kein Mikrofon.";
#else
	return modul::Setzen ("mikro", bAn);	// Schalter () stellt es gleich danach um
#endif
}
void CSprachDienst::Schalter (void)
{
	m_pS->an.haus = modul::An (modul::Haus);
	m_pS->an.google = modul::An (modul::Google);
	m_pS->an.denken = modul::An (modul::Ki);
#if !defined TAFFLYN_EMULATOR && !defined TAFFLYN_LINUX
	const boolean bAn = modul::An (modul::Mikro);
	if (!bAn) m_bMikroStumm = FALSE;
	if (bAn && !m_bMikro && !m_bMikroAufgabe && !m_bMikroStumm)
	{
		if (!m_pTon) m_pTon = new s16[TON_MAX];
		m_bMikro = m_bMikroAufgabe = TRUE;
		m_Hoer = Wacht;
		new CMikrofon (this);
	}
	else if (m_bMikro && (!bAn || m_bMikroStumm)) m_bMikro = FALSE, m_Hoer = Taub;
#endif
}
boolean CSprachDienst::Fertig (modul::TModul m) const
{
	const SpracheWahl &w = m_pS->wahl;
	switch (m)
	{
	case modul::Sprache: return m_pS->mitHaus () || m_pS->mitDenken () || m_pS->mitGoogle ();
	case modul::Ki: return w.denken.da ();
	case modul::Google: return m_pS->google.da ();
	case modul::Haus: return w.haus[0] != 0;
	case modul::Radio: return w.sonos[0] != 0;
	case modul::Ansage: return w.sonos[0] && (w.sprechen.da () || !strncmp (w.sonos, "e-", 2));	// Echos sprechen selbst
	case modul::Mikro: return m_bMikroDa && w.hoeren.da ();
	default: return w.hoeren.da () && (m_pS->mitHaus () || m_pS->mitDenken () || m_pS->mitGoogle ());
	}
}
const char *CSprachDienst::Zuhoeren (void)
{
	if (!m_bMikro) return "Schalte zuerst das Mikrofon ein.";
	m_nHorchtBis = CTimer::Get ()->GetUptime () + 10;
	m_Hoer = Horcht;
	return "";
}
const char *CSprachDienst::Lernen (void)
{
	if (!m_bMikro) return "Schalte zuerst das Mikrofon ein.";
	m_nGelernt = 0;
	m_Hoer = Lernt;
	return "";
}

void CSprachDienst::Satz (const s16 *, unsigned n)
{
	if (m_Hoer == Lernt)
	{
		if (!m_Ohr.muster (m_Name[m_nGelernt])) return;			// zu kurz oder zu lang
		// Klingt es ganz anders als das erste Mal, war es wohl nicht der Name
		if (m_nGelernt && Ohr::abstand (m_Name[0], m_Name[m_nGelernt]) > 30) return;
		if (++m_nGelernt == Ohr::kMuster) m_Hoer = Wacht, DateiSchreiben (ORDNER "/name.bin", m_Name, sizeof m_Name);
		return;
	}
	const unsigned t = CTimer::Get ()->GetUptime ();
	if (m_Hoer == Horcht && t > m_nHorchtBis) m_Hoer = Wacht;
	if (m_Hoer == Wacht)
	{
		boolean bGelernt = m_nGelernt == Ohr::kMuster;
		bool bDahinter = false;
		if (!bGelernt || m_Ohr.name (m_Name, Ohr::kMuster, &bDahinter) > Ohr::grenze (m_Name, Ohr::kMuster) * (m_Mikro.nStreng == 0 ? 1.15f : m_Mikro.nStreng == 2 ? .87f : 1.f)) return;	// nicht gemeint. Der Ton bleibt hier
		if (!bDahinter) { m_nHorchtBis = t + 8; m_Hoer = Horcht; return; }
	}
	m_Hoer = Wacht;
	m_nTon = n;
	m_bTon = TRUE;		// ab jetzt gehört die Aufnahme Bearbeiten()
}

const char *CSprachDienst::GoogleCode (const char *pCode)
{
	if (!Frei ()) return "Ich bin noch bei der letzten Frage.";
	if (!m_pS->google.id[0]) return "Trag zuerst Client-ID und Clientschlüssel ein.";
	if (strlen (pCode) < 10 || strlen (pCode) >= sizeof m_GoogleCode) return "In der Adresse steht kein Code. Kopiere sie ganz.";
	strcpy (m_GoogleCode, pCode);
	m_bGoogle = TRUE;
	while (m_bGoogle) CScheduler::Get ()->MsSleep (50);	// die Leitung gehört dem Dienst, er erledigt es
	return m_GoogleCode;
}

const char *CSprachDienst::Fragen (const char *pText, boolean bLaut)
{
	if (!modul::An (modul::Sprache)) return "Die Sprache ist ausgeschaltet. Den Schalter findest du unter „Module“.";
	if (!Frei ()) return "Ich bin noch bei der letzten Frage.";
	if (strlen (pText) >= sizeof m_Frage) return "Das ist zu lang.";
	strcpy (m_Frage, pText);
	m_bLaut = bLaut;
	m_bNeu = TRUE;
	return "";
}

// 3 MB erst, wenn wirklich jemand spricht. Aufraeumen () gibt sie zurück, wenn kein Lautsprecher mehr daraus holt
u8 *CSprachDienst::Ansage (void) { return m_pAnsage ? m_pAnsage : m_pAnsage = new u8[ANSAGE_MAX]; }

boolean CSprachDienst::Puffer (void)
{
	if (!m_pPuffer) m_pS->puffer (m_pPuffer = new char[PUFFER]);
	return m_pPuffer != 0;
}
void CSprachDienst::Aufraeumen (void)
{
	const unsigned t = CTimer::Get ()->GetUptime ();
	if (t <= m_nGebraucht + 15) return;		// gleich kommt vielleicht die nächste Frage
	if (m_pPuffer) m_pS->puffer (0), delete [] m_pPuffer, m_pPuffer = 0;
	if (m_pAnsage && !m_nHoeren) delete [] m_pAnsage, m_pAnsage = 0, m_nAnsage = 0;
	if (m_pTon && !m_bMikroAufgabe) delete [] m_pTon, m_pTon = 0;
}

void CSprachDienst::Bearbeiten (void)
{
	const boolean bTon = m_bTon;
	boolean bGut = TRUE;
	if (bTon) bGut = m_pS->hoere (m_pTon, m_nTon, Ohr::kHz, m_Frage, sizeof m_Frage), m_bLaut = TRUE;
	m_bNeu = FALSE;
	static char a[900];
	if (bGut && bTon) ohneNamen (m_Frage, m_pS->wahl.name);
	if (bGut) bGut = m_pS->antworte (m_Frage, a, sizeof a);
	strcpy (m_Antwort, bGut ? a : "");
	m_nNr++;
	const char *pBox = m_pS->wahl.sonos;
	const boolean bFremd = CMusikDienst::IstFremd (pBox);
	const auto fremd = [&] (const char *pUrl, unsigned nDauer)
	{
		m_pS->lage = Sprache::Lage::Spricht;
		const char *p = CMusikDienst::Get () ? CMusikDienst::Get ()->Ansage (pBox, pUrl, m_Antwort, nDauer, m_pS->wahl.laut) : "Der Dienst für die Lautsprecher läuft nicht. Starte TafflynOS neu.";
		m_pS->melde (*p ? p : 0);
	};
	if (bGut && m_bLaut && modul::An (modul::Ansage) && !strncmp (pBox, "e-", 2)) fremd ("", 0);
	else if (bGut && m_bLaut && modul::An (modul::Ansage) && m_pS->wahl.sprechen.da () && pBox[0])
	{
		m_Pfad[0] = 0;
		size_t n = 0;
		if (Stimme (m_Antwort, Ansage (), ANSAGE_MAX, &n))
		{
			u8 z[8];
			ZufallsBytes (z, sizeof z);
			CString P;
			P.Format ("/%02x%02x%02x%02x%02x%02x%02x%02x.wav", z[0], z[1], z[2], z[3], z[4], z[5], z[6], z[7]);
			m_nAnsage = n;
			strcpy (m_Pfad, P);
			P.Format ("http://%s:%u%s", g_Zustand.IP, PORT_ANSAGE, m_Pfad);
			const u32 nJeSekunde = m_pAnsage[28] | m_pAnsage[29] << 8 | m_pAnsage[30] << 16;
			const unsigned nDauer = nJeSekunde ? n * 1000 / nJeSekunde : 5000;
			if (bFremd) fremd (P, nDauer); else m_pS->sonosSpiele (P, nDauer);
			CScheduler::Get ()->MsSleep (300);
			m_Pfad[0] = 0;
		}
	}
	m_bTon = FALSE;
	m_nGebraucht = CTimer::Get ()->GetUptime ();
}

// „Licht eingeschaltet“ sagt er oft. Einmal gesprochen, liegt es auf der Karte: Das geht sofort und kostet kein Kontingent
boolean CSprachDienst::Stimme (const char *pText, u8 *pZiel, size_t nMax, size_t *pLaenge)
{
	struct TKopf { char Art[4]; u32 nBytes; u8 Pruef[32]; } K;
	if (!pZiel) return FALSE;
	const Dienst &d = m_pS->wahl.sprechen;
	tafflyn::Sha256 S;
	S.update (d.url, strlen (d.url) + 1);
	S.update (d.modell, strlen (d.modell) + 1);
	S.update (pText, strlen (pText));
	u8 h[32];
	S.final (h);
	CString Pfad;
	Pfad.Format (ORDNER "/stimme/%02x.bin", h[0]);
	size_t n = DateiLesen (Pfad, pZiel, nMax);
	memcpy (&K, pZiel, sizeof K);
	if (n > sizeof K && !memcmp (K.Art, "TSV1", 4) && K.nBytes == n - sizeof K && !memcmp (K.Pruef, h, 32))
	{
		memmove (pZiel, pZiel + sizeof K, K.nBytes);
		*pLaenge = K.nBytes;
		return TRUE;
	}
	if (!m_pS->sprich (pText, pZiel + sizeof K, nMax - sizeof K, pLaenge)) return FALSE;
	n = *pLaenge;
	memcpy (K.Art, "TSV1", 4);
	K.nBytes = n;
	memcpy (K.Pruef, h, 32);
	memcpy (pZiel, &K, sizeof K);
	if (n < 700000) DateiSchreiben (Pfad, pZiel, n + sizeof K);	// lange Antworten kommen kaum zweimal
	memmove (pZiel, pZiel + sizeof K, n);
	return TRUE;
}

// Ein Tafflyn hat einen Befehl gebracht. Was auch schiefgeht: Er bekommt immer einen Satz, den man verstehen kann
void CSprachDienst::GastBearbeiten (void)
{
	CTafflynRuf *g = m_pGast;
	static char a[900];
	const char *pFehler = 0;
	if (!m_pTon) m_pTon = new s16[TON_MAX];
	const unsigned n = m_pTon ? g->Ton (m_pTon, TON_MAX) : 0;
	char Eigener[sizeof m_pS->wahl.name];
	strcpy (Eigener, m_pS->wahl.name);
	if (g->Name ()[0]) strcpy (m_pS->wahl.name, g->Name ());	// Es antwortet, wer gefragt wurde
	boolean bGut = m_pS->hoere (m_pTon, n, Ohr::kHz, m_Frage, sizeof m_Frage);
	if (bGut) ohneNamen (m_Frage, m_pS->wahl.name);
	if (!bGut) pFehler = "Das hat gerade nicht geklappt. Versuch es gleich noch einmal.";
	else if (!m_Frage[0]) bGut = FALSE, pFehler = "Ich habe dich nicht verstanden.";
	else if (!m_pS->antworte (m_Frage, a, sizeof a)) bGut = FALSE, pFehler = "Das hat gerade nicht geklappt. Versuch es gleich noch einmal.";
	strcpy (m_pS->wahl.name, Eigener);
	char Fehler[160];
	strcpy (Fehler, m_pS->fehler ());
	const boolean bFehler = m_pS->lage == Sprache::Lage::Fehler;	// den Grund zeigt die Seite der Basis
	if (pFehler) strcpy (a, pFehler);
	strcpy (m_Antwort, a);
	m_nNr++;
	size_t nWav = 0;
	if (m_pS->wahl.sprechen.da () && Stimme (a, Ansage (), ANSAGE_MAX, &nWav))
	{
		s16 *pSprache = new s16[SPRACHE_MAX];
		g->Antwort (pSprache, pSprache ? wavNach16k (m_pAnsage, nWav, pSprache, SPRACHE_MAX) : 0, bGut, a);	// kehrt erst zurück, wenn alles gesendet ist
		delete [] pSprache;
	}
	else g->Antwort (0, 0, bGut, a);
	m_pS->melde (bFehler ? Fehler : 0);
	m_pGast = 0;
	m_nGebraucht = CTimer::Get ()->GetUptime ();
}

// Lautsprecher melden sich auf einen Ruf (SSDP). Danach fragt er sie nach ihrem Namen
void CSprachDienst::Suchen (void)
{
	CSocket S (m_pNetz, IPPROTO_UDP);
	if (S.Bind (1901) < 0 || S.SetOptionBroadcast (TRUE) < 0) return;
	static const char Ruf[] = "M-SEARCH * HTTP/1.1\r\nHOST: 239.255.255.250:1900\r\nMAN: \"ssdp:discover\"\r\nMX: 1\r\nST: urn:schemas-upnp-org:device:ZonePlayer:1\r\n\r\n";
	CIPAddress Alle;
	Alle.SetBroadcast ();
	static const u8 Gruppe[] = {239, 255, 255, 250};
	char IP[8][16];
	unsigned n = 0;
	static char b[FRAME_BUFFER_SIZE + 1];
	for (unsigned i = 0; i < 60; i++)
	{
		if (i % 20 == 0) S.SendTo (Ruf, sizeof Ruf - 1, MSG_DONTWAIT, Alle, 1900), S.SendTo (Ruf, sizeof Ruf - 1, MSG_DONTWAIT, CIPAddress (Gruppe), 1900);
		CScheduler::Get ()->MsSleep (50);
		CIPAddress Von2;
		u16 nPort;
		int k;
		while ((k = S.ReceiveFrom (b, FRAME_BUFFER_SIZE, MSG_DONTWAIT, &Von2, &nPort)) > 0)
		{
			b[k] = 0;
			if (!strstr (b, "ZonePlayer")) continue;
			CString T;
			Von2.Format (&T);
			unsigned j = 0;
			while (j < n && strcmp (IP[j], T)) j++;
			if (j == n && n < 8) strcpy (IP[n++], T);
		}
	}
	m_nSonos = 0;
	for (unsigned i = 0; i < n; i++)
	{
		strcpy (m_Sonos[i].IP, IP[i]);
		if (!m_pS->sonosName (IP[i], m_Sonos[i].Name, sizeof m_Sonos[i].Name)) strcpy (m_Sonos[i].Name, "Sonos");
		m_nSonos = i + 1;
	}
}

void CSprachDienst::Run (void)
{
	m_bNeu = TRUE;			// beim Laden nichts zurückschreiben
	Laden ();
	m_bNeu = FALSE;
	new CAnsage (this);
	new CTafflynRuf (this);
	unsigned nSuche = 0;
	while (1)
	{
		Schalter ();
		if (m_bGoogle || m_pGast || m_bNeu || m_bTon || m_bSuche)
		{
			m_nGebraucht = CTimer::Get ()->GetUptime ();
			static const char Voll[] = "Der Speicher reicht nicht.";
			if (!Puffer ())
			{
				if (m_bGoogle) strcpy (m_GoogleCode, Voll), m_bGoogle = FALSE;
				if (m_pGast) m_pGast->Antwort (0, 0, FALSE, "Das hat gerade nicht geklappt. Versuch es gleich noch einmal."), m_pGast = 0;
				if (m_bNeu || m_bTon) m_pS->melde (Voll), m_bNeu = m_bTon = FALSE;
				CScheduler::Get ()->MsSleep (1000);
				continue;
			}
		}
		else Aufraeumen ();
		if (m_bGoogle)
		{
			const char *p = m_pS->googleCode (m_GoogleCode);
			strncpy (m_GoogleCode, p ? p : Sichern () ? "" : "Die SD-Karte nimmt nichts an.", sizeof m_GoogleCode - 1);
			m_bGoogle = FALSE;
		}
		if (m_pGast) GastBearbeiten ();
		else if (m_bNeu || m_bTon) Bearbeiten ();
		const unsigned t = CTimer::Get ()->GetUptime ();
		if (m_Hoer == Horcht && t > m_nHorchtBis + 6) m_Hoer = Wacht;
		if (m_bSuche && t >= nSuche) m_bSuche = FALSE, nSuche = t + 60, Suchen ();
		CScheduler::Get ()->MsSleep (30);
	}
}

void CSprachDienst::Json (CString *pZiel, boolean bSuche)
{
	if (bSuche) m_bSuche = TRUE;	// drei Sekunden lang nach Lautsprechern schauen, dabei ruhen die Fragen
	const SpracheWahl &w = m_pS->wahl;
	CString T;
	static const char *const Hoer[] = {"taub", "wacht", "lernt", "horcht"};
	const boolean bBusy = !Frei ();
	T.Format ("{\"nr\":%u,\"lage\":%u,\"beschaeftigt\":%s,\"geschaltet\":%s,\"mikro\":%s,\"mikroda\":%s,\"hoer\":\"%s\",\"gelernt\":%u,\"pegel\":%u,\"laut\":%u,\"frage\":", m_nNr, (unsigned) m_pS->lage, bBusy ? "true" : "false",
		  m_pS->geschaltet () ? "true" : "false", m_bMikro ? "true" : "false", m_bMikroDa ? "true" : "false", Hoer[m_Hoer], m_nGelernt, (unsigned) m_Ohr.pegel (), w.laut);
	pZiel->Append (T);
	JsonText (pZiel, m_Frage);
	pZiel->Append (",\"antwort\":");
	JsonText (pZiel, m_Antwort);
	pZiel->Append (",\"fehler\":");
	JsonText (pZiel, m_pS->lage == Sprache::Lage::Fehler ? m_pS->fehler () : "");
	pZiel->Append (",\"name\":");
	JsonText (pZiel, w.name);
	T.Format (",\"mikrousb\":%s,\"mikroart\":%u,\"mikrowahl\":[%u,%u,%u,%u]", RASPPI >= 4 ? "true" : "false", m_bMikroDa ? m_nMikroArt : 0, m_Mikro.nQuelle, m_Mikro.nStaerke, m_Mikro.nStreng, m_Mikro.nPause);
	pZiel->Append (T);
	pZiel->Append (",\"sonos\":");
	JsonText (pZiel, w.sonos);
	const Dienst Haus = [&] { Dienst d; strcpy (d.url, w.haus); d.schluessel[0] = w.hausSchluessel[0]; return d; } ();
	const struct { const char *pName; const Dienst *d; } L[] = {{"hoeren", &w.hoeren}, {"denken", &w.denken}, {"sprechen", &w.sprechen}, {"haus", &Haus}, {"hoeren2", &w.ersatz[0]}, {"denken2", &w.ersatz[1]}, {"sprechen2", &w.ersatz[2]}};
	for (const auto &l : L)
	{
		T.Format (",\"%s\":{\"schluessel\":%s,\"url\":", l.pName, l.d->schluessel[0] ? "true" : "false");
		pZiel->Append (T);
		JsonText (pZiel, l.d->url);
		pZiel->Append (",\"modell\":");
		JsonText (pZiel, l.d->modell);
		pZiel->Append ("}");
	}
	pZiel->Append (m_pS->google.da () ? ",\"google\":{\"da\":true,\"id\":" : ",\"google\":{\"da\":false,\"id\":");
	JsonText (pZiel, m_pS->google.id);
	pZiel->Append ("},\"funde\":[");
	for (unsigned i = 0; i < m_nSonos; i++)
	{
		pZiel->Append (i ? ",{\"ip\":\"" : "{\"ip\":\"");
		pZiel->Append (m_Sonos[i].IP);
		pZiel->Append ("\",\"name\":");
		JsonText (pZiel, m_Sonos[i].Name);
		pZiel->Append (",\"art\":\"Sonos\"}");
	}
	if (CMusikDienst::Get ()) CMusikDienst::Get ()->Funde (pZiel, m_nSonos > 0, bSuche);
	pZiel->Append ("]}");
}
