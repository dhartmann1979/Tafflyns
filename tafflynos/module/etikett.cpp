// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
#include "etikett.h"

#include <stdlib.h>
#include <string.h>

namespace {
uint32_t gross(const uint8_t* p, int n) { uint32_t v = 0; while (n--) v = v << 8 | *p++; return v; }
uint32_t klein(const uint8_t* p) { return p[0] | p[1] << 8 | p[2] << 16 | static_cast<uint32_t>(p[3]) << 24; }
uint32_t sieben(const uint8_t* p) { return (p[0] & 127u) << 21 | (p[1] & 127u) << 14 | (p[2] & 127u) << 7 | (p[3] & 127u); }

struct Ziel {  // hängt Zeichen als UTF-8 an, kürzt sauber
  char* z; size_t max, n = 0;
  void u(uint32_t c) {
    if (c < 32 || c == 127 || (c >= 0xD800 && c < 0xE000) || c > 0x10FFFF) return;
    char b[4];
    const int l = c < 0x80 ? 1 : c < 0x800 ? 2 : c < 0x10000 ? 3 : 4;
    if (n + static_cast<size_t>(l) >= max) { max = 0; return; }
    if (l == 1) b[0] = static_cast<char>(c);
    else { for (int i = l - 1; i; --i) b[i] = static_cast<char>(0x80 | (c & 63)), c >>= 6; b[0] = static_cast<char>((l == 2 ? 0xC0 : l == 3 ? 0xE0 : 0xF0) | c); }
    memcpy(z + n, b, static_cast<size_t>(l)), n += static_cast<size_t>(l), z[n] = 0;
  }
};
void utf8(const uint8_t* p, size_t n, char* z, size_t max) {
  Ziel a{z, max};
  *z = 0;
  for (size_t i = 0; i < n && p[i];) {
    const int l = p[i] < 0x80 ? 1 : p[i] >> 5 == 6 ? 2 : p[i] >> 4 == 14 ? 3 : p[i] >> 3 == 30 ? 4 : 0;
    if (!l || i + static_cast<size_t>(l) > n) { ++i; continue; }
    uint32_t c = l == 1 ? p[i] : p[i] & (0x7F >> l);
    bool gut = true;
    for (int k = 1; k < l; ++k) gut &= p[i + static_cast<size_t>(k)] >> 6 == 2, c = c << 6 | (p[i + static_cast<size_t>(k)] & 63);
    if (!gut) { ++i; continue; }
    a.u(c), i += static_cast<size_t>(l);
  }
}
void id3Text(const uint8_t* p, size_t n, char* z, size_t max) {
  if (n < 2) return;
  const uint8_t art = *p++;
  --n;
  Ziel a{z, max};
  *z = 0;
  if (art == 3) return utf8(p, n, z, max);
  if (art == 1 || art == 2) {
    bool le = false;
    if (n >= 2 && ((p[0] == 0xFF && p[1] == 0xFE) || (p[0] == 0xFE && p[1] == 0xFF))) le = p[0] == 0xFF, p += 2, n -= 2;
    for (size_t i = 0; i + 1 < n; i += 2) {
      uint32_t c = le ? p[i] | p[i + 1] << 8 : p[i] << 8 | p[i + 1];
      if (!c) break;
      if (c >= 0xD800 && c < 0xDC00 && i + 3 < n) { const uint32_t d = le ? p[i + 2] | p[i + 3] << 8 : p[i + 2] << 8 | p[i + 3]; if (d >= 0xDC00 && d < 0xE000) c = 0x10000 + ((c - 0xD800) << 10) + (d - 0xDC00), i += 2; }
      a.u(c);
    }
  } else for (size_t i = 0; i < n && p[i]; ++i) a.u(p[i]);
}
void bild(Quelle& q, Etikett* e, uint32_t ab, uint32_t n) {
  uint8_t k[4];
  if (n < 100 || n > 8000000 || ab > q.groesse || n > q.groesse - ab || q.lies(ab, k, 4) != 4) return;
  const bool jpg = k[0] == 0xFF && k[1] == 0xD8, png = !memcmp(k, "\x89PNG", 4);
  if (jpg || png) e->bildAb = ab, e->bildLen = n, e->png = png;
}

void mp3(Quelle& q, Etikett* e) {
  uint8_t k[10];
  if (q.lies(0, k, 10) != 10 || memcmp(k, "ID3", 3) || k[3] < 2 || k[3] > 4) return;
  const bool alt = k[3] == 2, zerlegt = k[5] & 0x80;
  const uint32_t ende = 10 + sieben(k + 6);
  uint32_t o = 10;
  if (k[5] & 0x40 && !alt) { if (q.lies(o, k, 4) != 4) return; const uint32_t x = k[3] == 4 ? sieben(k) : gross(k, 4) + 4; if (x > ende) return; o += x; }
  const uint32_t kopf = alt ? 6 : 10;
  uint8_t version = 0;
  q.lies(3, &version, 1);
  for (int mal = 0; mal < 200 && o + kopf < ende; ++mal) {
    if (q.lies(o, k, kopf) != kopf || !k[0]) break;
    const uint32_t n = alt ? gross(k + 3, 3) : version == 4 ? sieben(k + 4) : gross(k + 4, 4);
    if (!n || n > ende - o - kopf) break;
    const uint32_t d = o + kopf;
    const auto ist = [&](const char* neu, const char* a2) { return alt ? !memcmp(k, a2, 3) : !memcmp(k, neu, 4); };
    uint8_t t[400];
    char* z = ist("TIT2", "TT2") ? e->titel : ist("TPE1", "TP1") ? e->kuenstler : ist("TALB", "TAL") ? e->album : nullptr;
    if (z) id3Text(t, q.lies(d, t, n < sizeof t ? n : sizeof t), z, z == e->titel ? sizeof e->titel : sizeof e->album);
    else if (ist("TRCK", "TRK")) { char w[12] = ""; id3Text(t, q.lies(d, t, n < sizeof t ? n : sizeof t), w, sizeof w); e->nr = atoi(w); }
    else if (ist("TLEN", "TLE")) { char w[12] = ""; id3Text(t, q.lies(d, t, n < sizeof t ? n : sizeof t), w, sizeof w); e->dauer = atoi(w) / 1000; }
    else if (ist("APIC", "PIC") && !e->bildLen && !zerlegt) {
      const size_t m = q.lies(d, t, n < sizeof t ? n : sizeof t);
      size_t i = 1;
      if (alt) i += 3; else { while (i < m && t[i]) ++i; ++i; }
      ++i;  // Art des Bildes
      const bool breit = m && (t[0] == 1 || t[0] == 2);
      if (breit) { while (i + 1 < m && (t[i] || t[i + 1])) i += 2; i += 2; } else { while (i < m && t[i]) ++i; ++i; }
      if (i < m) bild(q, e, d + static_cast<uint32_t>(i), n - static_cast<uint32_t>(i));
    }
    o = d + n;
  }
}

void flac(Quelle& q, Etikett* e) {
  uint8_t k[8];
  uint32_t o = 4;
  for (int mal = 0; mal < 60; ++mal) {
    if (q.lies(o, k, 4) != 4) return;
    const bool letzter = k[0] & 0x80;
    const int art = k[0] & 0x7F;
    const uint32_t n = gross(k + 1, 3), d = o + 4;
    if (d > q.groesse || n > q.groesse - d) return;
    if (!art && n >= 18) {
      uint8_t s[18];
      if (q.lies(d, s, 18) == 18) { const uint32_t hz = gross(s + 10, 3) >> 4; const uint32_t w = gross(s + 14, 4); if (hz && !(s[13] & 15)) e->dauer = static_cast<int>(w / hz); }
    } else if (art == 4) {
      uint32_t p = d;
      const uint32_t ende = d + n;
      if (q.lies(p, k, 4) != 4 || klein(k) > n || p + 8 + klein(k) > ende) return;
      p += 4 + klein(k);
      if (q.lies(p, k, 4) != 4) return;
      uint32_t zahl = klein(k);
      p += 4;
      for (; zahl && p + 4 <= ende; --zahl) {
        if (q.lies(p, k, 4) != 4) return;
        const uint32_t l = klein(k);
        p += 4;
        if (l > ende - p) return;
        uint8_t t[400];
        const size_t m = q.lies(p, t, l < sizeof t ? l : sizeof t);
        const auto hat = [&](const char* w) { const size_t a = strlen(w); if (m <= a) return false; for (size_t i = 0; i < a; ++i) if ((t[i] >= 'a' && t[i] <= 'z' ? t[i] - 32 : t[i]) != static_cast<uint8_t>(w[i])) return false; return true; };
        if (hat("TITLE=")) utf8(t + 6, m - 6, e->titel, sizeof e->titel);
        else if (hat("ARTIST=")) utf8(t + 7, m - 7, e->kuenstler, sizeof e->kuenstler);
        else if (hat("ALBUM=")) utf8(t + 6, m - 6, e->album, sizeof e->album);
        else if (hat("TRACKNUMBER=")) { char w[8]; utf8(t + 12, m - 12, w, sizeof w); e->nr = atoi(w); }
        p += l;
      }
    } else if (art == 6 && !e->bildLen && n > 32) {
      uint32_t p = d + 4;
      for (int i = 0; i < 2; ++i) { if (q.lies(p, k, 4) != 4) return; const uint32_t l = gross(k, 4); if (l > n) return; p += 4 + l; }
      p += 16;
      if (p + 4 < d + n && q.lies(p, k, 4) == 4 && gross(k, 4) <= d + n - p - 4) bild(q, e, p + 4, gross(k, 4));
    }
    if (letzter) return;
    o = d + n;
  }
}

void m4a(Quelle& q, Etikett* e, uint32_t o, uint32_t ende, int tiefe) {
  uint8_t k[16];
  for (int mal = 0; mal < 300 && o + 8 <= ende; ++mal) {
    if (q.lies(o, k, 8) != 8) return;
    const uint32_t n = gross(k, 4);
    if (n < 8 || n > ende - o) return;
    const uint32_t d = o + 8, m = n - 8;
    const auto ist = [&](const char* w) { return !memcmp(k + 4, w, 4); };
    if (tiefe < 6 && (ist("moov") || ist("udta") || ist("ilst"))) m4a(q, e, d, d + m, tiefe + 1);
    else if (tiefe < 6 && ist("meta") && m > 4) m4a(q, e, d + 4, d + m, tiefe + 1);
    else if (ist("mvhd") && m >= 20) { uint8_t s[20]; if (q.lies(d, s, 20) == 20 && !s[0] && gross(s + 12, 4)) e->dauer = static_cast<int>(gross(s + 16, 4) / gross(s + 12, 4)); }
    else if (m > 16 && (ist("\xA9nam") || ist("\xA9" "ART") || ist("\xA9" "alb") || ist("trkn") || ist("covr"))) {
      uint8_t s[16], t[400];
      if (q.lies(d, s, 16) == 16 && !memcmp(s + 4, "data", 4) && gross(s, 4) >= 16 && gross(s, 4) <= m) {
        const uint32_t l = gross(s, 4) - 16;
        if (ist("covr")) { if (!e->bildLen) bild(q, e, d + 16, l); }
        else {
          const size_t da = q.lies(d + 16, t, l < sizeof t ? l : sizeof t);
          if (ist("trkn")) { if (da >= 4) e->nr = static_cast<int>(gross(t + 2, 2)); }
          else { char* z = ist("\xA9nam") ? e->titel : ist("\xA9" "ART") ? e->kuenstler : e->album; utf8(t, da, z, z == e->titel ? sizeof e->titel : sizeof e->album); }
        }
      }
    }
    o += n;
  }
}

// Ein Rahmenkopf: 0 = keiner, sonst die Länge samt Kopf. Nur Layer 3, nur mit fester Rate
uint32_t rahmenkopf(const uint8_t* p, int* hz, int* kanaele, int* pro, uint32_t* mal) {
  static const uint16_t neu[15] = {0, 32, 40, 48, 56, 64, 80, 96, 112, 128, 160, 192, 224, 256, 320}, alt[15] = {0, 8, 16, 24, 32, 40, 48, 56, 64, 80, 96, 112, 128, 144, 160};
  static const uint16_t takt[3] = {44100, 48000, 32000};
  if (p[0] != 0xFF || (p[1] & 0xE6) != 0xE2) return 0;
  const int v = p[1] >> 3 & 3, r = p[2] >> 4, s = p[2] >> 2 & 3;
  if (v == 1 || !r || r == 15 || s == 3) return 0;
  *hz = takt[s] >> (v == 3 ? 0 : v == 2 ? 1 : 2), *kanaele = p[3] >> 6 == 3 ? 1 : 2, *pro = v == 3 ? 1152 : 576;
  *mal = static_cast<uint32_t>(v == 3 ? neu[r] : alt[r]) * 1000u * static_cast<uint32_t>(*pro / 8);  // geteilt durch hz: mittlere Länge
  return *mal / static_cast<uint32_t>(*hz) + (p[2] >> 1 & 1);
}
}  // namespace

bool mp3bau(Quelle& q, Mp3Bau* b) {
  static uint8_t p[4096];  // liest am Stück, dazwischen wartet nur die Quelle
  uint8_t k[200];
  uint32_t o = 0, ende = q.groesse, mal = 0, l = 0;
  *b = Mp3Bau();
  for (int i = 0; i < 4 && q.lies(o, k, 10) == 10 && !memcmp(k, "ID3", 3); ++i) o += 10 + sieben(k + 6) + (k[5] & 0x10 ? 10 : 0);
  if (ende > 128 && q.lies(ende - 128, k, 3) == 3 && !memcmp(k, "TAG", 3)) ende -= 128;
  for (const uint32_t grenze = o + 65536; !l && o + 8 < ende && o < grenze;) {
    const uint32_t n = static_cast<uint32_t>(q.lies(o, p, sizeof p));
    if (n < 8) return false;
    uint32_t i = 0;
    for (; i + 4 <= n; ++i) {
      int hz, ka, pro;
      uint32_t m2;
      const uint32_t w = rahmenkopf(p + i, &b->hz, &b->kanaele, &b->pro, &mal);
      if (!w) continue;
      uint8_t f[4];  // Erst wenn danach noch einer kommt, war es keiner aus Zufall. Eine andere Aufgabe kann p inzwischen neu gefüllt haben
      memcpy(k, p + i, 4);
      if (o + i + w + 4 > ende || q.lies(o + i + w, f, 4) != 4 || !rahmenkopf(f, &hz, &ka, &pro, &m2) || hz != b->hz) { if (q.lies(o, p, n) != n) return false; continue; }
      l = w;
      break;
    }
    o += i;
  }
  if (!l) return b->hz = 0, false;
  b->ab = o, b->bytes = ende - o;
  const uint32_t neben = 4 + (b->pro == 1152 ? b->kanaele == 2 ? 32u : 17u : b->kanaele == 2 ? 17u : 9u);
  uint32_t n = static_cast<uint32_t>(q.lies(o, k, sizeof k));
  if (n > neben + 8 && (!memcmp(k + neben, "Xing", 4) || !memcmp(k + neben, "Info", 4))) {
    const uint32_t art = gross(k + neben + 4, 4);
    uint32_t w = neben + 8;
    if (art & 1 && w + 4 <= n) b->rahmen = gross(k + w, 4), w += 4;
    if (art & 2) w += 4;
    if (art & 4 && w + 100 <= n) memcpy(b->stellen, k + w, 100), b->tabelle = true;
    b->ab += l, b->bytes -= l;
  } else if (n > 54 && !memcmp(k + 36, "VBRI", 4)) b->rahmen = gross(k + 50, 4), b->ab += l, b->bytes -= l;
  const uint32_t mittel = static_cast<uint32_t>(static_cast<uint64_t>(b->bytes) * static_cast<uint32_t>(b->hz) / mal);
  if (!b->rahmen || b->rahmen > b->bytes / 24) b->rahmen = mittel;
  return b->rahmen != 0;
}
uint32_t Mp3Bau::stelle(uint32_t nr) const {
  if (nr >= rahmen) return ab + bytes;
  if (!tabelle) return ab + static_cast<uint32_t>(static_cast<uint64_t>(bytes) * nr / rahmen);
  const uint32_t h = static_cast<uint32_t>(static_cast<uint64_t>(nr) * 25600 / rahmen), i = h >> 8;  // Hundertstel mit 8 Stellen dahinter
  const uint32_t a = stellen[i], e = i < 99 ? stellen[i + 1] : 256;
  return ab + static_cast<uint32_t>(static_cast<uint64_t>(bytes) * (a * 256 + (e > a ? e - a : 0) * (h & 255)) >> 16);
}

void etikett(Quelle& q, Etikett* e) {
  uint8_t k[12];
  if (q.lies(0, k, 12) != 12) return;
  if (!memcmp(k, "fLaC", 4)) flac(q, e);
  else if (!memcmp(k + 4, "ftyp", 4)) m4a(q, e, 0, q.groesse, 0);
  else {
    mp3(q, e);
    Mp3Bau b;
    if (mp3bau(q, &b)) e->dauer = b.dauer();  // genauer als TLEN, das oft fehlt oder nicht stimmt
  }
  if (e->nr < 0 || e->nr > 999) e->nr = 0;
  if (e->dauer < 0 || e->dauer > 86400) e->dauer = 0;
}
