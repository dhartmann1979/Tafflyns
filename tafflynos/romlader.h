// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
// Spricht mit dem festen Lader im ESP32-C6 (BOOT unten, dann RESET). Der läuft auch, wenn im Flash nur noch Unsinn steht: So lässt sich eine
// Funkbrücke am Kabel immer retten. Protokoll wie esptool: https://docs.espressif.com/projects/esptool, „Serial Protocol“. Ohne Standardbibliothek, Test in kabel/pruefen.cpp
#pragma once
#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include "tafflyn/funkkabel.hpp"

namespace romlader
{
struct Weg
{
	virtual void Schreibe (const uint8_t *p, unsigned n) = 0;
	virtual unsigned Lies (uint8_t *p, unsigned nMax) = 0;		// was gerade da ist
	virtual void Pause (unsigned nMs) = 0;
	virtual uint32_t Ms (void) = 0;
	virtual void Tempo (unsigned nBaud) = 0;
};
struct Quelle	// das Abbild
{
	virtual bool Lies (uint32_t nAb, uint8_t *p, unsigned n) = 0;
	virtual void Fortschritt (unsigned nProzent) = 0;
};

class Md5
{
public:
	void Dazu (const uint8_t *p, size_t n) { for (m_n += n; n--;) { m_b[m_l++] = *p++; if (m_l == 64) Block (), m_l = 0; } }
	void Ende (uint8_t *pZiel)
	{
		const uint64_t nBit = m_n * 8;
		m_b[m_l++] = 0x80;
		if (m_l > 56) { while (m_l < 64) m_b[m_l++] = 0; Block (), m_l = 0; }
		while (m_l < 56) m_b[m_l++] = 0;
		for (unsigned i = 0; i < 8; i++) m_b[56 + i] = (uint8_t) (nBit >> 8 * i);
		Block ();
		for (unsigned i = 0; i < 16; i++) pZiel[i] = (uint8_t) (m_h[i / 4] >> 8 * (i % 4));
	}
private:
	void Block (void)
	{
		static const uint32_t K[64] = {
			0xd76aa478, 0xe8c7b756, 0x242070db, 0xc1bdceee, 0xf57c0faf, 0x4787c62a, 0xa8304613, 0xfd469501, 0x698098d8, 0x8b44f7af, 0xffff5bb1, 0x895cd7be, 0x6b901122, 0xfd987193, 0xa679438e, 0x49b40821,
			0xf61e2562, 0xc040b340, 0x265e5a51, 0xe9b6c7aa, 0xd62f105d, 0x02441453, 0xd8a1e681, 0xe7d3fbc8, 0x21e1cde6, 0xc33707d6, 0xf4d50d87, 0x455a14ed, 0xa9e3e905, 0xfcefa3f8, 0x676f02d9, 0x8d2a4c8a,
			0xfffa3942, 0x8771f681, 0x6d9d6122, 0xfde5380c, 0xa4beea44, 0x4bdecfa9, 0xf6bb4b60, 0xbebfbc70, 0x289b7ec6, 0xeaa127fa, 0xd4ef3085, 0x04881d05, 0xd9d4d039, 0xe6db99e5, 0x1fa27cf8, 0xc4ac5665,
			0xf4292244, 0x432aff97, 0xab9423a7, 0xfc93a039, 0x655b59c3, 0x8f0ccc92, 0xffeff47d, 0x85845dd1, 0x6fa87e4f, 0xfe2ce6e0, 0xa3014314, 0x4e0811a1, 0xf7537e82, 0xbd3af235, 0x2ad7d2bb, 0xeb86d391};
		static const uint8_t R[16] = {7, 12, 17, 22, 5, 9, 14, 20, 4, 11, 16, 23, 6, 10, 15, 21};
		uint32_t a = m_h[0], b = m_h[1], c = m_h[2], d = m_h[3];
		for (unsigned i = 0; i < 64; i++)
		{
			uint32_t f; unsigned g;
			if (i < 16) f = (b & c) | (~b & d), g = i;
			else if (i < 32) f = (d & b) | (~d & c), g = (5 * i + 1) & 15;
			else if (i < 48) f = b ^ c ^ d, g = (3 * i + 5) & 15;
			else f = c ^ (b | ~d), g = 7 * i & 15;
			const uint8_t *q = m_b + 4 * g;
			f += a + K[i] + (q[0] | q[1] << 8 | q[2] << 16 | (uint32_t) q[3] << 24);
			const unsigned r = R[i / 16 * 4 + i % 4];
			a = d, d = c, c = b, b += f << r | f >> (32 - r);
		}
		m_h[0] += a, m_h[1] += b, m_h[2] += c, m_h[3] += d;
	}
	uint32_t m_h[4] = {0x67452301, 0xefcdab89, 0x98badcfe, 0x10325476};
	uint8_t m_b[64];
	size_t m_l = 0;
	uint64_t m_n = 0;
};

enum { ChipC6 = 13 };
struct Teil { uint32_t nAb, nEnde; };

class Lader
{
public:
	explicit Lader (Weg &r) : m_r (r), m_Leser (false) {}

	// Nach dem Neustart mit BOOT unten, bei 115200 Baud
	bool Verbinde (void)
	{
		uint8_t d[36];
		memset (d, 0x55, sizeof d);
		d[0] = d[1] = 7, d[2] = 0x12, d[3] = 0x20;
		for (unsigned i = 0; i < 10; i++)
		{
			if (!Befehl (0x08, d, sizeof d, 0, 200)) continue;
			for (uint8_t t[64]; m_r.Pause (30), m_r.Lies (t, sizeof t);) {}	// er antwortet achtmal
			m_Leser.leere ();
			return true;
		}
		return false;
	}
	unsigned Chip (void) { return Befehl (0x14, 0, 0, 0, 500) && m_nAus >= 16 ? U32 (m_Aus + 12) : 0; }	// 0 = weiß nicht
	bool Schneller (unsigned nBaud)
	{
		uint8_t d[8];
		U32 (d, nBaud), U32 (d + 4, 0);
		if (!Befehl (0x0F, d, 8, 0, 500)) return false;
		m_r.Tempo (nBaud);
		m_r.Pause (50);
		return true;
	}
	bool Flash (uint32_t nBytes)	// anschließen und seine Größe nennen
	{
		uint8_t d[24] = {};
		if (!Befehl (0x0D, d, 8, 0, 3000)) return false;
		U32 (d + 4, nBytes), U32 (d + 8, 65536), U32 (d + 12, 4096), U32 (d + 16, 256), U32 (d + 20, 0xFFFF);
		return Befehl (0x0B, d, 24, 0, 3000);
	}
	// Schreibt [nAb, nEnde) und vergleicht danach die Prüfsumme, die der Chip über seinen Flash rechnet
	bool Schreibe (Quelle &q, uint32_t nAb, uint32_t nEnde, uint32_t nVor, uint32_t nGesamt)
	{
		const uint32_t n = nEnde - nAb, nBloecke = (n + BLOCK - 1) / BLOCK;
		uint8_t d[20];
		U32 (d, n), U32 (d + 4, nBloecke), U32 (d + 8, BLOCK), U32 (d + 12, nAb), U32 (d + 16, 0);
		if (!Befehl (0x02, d, 20, 0, 60000)) return false;	// löscht zuerst
		Md5 S;
		static uint8_t b[16 + BLOCK];
		for (uint32_t i = 0; i < nBloecke; i++)
		{
			const uint32_t l = n - i * BLOCK < BLOCK ? n - i * BLOCK : (uint32_t) BLOCK;
			memset (b + 16, 0xFF, BLOCK);
			if (!q.Lies (nAb + i * BLOCK, b + 16, l)) return false;
			S.Dazu (b + 16, l);
			U32 (b, BLOCK), U32 (b + 4, i), U32 (b + 8, 0), U32 (b + 12, 0);
			uint8_t x = 0xEF;
			for (unsigned k = 0; k < BLOCK; k++) x ^= b[16 + k];
			// Nicht wiederholen: Kam nur die Antwort nicht an, stünde der Block sonst doppelt. Dann lieber alles von vorn
			if (!Befehl (0x03, b, sizeof b, x, 5000)) return false;
			q.Fortschritt ((unsigned) ((uint64_t) (nVor + (i + 1) * BLOCK) * 100 / (nGesamt + BLOCK)));
		}
		uint8_t s[16];
		S.Ende (s);
		U32 (d, nAb), U32 (d + 4, n), U32 (d + 8, 0), U32 (d + 12, 0);
		if (!Befehl (0x13, d, 16, 0, 30000) || m_nAus < 32) return false;
		for (unsigned i = 0; i < 32; i++) if ((m_Aus[i] | 0x20) != ("0123456789abcdef"[s[i / 2] >> (i % 2 ? 0 : 4) & 15] | 0x20)) return false;
		return true;
	}

private:
	enum { BLOCK = 1024 };
	static void U32 (uint8_t *p, uint32_t v) { for (int i = 0; i < 4; i++) p[i] = (uint8_t) (v >> 8 * i); }
	static uint32_t U32 (const uint8_t *p) { return p[0] | p[1] << 8 | p[2] << 16 | (uint32_t) p[3] << 24; }
	bool Befehl (uint8_t nWas, const uint8_t *p, unsigned n, uint32_t nSumme, unsigned nFrist)
	{
		static uint8_t a[8 + 16 + BLOCK], z[2 * sizeof a + 2];
		a[0] = 0, a[1] = nWas, a[2] = (uint8_t) n, a[3] = (uint8_t) (n >> 8);
		U32 (a + 4, nSumme);
		if (n) memcpy (a + 8, p, n);
		m_r.Schreibe (z, tafflyn::kabel::rahme (z, a, 8 + n, false));
		for (const uint32_t nAb = m_r.Ms (); m_r.Ms () - nAb < nFrist;)
		{
			uint8_t e[64];
			const unsigned k = m_r.Lies (e, sizeof e);
			bool bGut = false, bDa = false;
			for (unsigned i = 0; i < k; i++)
			{
				if (!m_Leser.nimm (e[i]) || bDa) continue;
				const uint8_t *q = m_Leser.daten ();
				const unsigned l = m_Leser.n () >= 12 ? q[2] | q[3] << 8 : 0;
				if (l < 4 || q[0] != 1 || q[1] != nWas || m_Leser.n () < 8 + l) continue;
				m_nAus = l - 4 < sizeof m_Aus ? l - 4 : sizeof m_Aus;	// die letzten vier Byte sagen, ob es ging
				memcpy (m_Aus, q + 8, m_nAus);
				bDa = true, bGut = !q[8 + l - 4];
			}
			if (bDa) return bGut;
			if (!k) m_r.Pause (1);
		}
		return false;
	}
	Weg &m_r;
	tafflyn::kabel::Leser m_Leser;
	uint8_t m_Aus[64];
	unsigned m_nAus = 0;
};

// Alles, was die Funkbrücke zum Laufen braucht. Dazwischen bleibt stehen, was sie sich gemerkt hat: WLAN, Kopplung, bekannte Tafflyns (nvs ab 0x9000)
// und die Einstellung des Funks. Leer ist danach nur, welcher Programmplatz gilt: dann startet der erste (firmware/basis/partitions.csv)
inline unsigned Teile (uint32_t nBild, Teil *t) { t[0] = {0, 0x9000}, t[1] = {0xF000, 0x11000}, t[2] = {0x20000, nBild}; return 3; }
enum Ergebnis { Gut, KeinLader, FalscherChip, Schreibfehler };
inline Ergebnis Retten (Weg &r, Quelle &q, uint32_t nBild, unsigned nBaud)
{
	Lader L (r);
	if (!L.Verbinde ()) return KeinLader;
	if (L.Chip () != ChipC6) return FalscherChip;
	if ((nBaud > 115200 && !L.Schneller (nBaud)) || !L.Flash (16 << 20)) return Schreibfehler;
	Teil t[3];
	uint32_t nVor = 0, nGesamt = 0;
	const unsigned n = Teile (nBild, t);
	for (unsigned i = 0; i < n; i++) nGesamt += t[i].nEnde - t[i].nAb;
	// Das Programm zuerst, der Startteil zuletzt: Reißt es ab, startet nichts Halbes
	for (unsigned i = n; i--;) { if (!L.Schreibe (q, t[i].nAb, t[i].nEnde, nVor, nGesamt)) return Schreibfehler; nVor += t[i].nEnde - t[i].nAb; }
	return Gut;
}
}
