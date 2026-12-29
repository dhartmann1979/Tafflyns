// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
#include "packen.h"
#include <string.h>

namespace packen
{
static const uint16_t LB[] = {3, 4, 5, 6, 7, 8, 9, 10, 11, 13, 15, 17, 19, 23, 27, 31, 35, 43, 51, 59, 67, 83, 99, 115, 131, 163, 195, 227, 258};
static const uint8_t LX[] = {0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 2, 2, 2, 2, 3, 3, 3, 3, 4, 4, 4, 4, 5, 5, 5, 5, 0};
static const uint16_t DB[] = {1, 2, 3, 4, 5, 7, 9, 13, 17, 25, 33, 49, 65, 97, 129, 193, 257, 385, 513, 769, 1025, 1537, 2049, 3073, 4097, 6145, 8193, 12289, 16385, 24577};
static const uint8_t DX[] = {0, 0, 0, 0, 1, 1, 2, 2, 3, 3, 4, 4, 5, 5, 6, 6, 7, 7, 8, 8, 9, 9, 10, 10, 11, 11, 12, 12, 13, 13};

static uint32_t s_t[256];
uint32_t crc (const uint8_t *p, size_t n)
{
	uint32_t *t = s_t;
	if (!t[1]) for (unsigned i = 0; i < 256; i++) { uint32_t c = i; for (int k = 0; k < 8; k++) c = c & 1 ? c >> 1 ^ 0xEDB88320u : c >> 1; t[i] = c; }
	uint32_t c = ~0u;
	while (n--) c = c >> 8 ^ t[(c ^ *p++) & 255];
	return ~c;
}
uint32_t crcDahinter (uint32_t a, uint32_t b, size_t n)
{
	crc (nullptr, 0);
	while (n--) a = a >> 8 ^ s_t[a & 255];
	return a ^ b;
}
size_t platz (size_t n) { return n + n / 8 + 64; }

namespace
{
const uint8_t R[19] = {16, 17, 18, 0, 8, 7, 9, 6, 10, 5, 11, 4, 12, 3, 13, 2, 14, 1, 15};	// Reihenfolge laut RFC 1951
struct Raus
{
	enum { Stueck = 16384 };
	TRaus *f; void *q; uint8_t *z; size_t n; uint32_t b; unsigned k; bool gut;
	void leeren (void) { if (n && gut) gut = f (q, z, n); n = 0; }
	void byte (uint8_t c) { z[n++] = c; if (n == Stueck) leeren (); }
	void bits (uint32_t v, unsigned l) { b |= v << k; for (k += l; k >= 8; k -= 8, b >>= 8) byte ((uint8_t) b); }
	void vier (uint32_t v) { for (int i = 0; i < 4; i++) byte ((uint8_t) (v >> 8 * i)); }
};
struct Codes
{
	uint16_t c[288]; uint8_t l[288];
	void setze (unsigned n)						// aus den Längen die Codes. Sie stehen verkehrt herum im Strom
	{
		unsigned z[16] = {}, w[16] = {};
		for (unsigned i = 0; i < n; i++) z[l[i]]++;
		z[0] = 0;
		for (unsigned i = 1; i < 16; i++) w[i] = (w[i - 1] + z[i - 1]) << 1;
		for (unsigned i = 0; i < n; i++) { unsigned v = l[i] ? w[l[i]]++ : 0, r = 0; for (unsigned k = 0; k < l[i]; k++) r = r << 1 | (v >> k & 1); c[i] = (uint16_t) r; }
	}
	void baue (const uint32_t *haeufig, unsigned n, unsigned lang)	// Huffman, kein Code länger als lang
	{
		static struct { uint32_t h; uint16_t s; } o[288];
		static uint32_t w[576];
		static uint16_t v[576];
		unsigned m = 0, z[64] = {};
		memset (l, 0, sizeof l);
		for (unsigned i = 0; i < n; i++) if (haeufig[i])
		{
			unsigned j = m++;
			for (; j && o[j - 1].h > haeufig[i]; j--) o[j] = o[j - 1];
			o[j] = {haeufig[i], (uint16_t) i};
		}
		for (unsigned i = 0; m < 2; i++) if (!haeufig[i]) o[m] = o[0], o[0] = {0, (uint16_t) i}, m++;	// zwei braucht es immer
		unsigned blatt = 0, ast = m, ende = m;
		for (unsigned i = 0; i < m; i++) w[i] = o[i].h;
		for (; ende < 2 * m - 1; ende++)
		{
			uint32_t h = 0;
			for (int k = 0; k < 2; k++) { const unsigned i = blatt < m && (ast >= ende || w[blatt] <= w[ast]) ? blatt++ : ast++; h += w[i], v[i] = (uint16_t) ende; }
			w[ende] = h;
		}
		w[ende - 1] = 0;					// ab hier: Tiefe
		for (unsigned i = ende - 1; i-- > 0;) { w[i] = w[v[i]] + 1; if (i < m) z[w[i] < 63 ? w[i] : 63]++; }
		for (unsigned i = lang + 1; i < 64; i++) z[lang] += z[i];
		uint32_t voll = 0;
		for (unsigned i = 1; i <= lang; i++) voll += (uint32_t) z[i] << (lang - i);
		for (; voll > 1u << lang; voll--) { z[lang]--; for (unsigned i = lang - 1; i; i--) if (z[i]) { z[i]--, z[i + 1] += 2; break; } }
		for (unsigned i = 1, k = m; i <= lang; i++) for (unsigned j = z[i]; j; j--) l[o[--k].s] = (uint8_t) i;
		setze (n);
	}
};
unsigned laenge (unsigned l) { unsigned a = 28; while (LB[a] > l) a--; return a; }
unsigned weite (unsigned d) { unsigned b = 29; while (DB[b] > d) b--; return b; }

struct Packer
{
	enum { Marken = 16384 };
	Raus r;
	Codes L, D, K;
	uint32_t t[Marken], hl[286], hd[30];				// Marke: Zeichen, oder Länge und Abstand mit oberstem Bit
	unsigned m;
	void zeichen (uint8_t c) { t[m++] = c, hl[c]++; }
	void stelle (unsigned l, unsigned d) { t[m++] = 1u << 31 | l << 16 | (d - 1), hl[257 + laenge (l)]++, hd[weite (d)]++; }
	void block (bool ende)
	{
		static uint8_t a[316], x[316], w[316];			// Längen beider Bäume, zusammengefasst
		unsigned nl = 286, nd = 30, na = 0, nx = 0, nk = 19;
		uint32_t hk[19] = {}, fest = 0, eigen = 14;
		hl[256] = 1;
		L.baue (hl, 286, 15), D.baue (hd, 30, 15);
		while (nl > 257 && !L.l[nl - 1]) nl--;
		while (nd > 1 && !D.l[nd - 1]) nd--;
		for (unsigned i = 0; i < nl; i++) a[na++] = L.l[i];
		for (unsigned i = 0; i < nd; i++) a[na++] = D.l[i];
		for (unsigned i = 0; i < na;)
		{
			unsigned g = 1;
			while (i + g < na && a[i + g] == a[i] && g < (a[i] ? 7u : 138u)) g++;
			if (!a[i] && g >= 3) x[nx] = g < 11 ? 17 : 18, w[nx++] = (uint8_t) (g < 11 ? g - 3 : g - 11);
			else if (a[i] && g >= 4) x[nx++] = a[i], x[nx] = 16, w[nx++] = (uint8_t) (g - 4);
			else g = 1, x[nx++] = a[i];
			i += g;
		}
		for (unsigned i = 0; i < nx; i++) hk[x[i]]++;
		K.baue (hk, 19, 7);
		while (nk > 4 && !K.l[R[nk - 1]]) nk--;
		eigen += 3 * nk + 2 * hk[16] + 3 * hk[17] + 7 * hk[18];
		for (unsigned i = 0; i < 19; i++) eigen += hk[i] * K.l[i];
		for (unsigned i = 0; i < 286; i++) eigen += hl[i] * L.l[i], fest += hl[i] * (i < 144 ? 8 : i < 256 ? 9 : i < 280 ? 7 : 8);
		for (unsigned i = 0; i < 30; i++) eigen += hd[i] * D.l[i], fest += hd[i] * 5;
		r.bits (ende, 1);
		if (fest <= eigen)
		{
			r.bits (1, 2);
			memset (L.l, 8, 144), memset (L.l + 144, 9, 112), memset (L.l + 256, 7, 24), memset (L.l + 280, 8, 8), memset (D.l, 5, 30);
			L.setze (288), D.setze (30);
		}
		else
		{
			r.bits (2, 2), r.bits (nl - 257, 5), r.bits (nd - 1, 5), r.bits (nk - 4, 4);
			for (unsigned i = 0; i < nk; i++) r.bits (K.l[R[i]], 3);
			for (unsigned i = 0; i < nx; i++) { r.bits (K.c[x[i]], K.l[x[i]]); if (x[i] > 15) r.bits (w[i], x[i] == 16 ? 2 : x[i] == 17 ? 3 : 7); }
		}
		for (unsigned i = 0; i < m && r.gut; i++)
		{
			if (!(t[i] >> 31)) { r.bits (L.c[t[i]], L.l[t[i]]); continue; }
			const unsigned l = t[i] >> 16 & 511, d = (t[i] & 65535) + 1, g = laenge (l), h = weite (d);
			r.bits (L.c[257 + g], L.l[257 + g]), r.bits (l - LB[g], LX[g]);
			r.bits (D.c[h], D.l[h]), r.bits (d - DB[h], DX[h]);
		}
		r.bits (L.c[256], L.l[256]);
		m = 0;
		memset (hl, 0, sizeof hl), memset (hd, 0, sizeof hd);
	}
};
}
bool gz (const uint8_t *p, size_t n, TRaus *f, void *q)
{
	static const uint8_t KOPF[10] = {0x1F, 0x8B, 8, 0, 0, 0, 0, 0, 0, 0xFF};
	Packer *k = new Packer;
	int32_t *kopf = new int32_t[32768], *vor = new int32_t[32768];
	k->r = {f, q, new uint8_t[Raus::Stueck], 0, 0, 0, true}, k->m = 0;
	Raus &r = k->r;
	memset (k->hl, 0, sizeof k->hl), memset (k->hd, 0, sizeof k->hd);
	for (uint8_t c : KOPF) r.byte (c);
	for (unsigned i = 0; i < 32768; i++) kopf[i] = vor[i] = -1;
	const auto hash = [&] (size_t i) { return ((uint32_t) p[i] << 10 ^ (uint32_t) p[i+1] << 5 ^ p[i+2]) & 32767; };
	const auto merke = [&] (size_t i) { if (i + 3 > n) return; const uint32_t h = hash (i); vor[i & 32767] = kopf[h], kopf[h] = (int32_t) i; };
	for (size_t i = 0; i < n && r.gut;)
	{
		size_t l = 0, d = 0;
		if (i + 3 <= n)
		{
			const size_t hoechstens = n - i < 258 ? n - i : 258;
			int32_t s = kopf[hash (i)];
			for (int versuche = 48; s >= 0 && i - (size_t) s <= 32768 && versuche; versuche--)
			{
				if (p[s + l] == p[i + l] && p[s] == p[i])	// nur wer länger wäre, wird ganz verglichen
				{
					size_t m = 1;
					while (m < hoechstens && p[s + m] == p[i + m]) m++;
					if (m > l) { l = m, d = i - (size_t) s; if (l == hoechstens) break; }
				}
				const int32_t w = vor[s & 32767];
				if (w >= s) break;
				s = w;
			}
		}
		if (l < 3) k->zeichen (p[i]), merke (i++);
		else for (k->stelle ((unsigned) l, (unsigned) d); l--;) merke (i++);
		if (k->m == Packer::Marken) k->block (false);
	}
	k->block (true);
	if (r.k) r.bits (0, 8 - r.k);
	r.vier (crc (p, n)), r.vier ((uint32_t) n);
	r.leeren ();
	const bool gut = r.gut;
	delete [] r.z;
	delete [] kopf;
	delete [] vor;
	delete k;
	return gut;
}
size_t gz (const uint8_t *p, size_t n, uint8_t *z, size_t max)
{
	struct Ziel { uint8_t *z; size_t max, n; } Z = {z, max, 0};
	return gz (p, n, [] (void *q, const uint8_t *s, size_t l) { Ziel &z = *(Ziel *) q; if (l > z.max - z.n) return false; memcpy (z.z + z.n, s, l), z.n += l; return true; }, &Z) ? Z.n : 0;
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
	size_t i = 10;
	const uint8_t f = p[3];
	if (f & 4) i += 2 + (p[10] | (size_t) p[11] << 8);
	for (int w = 0; w < 2; w++) if (f & (w ? 16 : 8)) { while (i < n && p[i]) i++; i++; }
	if (f & 2) i += 2;
	if (i >= n - 8 || !strom (p + i, n - 8 - i, z, nZiel)) return false;
	return crc (z, nZiel) == ((uint32_t) p[n-8] | (uint32_t) p[n-7] << 8 | (uint32_t) p[n-6] << 16 | (uint32_t) p[n-5] << 24);
}
bool strom (const uint8_t *p, size_t n, uint8_t *z, size_t nZiel)
{
	size_t o = 0;
	Rein r = {p, n, 0, 0, 0, true};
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
	return r.gut && o == nZiel;
}
}
