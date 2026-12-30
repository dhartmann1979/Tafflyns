// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
// Aufbau: ESP-IDF, „ESP-NOW Frame Format“. Kategorie 127, Kennung 18:FE:34, vier zufällige Bytes, danach Elemente mit je bis zu 250 Bytes
#include "espnow.h"
#include <circle/util.h>

namespace espnow
{
static const u8 kOui[3] = {0x18, 0xFE, 0x34};

unsigned Baue (u8 *pZiel, const u8 *pVon, const u8 *pAn, const void *p, unsigned n)
{
	static u32 nZufall = 0x2545F491;
	if (!n || n > kNutzlast) return 0;
	u8 *z = pZiel;
	memset (z, 0, kKopf);
	z[0] = 0xD0;
	memcpy (z + 4, pAn, 6), memcpy (z + 10, pVon, 6), memset (z + 16, 0xFF, 6);
	z += kKopf;
	nZufall ^= nZufall << 13, nZufall ^= nZufall >> 17, nZufall ^= nZufall << 5;
	*z++ = 127, memcpy (z, kOui, 3), z += 3, memcpy (z, &nZufall, 4), z += 4;
	*z++ = 0xDD, *z++ = 5 + n, memcpy (z, kOui, 3), z += 3, *z++ = 4, *z++ = 1;
	memcpy (z, p, n);
	return z + n - pZiel;
}

unsigned Lies (const u8 *p, unsigned n, u8 *pZiel)
{
	if (n < kKopf + kDazu || (p[0] != 0xD0 && p[0] != 0xE0)) return 0;
	const u8 *q = p + kKopf, *pEnde = p + n;
	if (q[0] != 127 || memcmp (q + 1, kOui, 3)) return 0;
	unsigned nDa = 0;
	for (q += 8;; q += 2 + q[1])		// Fassung 2 teilt lange Pakete auf mehrere Elemente auf
	{
		if (pEnde - q < 7 || q[0] != 0xDD || q[1] < 5 || pEnde - q < 2 + q[1] || memcmp (q + 2, kOui, 3) || q[5] != 4) return 0;
		const unsigned nTeil = q[1] - 5;
		if (nDa + nTeil > kNutzlast) return 0;	// so lang sendet kein Tafflyn
		memcpy (pZiel + nDa, q + 7, nTeil), nDa += nTeil;
		if (!(q[6] & 0x10)) return nDa;
	}
}
}
