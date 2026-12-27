// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
#include "funkton.h"
#include "tafflyn/crypto.hpp"
#include <string.h>

#define MINIMP3_ONLY_MP3
#define MINIMP3_NO_SIMD
#define MINIMP3_IMPLEMENTATION
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wall"
#pragma GCC diagnostic ignored "-Wextra"
#include "minimp3.h"
#pragma GCC diagnostic pop

namespace funkton
{
// ---------------------------------------------------------------- Ton
struct TInnen { mp3dec_t D; mp3d_sample_t Ton[MINIMP3_MAX_SAMPLES_PER_FRAME]; };

static float Sinus (float x)			// libm braucht errno, das es hier nicht gibt
{
	const float pi = 3.14159265f;
	x -= 2 * pi * (float) (int) (x / (2 * pi));
	if (x > pi) x -= 2 * pi;
	if (x < -pi) x += 2 * pi;
	if (x > pi / 2) x = pi - x;
	if (x < -pi / 2) x = -pi - x;
	const float q = x * x;
	return x * (1 - q / 6 * (1 - q / 20 * (1 - q / 42 * (1 - q / 72))));
}
static float Cosinus (float x) { return Sinus (x + 1.57079633f); }

Wandler::Wandler (void) : m_p (new TInnen) { Leeren (); }
Wandler::~Wandler (void) { delete m_p; }
void Wandler::Leeren (void)
{
	mp3dec_init (&m_p->D);
	m_n = 0, m_nHz = 0, m_nPos = 0, m_nUhr = 0;
	memset (m_Alt, 0, sizeof m_Alt);
}
void Wandler::Nimm (const uint8_t *p, size_t n)
{
	if (n > Platz ()) n = Platz ();
	memcpy (m_Ein + m_n, p, n), m_n += n;
}
void Wandler::Rate (int nHz)
{
	if (nHz == m_nHz) return;
	m_nHz = nHz, m_nUhr = 0;
	// Fenster-Sinc gegen Spiegeltöne: Grenze 7 kHz oder 44 % der Eingabe, was kleiner ist
	const float pi = 3.14159265f, fHoch = 7000.f / (float) nHz, fGrenze = fHoch < .44f ? fHoch : .44f;
	for (int p = 0; p < Phasen; p++)
	{
		float h[Lang], fSumme = 0;
		for (int i = 0; i < Lang; i++)
		{
			const float x = (float) i - (Lang / 2 - 1) - (float) p / Phasen, f = ((float) i - (float) p / Phasen + 1) / (Lang + 1);
			const float fFenster = .42f - .5f * Cosinus (2 * pi * f) + .08f * Cosinus (4 * pi * f);
			h[i] = (x < 1e-4f && x > -1e-4f ? 2 * fGrenze : Sinus (2 * pi * fGrenze * x) / (pi * x)) * fFenster;
			fSumme += h[i];
		}
		for (int i = 0; i < Lang; i++) { const float w = h[i] / fSumme * 16384; m_Filter[p * Lang + i] = (int16_t) (w < 0 ? w - .5f : w + .5f); }
	}
}
int Wandler::Rechne (int16_t *pZiel)
{
	if (m_n < 2048) return -1;		// der Decoder prüft, ob nach dem Rahmen ein weiterer kommt
	mp3dec_frame_info_t I;
	const int n = mp3dec_decode_frame (&m_p->D, m_Ein, (int) m_n, m_p->Ton, &I);
	const size_t nWeg = I.frame_bytes > 0 ? ((size_t) I.frame_bytes < m_n ? (size_t) I.frame_bytes : m_n) : m_n > 8192 ? m_n - 2048 : 0;
	memmove (m_Ein, m_Ein + nWeg, m_n - nWeg);
	m_n -= nWeg;
	if (n <= 0 || I.hz < 8000) return nWeg ? 0 : -1;
	Rate (I.hz);
	int nAus = 0;
	for (int i = 0; i < n; i++)
	{
		const int16_t *q = m_p->Ton + i * I.channels;
		m_Alt[m_nPos] = m_Alt[m_nPos + Lang] = (int16_t) (I.channels == 1 ? q[0] : (q[0] + q[1]) / 2);
		m_nPos = (m_nPos + 1) % Lang;
		for (; m_nUhr < 16000; m_nUhr += (uint32_t) m_nHz)
		{
			const int16_t *h = m_Filter + m_nUhr * Phasen / 16000 * Lang, *a = m_Alt + m_nPos;
			int32_t s = 8192;
			for (int k = 0; k < Lang; k++) s += h[k] * a[k];
			s >>= 14;
			if (nAus < Max) pZiel[nAus++] = (int16_t) (s < -32768 ? -32768 : s > 32767 ? 32767 : s);
		}
		m_nUhr -= 16000;
	}
	return nAus;
}

// ---------------------------------------------------------------- Funk
enum : uint8_t { TonArt = 0, InfoArt = 1, HoertArt = 2, StoppArt = 3, WeiterArt = 4 };
enum { Kopf = 25, Mac = 8, Typ = 0x74, Netz = 0xFA52, InfoAlle = 2000, HoererMs = 12000 };
static uint32_t Her (uint32_t a, uint32_t b) { return (int32_t) (a - b) < 0 ? 0 : a - b; }
static void Setz (uint8_t *p, uint32_t v) { for (int i = 0; i < 4; i++) p[i] = (uint8_t) (v >> 8 * i); }
static uint32_t Lies (const uint8_t *p) { return (uint32_t) p[0] | (uint32_t) p[1] << 8 | (uint32_t) p[2] << 16 | (uint32_t) p[3] << 24; }

Sender::Sender (uint32_t nID, TRaus *pRaus, void *pWer)
:	nGesendet (0), nNochmal (0), m_nID (nID), m_pRaus (pRaus), m_pWer (pWer), m_nKey (0), m_nLauf (0), m_nHoerer (0), m_nStrom (0), m_nNr (0), m_nInfo (0),
	m_nGuthabenMs (0), m_nWeiter (0), m_fGuthaben (8), m_bInfo (false), m_bWeiter (false), m_Lage (Lage::Aus)
{
	memset (m_Ring, 0, sizeof m_Ring);
	m_Sender[0] = m_Titel[0] = 0;
	Gruppe ("");
}
void Sender::Gruppe (const char *pPasswort)
{
	const size_t n = strlen (pPasswort) < Schluessel - 16 ? strlen (pPasswort) : Schluessel - 16;
	memcpy (m_Key, "DIY-ALF/", 8), memcpy (m_Key + 8, pPasswort, n), memcpy (m_Key + 8 + n, "/radio", 6);
	m_nKey = 14 + n;
}
void Sender::Zeichen (uint8_t *pMac, const uint8_t *p, size_t n) const
{
	static const uint8_t Null = 0;		// Byte 4 darf sich beim Weiterreichen ändern
	uint8_t h[32];
	tafflyn::HmacSha256 H (m_Key, m_nKey);
	H.update (p, 4), H.update (&Null, 1), H.update (p + 5, n - 5);
	H.final (h);
	memcpy (pMac, h, Mac);
}
bool Sender::Sende (uint8_t nArt, const uint8_t *p, size_t n)
{
	uint8_t z[250];
	if (Kopf + 1 + n + Mac > sizeof z) return false;
	memset (z, 0, Kopf);
	z[0] = 'A', z[1] = 'L', z[2] = 1, z[3] = Typ, z[6] = Netz & 0xFF, z[7] = Netz >> 8;
	Setz (z + 8, m_nID);
	m_nLauf++, z[12] = (uint8_t) m_nLauf, z[13] = (uint8_t) (m_nLauf >> 8), z[15] = 1, z[24] = (uint8_t) (n + 1), z[25] = nArt;
	memcpy (z + 26, p, n);
	Zeichen (z + 26 + n, z, 26 + n);
	return m_pRaus (m_pWer, z, 26 + n + Mac);
}
bool Sender::SendeTon (const TStueck &s)
{
	uint8_t z[5 + sizeof s.d];
	z[0] = m_nStrom, Setz (z + 1, s.nNr), memcpy (z + 5, s.d, sizeof s.d);
	return Sende (TonArt, z, sizeof z);
}
void Sender::NeuerStrom (void)
{
	m_nStrom++, m_nNr = 0, m_Adpcm = tafflyn::Adpcm ();
	for (TStueck &s : m_Ring) s.bDa = s.bOffen = false;
}
void Sender::Ton (const int16_t *pTon, uint32_t ms)
{
	TStueck &s = m_Ring[m_nNr % Ring];
	s.nNr = m_nNr++, s.bDa = true, s.nZuletzt = ms, nGesendet++;
	s.d[0] = (uint8_t) m_Adpcm.wert, s.d[1] = (uint8_t) ((uint16_t) m_Adpcm.wert >> 8), s.d[2] = m_Adpcm.stufe;
	m_Adpcm.packe (pTon, Werte, s.d + 3);
	s.bOffen = !SendeTon (s);
}
static void Kopiere (char *pZiel, size_t nMax, const char *p)	// nicht mitten in einem Umlaut abschneiden
{
	size_t n = strlen (p);
	if (n >= nMax) for (n = nMax - 1; n && ((uint8_t) p[n] & 0xC0) == 0x80; n--) ;
	memcpy (pZiel, p, n), pZiel[n] = 0;
}
void Sender::Info (Lage l, const char *pSender, const char *pTitel)
{
	char s[sizeof m_Sender], t[sizeof m_Titel];
	Kopiere (s, sizeof s, pSender), Kopiere (t, sizeof t, pTitel);
	if (l == m_Lage && !strcmp (s, m_Sender) && !strcmp (t, m_Titel)) return;
	m_Lage = l, strcpy (m_Sender, s), strcpy (m_Titel, t), m_bInfo = true;
}
void Sender::Takt (uint32_t ms)
{
	const uint32_t d = Her (ms, m_nGuthabenMs);
	m_fGuthaben += .03f * (float) (d < 1000 ? d : 1000);	// höchstens 30 je Sekunde
	if (m_fGuthaben > 12) m_fGuthaben = 12;
	m_nGuthabenMs = ms;
	if ((m_bInfo || Her (ms, m_nInfo) >= InfoAlle) && Zuhoerer (ms))
	{
		uint8_t z[4 + sizeof m_Sender + sizeof m_Titel];
		const size_t a = strlen (m_Sender), b = strlen (m_Titel);
		z[0] = m_nStrom, z[1] = (uint8_t) m_Lage, z[2] = (uint8_t) a, memcpy (z + 3, m_Sender, a), z[3 + a] = (uint8_t) b, memcpy (z + 4 + a, m_Titel, b);
		if (Sende (InfoArt, z, 4 + a + b)) m_nInfo = ms, m_bInfo = false;
	}
	unsigned nZugleich = 3;			// älteste Lücke zuerst, sie wird am dringendsten gebraucht
	for (uint32_t n = m_nNr > Ring ? m_nNr - Ring : 0; n < m_nNr && nZugleich && m_fGuthaben >= 1; n++)
	{
		TStueck &s = m_Ring[n % Ring];
		if (!s.bDa || !s.bOffen || s.nNr != n) continue;
		if (!SendeTon (s)) break;
		s.bOffen = false, s.nZuletzt = ms, m_fGuthaben -= 1, nZugleich--, nNochmal++;
	}
}
bool Sender::Empfang (const uint8_t *p, size_t n, uint32_t ms)
{
	if (n < Kopf || p[0] != 'A' || p[1] != 'L' || p[3] != Typ || (p[6] | p[7] << 8) != Netz) return false;	// erst billig am Kopf aussortieren
	const size_t l = p[24];
	uint8_t m[Mac];
	if (p[2] != 1 || n > 250 || n != Kopf + l + Mac || !l) return true;
	Zeichen (m, p, Kopf + l);
	if (!tafflyn::gleichKonstant (m, p + Kopf + l, Mac)) return true;
	const uint32_t nVon = Lies (p + 8), nAn = Lies (p + 20);
	const uint8_t nArt = p[25];
	if (nVon == m_nID || (nAn && nAn != m_nID)) return true;
	unsigned i = 0;
	while (i < m_nHoerer && m_Hoerer[i].nID != nVon) i++;
	if (nArt == StoppArt) { if (i < m_nHoerer) m_Hoerer[i] = m_Hoerer[--m_nHoerer]; return true; }
	if (nArt != HoertArt && nArt != WeiterArt) return true;
	if (i == m_nHoerer)
	{
		for (i = 0; i < m_nHoerer;) if (Her (ms, m_Hoerer[i].ms) > HoererMs) m_Hoerer[i] = m_Hoerer[--m_nHoerer]; else i++;
		if (m_nHoerer == Hoerer) return true;
		m_Hoerer[m_nHoerer++].nID = nVon, m_bInfo = true;
	}
	m_Hoerer[i].ms = ms;
	if (nArt == WeiterArt) { if (Her (ms, m_nWeiter) > 700) m_nWeiter = ms, m_bWeiter = true; return true; }	// kommt zur Sicherheit doppelt
	if (l != 10 || p[26] != m_nStrom) return true;
	const uint32_t nAb = Lies (p + 27), nMaske = Lies (p + 31);
	for (uint32_t k = 0; k < 32; k++)
	{
		TStueck &s = m_Ring[(nAb + k) % Ring];
		if (nMaske >> k & 1 && s.bDa && s.nNr == nAb + k && Her (ms, s.nZuletzt) >= 40) s.bOffen = true;	// eben erst Nachgesendetes ist noch unterwegs
	}
	return true;
}
unsigned Sender::Zuhoerer (uint32_t ms, uint32_t *pID) const
{
	unsigned n = 0;
	for (unsigned i = 0; i < m_nHoerer; i++) if (Her (ms, m_Hoerer[i].ms) <= HoererMs) { if (pID) pID[n] = m_Hoerer[i].nID; n++; }
	return n;
}
}
