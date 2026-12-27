// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
#include "packen.h"
#include <string.h>

namespace packen
{
static const uint16_t LB[] = {3, 4, 5, 6, 7, 8, 9, 10, 11, 13, 15, 17, 19, 23, 27, 31, 35, 43, 51, 59, 67, 83, 99, 115, 131, 163, 195, 227, 258};
static const uint8_t LX[] = {0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 2, 2, 2, 2, 3, 3, 3, 3, 4, 4, 4, 4, 5, 5, 5, 5, 0};
static const uint16_t DB[] = {1, 2, 3, 4, 5, 7, 9, 13, 17, 25, 33, 49, 65, 97, 129, 193, 257, 385, 513, 769, 1025, 1537, 2049, 3073, 4097, 6145, 8193, 12289, 16385, 24577};
static const uint8_t DX[] = {0, 0, 0, 0, 1, 1, 2, 2, 3, 3, 4, 4, 5, 5, 6, 6, 7, 7, 8, 8, 9, 9, 10, 10, 11, 11, 12, 12, 13, 13};

uint32_t crc (const uint8_t *p, size_t n)
{
	static uint32_t t[256];
	if (!t[1]) for (unsigned i = 0; i < 256; i++) { uint32_t c = i; for (int k = 0; k < 8; k++) c = c & 1 ? c >> 1 ^ 0xEDB88320u : c >> 1; t[i] = c; }
	uint32_t c = ~0u;
	while (n--) c = c >> 8 ^ t[(c ^ *p++) & 255];
	return ~c;
}
size_t platz (size_t n) { return n + n / 8 + 64; }

namespace
{
struct Raus
{
	uint8_t *z; size_t max, n; uint32_t b; unsigned k; bool gut;
	void byte (uint8_t c) { if (n < max) z[n++] = c; else gut = false; }
	void bits (uint32_t v, unsigned l) { b |= v << k; for (k += l; k >= 8; k -= 8, b >>= 8) byte ((uint8_t) b); }
	void huff (uint32_t v, unsigned l) { uint32_t r = 0; for (unsigned i = 0; i < l; i++) r = r << 1 | (v >> i & 1); bits (r, l); }	// Codes stehen verkehrt herum
	void zeichen (unsigned s) { if (s < 144) huff (0x30 + s, 8); else if (s < 256) huff (0x190 + s - 144, 9); else if (s < 280) huff (s - 256, 7); else huff (0xC0 + s - 280, 8); }
	void vier (uint32_t v) { for (int i = 0; i < 4; i++) byte ((uint8_t) (v >> 8 * i)); }
};
}
size_t gz (const uint8_t *p, size_t n, uint8_t *z, size_t max)
{
	static const uint8_t K[10] = {0x1F, 0x8B, 8, 0, 0, 0, 0, 0, 0, 0xFF};
	Raus r = {z, max, 0, 0, 0, true};
	for (uint8_t c : K) r.byte (c);
	int32_t *kopf = new int32_t[32768], *vor = new int32_t[32768];
	for (unsigned i = 0; i < 32768; i++) kopf[i] = vor[i] = -1;
	const auto merke = [&] (size_t i) { if (i + 3 > n) return; const uint32_t h = ((uint32_t) p[i] << 10 ^ (uint32_t) p[i+1] << 5 ^ p[i+2]) & 32767; vor[i & 32767] = kopf[h], kopf[h] = (int32_t) i; };
	r.bits (1, 1), r.bits (1, 2);				// ein Block mit festen Codes
	for (size_t i = 0; i < n && r.gut;)
	{
		size_t l = 0, d = 0;
		if (i + 3 <= n)
		{
			const size_t hoechstens = n - i < 258 ? n - i : 258;
			int32_t k = kopf[((uint32_t) p[i] << 10 ^ (uint32_t) p[i+1] << 5 ^ p[i+2]) & 32767];
			for (int versuche = 48; k >= 0 && i - (size_t) k <= 32768 && versuche; versuche--)
			{
				size_t m = 0;
				while (m < hoechstens && p[k + m] == p[i + m]) m++;
				if (m > l) { l = m, d = i - (size_t) k; if (l == hoechstens) break; }
				const int32_t w = vor[k & 32767];
				if (w >= k) break;
				k = w;
			}
		}
		if (l < 3) { r.zeichen (p[i]); merke (i++); continue; }
		unsigned a = 28, b = 29;
		while (LB[a] > l) a--;
		while (DB[b] > d) b--;
		r.zeichen (257 + a), r.bits ((uint32_t) (l - LB[a]), LX[a]);
		r.huff (b, 5), r.bits ((uint32_t) (d - DB[b]), DX[b]);
		while (l--) merke (i++);
	}
	r.zeichen (256);
	if (r.k) r.bits (0, 8 - r.k);
	delete [] kopf;
	delete [] vor;
	r.vier (crc (p, n)), r.vier ((uint32_t) n);
	return r.gut ? r.n : 0;
}

size_t groesse (const uint8_t *p, size_t n)
{
	if (n < 18 || p[0] != 0x1F || p[1] != 0x8B || p[2] != 8) return 0;
	return (size_t) p[n-4] | (size_t) p[n-3] << 8 | (size_t) p[n-2] << 16 | (size_t) p[n-1] << 24;
}
namespace
{
struct Baum { uint16_t zahl[16], sym[288]; };
struct Rein
{
	const uint8_t *p; size_t n, i; uint32_t b; unsigned k; bool gut;
	unsigned bits (unsigned l) { while (k < l) { if (i >= n) { gut = false; return 0; } b |= (uint32_t) p[i++] << k, k += 8; } const unsigned v = b & ((1u << l) - 1); b >>= l, k -= l; return v; }
	unsigned sym (const Baum &t) { int c = 0, e = 0, x = 0; for (int l = 1; l < 16; l++) { c |= (int) bits (1); if (!gut) return 0; const int z = t.zahl[l]; if (c - z < e) return t.sym[x + (c - e)]; x += z, e = (e + z) << 1, c <<= 1; } gut = false; return 0; }
};
void baue (Baum &t, const uint8_t *l, unsigned n)
{
	uint16_t o[16];
	memset (&t, 0, sizeof t);
	for (unsigned i = 0; i < n; i++) t.zahl[l[i]]++;
	t.zahl[0] = 0, o[1] = 0;
	for (int i = 1; i < 15; i++) o[i + 1] = o[i] + t.zahl[i];
	for (unsigned i = 0; i < n; i++) if (l[i]) t.sym[o[l[i]]++] = (uint16_t) i;
}
}
bool aus (const uint8_t *p, size_t n, uint8_t *z, size_t nZiel)
{
	if (groesse (p, n) != nZiel) return false;
	size_t i = 10, o = 0;
	const uint8_t f = p[3];
	if (f & 4) i += 2 + (p[10] | (size_t) p[11] << 8);
	for (int w = 0; w < 2; w++) if (f & (w ? 16 : 8)) { while (i < n && p[i]) i++; i++; }
	if (f & 2) i += 2;
	if (i >= n) return false;
	Rein r = {p, n - 8, i, 0, 0, true};
	static Baum L, D;
	for (bool ende = false; !ende && r.gut;)
	{
		ende = r.bits (1);
		const unsigned art = r.bits (2);
		uint8_t l[320] = {};
		if (art == 0)
		{
			r.b = 0, r.k = 0;
			if (r.i + 4 > r.n) return false;
			const unsigned m = p[r.i] | (unsigned) p[r.i+1] << 8;
			r.i += 4;
			if (r.i + m > r.n || o + m > nZiel) return false;
			memcpy (z + o, p + r.i, m), o += m, r.i += m;
			continue;
		}
		if (art == 1) { memset (l, 8, 144), memset (l + 144, 9, 112), memset (l + 256, 7, 24), memset (l + 280, 8, 8); baue (L, l, 288); memset (l, 5, 30); baue (D, l, 30); }
		else if (art == 2)
		{
			static const uint8_t R[19] = {16, 17, 18, 0, 8, 7, 9, 6, 10, 5, 11, 4, 12, 3, 13, 2, 14, 1, 15};
			const unsigned a = r.bits (5) + 257, b = r.bits (5) + 1, c = r.bits (4) + 4;
			for (unsigned k = 0; k < c; k++) l[R[k]] = (uint8_t) r.bits (3);
			baue (L, l, 19);
			memset (l, 0, sizeof l);
			for (unsigned k = 0; k < a + b && r.gut;)
			{
				const unsigned s = r.sym (L);
				if (s < 16) { l[k++] = (uint8_t) s; continue; }
				if (s == 16 && !k) return false;
				const uint8_t v = s == 16 ? l[k-1] : 0;
				unsigned m = s == 16 ? 3 + r.bits (2) : s == 17 ? 3 + r.bits (3) : 11 + r.bits (7);
				if (k + m > a + b) return false;
				while (m--) l[k++] = v;
			}
			if (a > 286 || b > 30) return false;
			uint8_t d[32];
			memcpy (d, l + a, b);
			baue (L, l, a), baue (D, d, b);
		}
		else return false;
		while (r.gut)
		{
			unsigned s = r.sym (L);
			if (!r.gut || s == 256) break;
			if (s < 256) { if (o >= nZiel) return false; z[o++] = (uint8_t) s; continue; }
			if ((s -= 257) > 28) return false;
			unsigned m = LB[s] + r.bits (LX[s]);
			const unsigned t = r.sym (D);
			if (t > 29) return false;
			const size_t d = DB[t] + r.bits (DX[t]);
			if (d > o || o + m > nZiel) return false;
			while (m--) z[o] = z[o - d], o++;
		}
	}
	return r.gut && o == nZiel && crc (z, o) == ((uint32_t) p[n-8] | (uint32_t) p[n-7] << 8 | (uint32_t) p[n-6] << 16 | (uint32_t) p[n-5] << 24);
}
}
