// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
#include "filmbau.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

namespace {
uint32_t gross(const uint8_t* p, int n) { uint32_t v = 0; while (n--) v = v << 8 | *p++; return v; }
uint64_t acht(const uint8_t* p) { return static_cast<uint64_t>(gross(p, 4)) << 32 | gross(p + 4, 4); }
uint32_t klein(const uint8_t* p) { return p[0] | p[1] << 8 | p[2] << 16 | static_cast<uint32_t>(p[3]) << 24; }
char tief(char c) { return c >= 'A' && c <= 'Z' ? static_cast<char>(c + 32) : c; }
bool ziffer(char c) { return c >= '0' && c <= '9'; }
bool gleich(const char* a, const char* b) { for (; *a && *b; ++a, ++b) if (tief(*a) != tief(*b)) return false; return *a == *b; }
bool beginnt(const char* a, const char* b) { for (; *b; ++a, ++b) if (tief(*a) != *b) return false; return true; }  // b in Kleinbuchstaben
struct Halt { Filmrolle& q; Filmbau* b; int rest; };  // rest: so viele Stücke noch, dann ist die Datei nicht ernst gemeint

// ---------------------------------------------------------------- MP4 und MOV
struct Spur { char art[5] = "", dauer = 0; };
void avc(char* z, size_t max, const uint8_t* p) { snprintf(z, max, "avc1.%02X%02X%02X", p[0], p[1], p[2]); }
void hevc(char* z, size_t max, const uint8_t* p) {  // p: hvcC ab der Fassung
  uint32_t k = gross(p + 2, 4), u = 0;
  for (int i = 0; i < 32; ++i) u = u << 1 | (k >> i & 1);
  snprintf(z, max, "hvc1.%u.%X.%c%u", p[1] & 31u, static_cast<unsigned>(u), p[1] & 32 ? 'H' : 'L', p[12]);
}
void spur(Halt& h, uint64_t ab, uint64_t n, const char* art) {  // stsd
  uint8_t p[400];
  const size_t da = h.q.lies(ab, p, n < sizeof p ? static_cast<size_t>(n) : sizeof p);
  if (da < 8 + 36 || !gross(p + 4, 4)) return;
  const uint8_t* e = p + 8;
  const char* f = reinterpret_cast<const char*>(e + 4);
  const auto ist = [&](const char* w) { return !memcmp(f, w, 4); };
  if (!strcmp(art, "vide") && !h.b->bild[0] && da >= 8 + 86) {
    h.b->breite = static_cast<int>(gross(e + 32, 2)), h.b->hoehe = static_cast<int>(gross(e + 34, 2));
    const auto suche = [&](const char* w, size_t mind) -> const uint8_t* { for (size_t i = 8 + 86; i + 8 + mind <= da; ++i) if (!memcmp(p + i, w, 4)) return p + i + 4; return nullptr; };
    if (ist("avc1") || ist("avc3")) { if (const uint8_t* c = suche("avcC", 4)) avc(h.b->bild, sizeof h.b->bild, c + 1); else strcpy(h.b->bild, "avc1"); }
    else if (ist("hvc1") || ist("hev1") || ist("dvh1") || ist("dvhe")) { if (const uint8_t* c = suche("hvcC", 13)) hevc(h.b->bild, sizeof h.b->bild, c); else strcpy(h.b->bild, "hvc1"); }
    else if (ist("av01")) strcpy(h.b->bild, "av01.0.08M.08");
    else if (ist("vp09")) strcpy(h.b->bild, "vp09.00.40.08");
    else for (int i = 0; i < 4; ++i) h.b->bild[i] = f[i] > 32 && f[i] < 127 && f[i] != '"' && f[i] != '\\' ? f[i] : '_', h.b->bild[4] = 0;
  } else if (!strcmp(art, "soun")) {
    if (h.b->tonspuren++) return;
    h.b->kanaele = static_cast<int>(gross(e + 24, 2));
    if (ist("mp4a")) strcpy(h.b->ton, "mp4a.40.2");
    else for (int i = 0; i < 4; ++i) h.b->ton[i] = f[i] > 32 && f[i] < 127 && f[i] != '"' && f[i] != '\\' ? f[i] : '_', h.b->ton[4] = 0;
  }
}
void mp4(Halt& h, uint64_t o, uint64_t ende, int tiefe, char* art) {
  uint8_t k[32];
  while (h.rest-- > 0 && o + 8 <= ende) {
    if (h.q.lies(o, k, 8) != 8) return;
    uint64_t n = gross(k, 4), kopf = 8;
    if (n == 1) { if (h.q.lies(o + 8, k + 8, 8) != 8) return; n = acht(k + 8), kopf = 16; }
    else if (!n) n = ende - o;
    if (n < kopf || n > ende - o) return;
    const uint64_t d = o + kopf, m = n - kopf;
    const auto ist = [&](const char* w) { return !memcmp(k + 4, w, 4); };
    if (tiefe < 8 && ist("trak")) { char a[5] = ""; mp4(h, d, d + m, tiefe + 1, a); }
    else if (tiefe < 8 && (ist("moov") || ist("mdia") || ist("minf") || ist("stbl") || ist("udta") || ist("ilst"))) mp4(h, d, d + m, tiefe + 1, art);
    else if (tiefe < 8 && ist("meta") && m > 8) { uint8_t t[8]; if (h.q.lies(d, t, 8) == 8) mp4(h, d + (memcmp(t + 4, "hdlr", 4) ? 4 : 0), d + m, tiefe + 1, art); }
    else if (ist("mvhd") && m >= 32) {
      uint8_t s[32];
      if (h.q.lies(d, s, 32) == 32) {
        const uint32_t takt = gross(s + (s[0] ? 20 : 12), 4);
        const uint64_t w = s[0] ? acht(s + 24) : gross(s + 16, 4), t = takt ? w / takt : 0;
        h.b->dauer = t < 360000 ? static_cast<uint32_t>(t) : 0;
      }
    } else if (ist("hdlr") && m >= 12 && art) { uint8_t s[12]; if (h.q.lies(d, s, 12) == 12 && !art[0]) memcpy(art, s + 8, 4), art[4] = 0; }
    else if (ist("stsd") && art) spur(h, d, m, art);
    else if (ist("covr") && m > 116 && !h.b->bildLen) {
      uint8_t s[20];
      if (h.q.lies(d, s, 20) == 20 && !memcmp(s + 4, "data", 4) && gross(s, 4) >= 116 && gross(s, 4) <= m) {
        const bool png = !memcmp(s + 16, "\x89PNG", 4);
        if (png || (s[16] == 0xFF && s[17] == 0xD8)) h.b->bildAb = d + 16, h.b->bildLen = gross(s, 4) - 16, h.b->png = png;
      }
    }
    o += n;
  }
}

// ---------------------------------------------------------------- MKV und WebM
struct Element { uint32_t id; uint64_t ab, n; bool offen; };
bool element(Filmrolle& q, uint64_t o, uint64_t ende, Element* e) {
  uint8_t k[12];
  const size_t da = o < ende ? q.lies(o, k, ende - o < 12 ? static_cast<size_t>(ende - o) : 12) : 0;
  if (da < 2 || !k[0]) return false;
  int l = 1;
  while (!(k[0] & 0x80 >> (l - 1))) ++l;
  if (l > 4 || da < static_cast<size_t>(l) + 1) return false;
  e->id = gross(k, l);
  const uint8_t* p = k + l;
  if (!*p) return false;
  int m = 1;
  while (!(*p & 0x80 >> (m - 1))) ++m;
  if (da < static_cast<size_t>(l + m)) return false;
  uint64_t v = *p & (0xFF >> m), voll = 0xFFu >> m;
  for (int i = 1; i < m; ++i) v = v << 8 | p[i], voll = voll << 8 | 0xFF;
  e->ab = o + static_cast<uint64_t>(l + m), e->offen = v == voll, e->n = e->offen ? ende - e->ab : v;
  return e->n <= ende - e->ab;
}
uint64_t ganz(Filmrolle& q, const Element& e) { uint8_t b[8]; if (e.n > 8 || q.lies(e.ab, b, static_cast<size_t>(e.n)) != e.n) return 0; uint64_t v = 0; for (size_t i = 0; i < e.n; ++i) v = v << 8 | b[i]; return v; }
double komma(Filmrolle& q, const Element& e) {
  const uint64_t v = ganz(q, e);
  if (e.n == 8) { double d; memcpy(&d, &v, 8); return d; }
  if (e.n == 4) { const uint32_t w = static_cast<uint32_t>(v); float f; memcpy(&f, &w, 4); return static_cast<double>(f); }
  return 0;
}
void mkvSpur(Halt& h, const Element& t) {
  Element e, i;
  uint64_t art = 0;
  char id[32] = "";
  uint8_t zusatz[16];
  size_t zn = 0;
  int br = 0, ho = 0, ka = 1;
  for (uint64_t o = t.ab; h.rest-- > 0 && element(h.q, o, t.ab + t.n, &e); o = e.ab + e.n) {
    if (e.id == 0x83) art = ganz(h.q, e);
    else if (e.id == 0x86) { const size_t n = e.n < sizeof id - 1 ? static_cast<size_t>(e.n) : sizeof id - 1; id[h.q.lies(e.ab, id, n)] = 0; }
    else if (e.id == 0x63A2) zn = h.q.lies(e.ab, zusatz, e.n < sizeof zusatz ? static_cast<size_t>(e.n) : sizeof zusatz);
    else if (e.id == 0xE0 || e.id == 0xE1)
      for (uint64_t p = e.ab; h.rest-- > 0 && element(h.q, p, e.ab + e.n, &i); p = i.ab + i.n) {
        if (i.id == 0xB0) br = static_cast<int>(ganz(h.q, i) & 0xFFFF);
        else if (i.id == 0xBA) ho = static_cast<int>(ganz(h.q, i) & 0xFFFF);
        else if (i.id == 0x9F) ka = static_cast<int>(ganz(h.q, i) & 0xFF);
      }
  }
  for (char* p = id; *p; ++p) if (*p < 33 || *p > 126 || *p == '"' || *p == '\\') *p = '_';
  const auto ist = [&](const char* w) { return !strncmp(id, w, strlen(w)); };
  if (art == 1 && !h.b->bild[0]) {
    h.b->breite = br, h.b->hoehe = ho;
    if (ist("V_MPEG4/ISO/AVC")) { if (zn >= 4) avc(h.b->bild, sizeof h.b->bild, zusatz + 1); else strcpy(h.b->bild, "avc1"); }
    else if (ist("V_MPEGH/ISO/HEVC")) { if (zn >= 13) hevc(h.b->bild, sizeof h.b->bild, zusatz); else strcpy(h.b->bild, "hvc1"); }
    else snprintf(h.b->bild, sizeof h.b->bild, "%s", ist("V_VP9") ? "vp9" : ist("V_VP8") ? "vp8" : ist("V_AV1") ? "av01.0.08M.08" : ist("V_MPEG4") ? "mp4v" : ist("V_MPEG2") ? "mpeg2" : id);
  } else if (art == 2 && !h.b->tonspuren++) {
    h.b->kanaele = ka;
    snprintf(h.b->ton, sizeof h.b->ton, "%s", ist("A_AAC") ? "mp4a.40.2" : ist("A_AC3") ? "ac-3" : ist("A_EAC3") ? "ec-3" : ist("A_OPUS") ? "opus" : ist("A_VORBIS") ? "vorbis" : ist("A_MPEG/L3") ? "mp3" : ist("A_FLAC") ? "flac" : ist("A_DTS") ? "dtsc" : ist("A_TRUEHD") ? "mlpa" : id);
  }
}
void mkv(Halt& h) {
  Element e, s, t;
  char dok[9] = "";
  if (!element(h.q, 0, h.q.groesse, &e) || e.id != 0x1A45DFA3) return;
  for (uint64_t o = e.ab; h.rest-- > 0 && element(h.q, o, e.ab + e.n, &t); o = t.ab + t.n) if (t.id == 0x4282) dok[h.q.lies(t.ab, dok, t.n < 8 ? static_cast<size_t>(t.n) : 8)] = 0;
  h.b->mime = !strcmp(dok, "webm") ? "video/webm" : "video/x-matroska";
  if (!element(h.q, e.ab + e.n, h.q.groesse, &s) || s.id != 0x18538067) return;
  uint64_t takt = 1000000, spuren = 0;
  double dauer = 0;
  bool da = false;
  const auto lies = [&](const Element& x) {
    Element i;
    if (x.id == 0x1549A966) for (uint64_t p = x.ab; h.rest-- > 0 && element(h.q, p, x.ab + x.n, &i); p = i.ab + i.n) { if (i.id == 0x2AD7B1) takt = ganz(h.q, i); else if (i.id == 0x4489) dauer = komma(h.q, i); }
    else if (x.id == 0x1654AE6B) for (uint64_t p = (da = true, x.ab); h.rest-- > 0 && element(h.q, p, x.ab + x.n, &i); p = i.ab + i.n) if (i.id == 0xAE) mkvSpur(h, i);
  };
  for (uint64_t o = s.ab; h.rest-- > 0 && element(h.q, o, s.ab + s.n, &t) && t.id != 0x1F43B675; o = t.ab + t.n) {
    lies(t);
    if (t.id != 0x114D9B74) continue;  // Verzeichnis: Manche Dateien haben die Spuren ganz hinten
    Element f, i;
    for (uint64_t p = t.ab; h.rest-- > 0 && element(h.q, p, t.ab + t.n, &f); p = f.ab + f.n) {
      uint64_t wer = 0, wo = 0;
      for (uint64_t r = f.ab; h.rest-- > 0 && element(h.q, r, f.ab + f.n, &i); r = i.ab + i.n) if (i.id == 0x53AB) wer = ganz(h.q, i); else if (i.id == 0x53AC) wo = ganz(h.q, i);
      if (wer == 0x1654AE6B) spuren = wo;
    }
  }
  if (!da && spuren && spuren < s.n && element(h.q, s.ab + spuren, s.ab + s.n, &t)) lies(t);
  const double sek = dauer * static_cast<double>(takt) / 1e9;
  if (sek > 0 && sek < 360000) h.b->dauer = static_cast<uint32_t>(sek + .5);
}

// ---------------------------------------------------------------- AVI
void avi(Filmrolle& q, Filmbau* b) {
  static uint8_t p[16384];  // zwischen den Spuren steht oft Leeres
  const size_t n = q.lies(0, p, sizeof p);
  if (n < 88 || memcmp(p + 24, "avih", 4)) return;
  const uint64_t us = static_cast<uint64_t>(klein(p + 32)) * klein(p + 48);
  if (us / 1000000 < 360000) b->dauer = static_cast<uint32_t>(us / 1000000);
  b->breite = static_cast<int>(klein(p + 64) & 0xFFFF), b->hoehe = static_cast<int>(klein(p + 68) & 0xFFFF);
  for (size_t i = 88; i + 48 < n; ++i) {
    if (memcmp(p + i, "strh", 4)) continue;
    if (!memcmp(p + i + 8, "vids", 4) && !b->bild[0]) strcpy(b->bild, "mp4v");
    else if (!memcmp(p + i + 8, "auds", 4) && !b->tonspuren++)
      for (size_t k = i + 8; k + 12 < n; ++k) if (!memcmp(p + k, "strf", 4)) { const int f = p[k + 8] | p[k + 9] << 8; b->kanaele = p[k + 10], strcpy(b->ton, f == 0x55 ? "mp3" : f == 0x2000 ? "ac-3" : f == 0x2001 ? "dtsc" : f == 0xFF ? "mp4a.40.2" : "pcm"); break; }
  }
}

// ---------------------------------------------------------------- Texte
struct Ziel {  // hängt Zeichen an, kürzt sauber, lässt Lücken nur einfach stehen
  char* z; size_t max, n = 0;
  void u(uint32_t c) {
    if (c < 33 || c == 0xA0) { if (!n || z[n - 1] == ' ') return; c = ' '; }
    if (c == 127 || (c >= 0xD800 && c < 0xE000) || c > 0x10FFFF || !max) return;
    char b[4];
    const int l = c < 0x80 ? 1 : c < 0x800 ? 2 : c < 0x10000 ? 3 : 4;
    if (n + static_cast<size_t>(l) >= max) { max = 0; return; }
    if (l == 1) b[0] = static_cast<char>(c);
    else { for (int i = l - 1; i; --i) b[i] = static_cast<char>(0x80 | (c & 63)), c >>= 6; b[0] = static_cast<char>((l == 2 ? 0xC0 : l == 3 ? 0xE0 : 0xF0) | c); }
    memcpy(z + n, b, static_cast<size_t>(l)), n += static_cast<size_t>(l), z[n] = 0;
  }
  void ende() { while (n && z[n - 1] == ' ') z[--n] = 0; }
};
// UTF-8, und was keins ist, als Latin-1: Beides kommt in nfo-Dateien vor
uint32_t zeichen(const char*& p, const char* e) {
  const uint8_t c = static_cast<uint8_t>(*p++);
  const int l = c < 0x80 ? 0 : c >> 5 == 6 ? 1 : c >> 4 == 14 ? 2 : c >> 3 == 30 ? 3 : -1;
  if (l <= 0) return c;
  uint32_t v = c & (0x3F >> l);
  if (e - p < l) return c;
  for (int i = 0; i < l; ++i) { if ((p[i] & 0xC0) != 0x80) return c; v = v << 6 | (p[i] & 63); }
  p += l;
  return v;
}
void klartext(const char* p, const char* e, char* z, size_t max) {
  static const struct { const char* a; char b; } k[] = {{"&amp;", '&'}, {"&lt;", '<'}, {"&gt;", '>'}, {"&quot;", '"'}, {"&apos;", '\''}};
  Ziel a{z, max};
  *z = 0;
  while (p < e) {
    if (*p == '<') {  // CDATA auspacken, andere Marken weglassen
      if (e - p > 9 && !memcmp(p, "<![CDATA[", 9)) { p += 9; continue; }
      while (p < e && *p != '>') ++p;
      ++p; continue;
    }
    if (*p == ']' && e - p > 2 && !memcmp(p, "]]>", 3)) { p += 3; continue; }
    if (*p == '&') {
      bool da = false;
      for (const auto& x : k) if (!strncmp(p, x.a, strlen(x.a))) { a.u(static_cast<uint8_t>(x.b)), p += strlen(x.a), da = true; break; }
      if (da) continue;
      if (p[1] == '#') { char* q; const bool hex = p[2] == 'x' || p[2] == 'X'; const unsigned long v = strtoul(p + (hex ? 3 : 2), &q, hex ? 16 : 10); if (*q == ';' && q < e && v) { a.u(static_cast<uint32_t>(v)), p = q + 1; continue; } }
    }
    a.u(zeichen(p, e));
  }
  a.ende();
}
// Das nächste <name …>…</name> ab p. Gibt zurück, wo es danach weitergeht
const char* feld(const char* p, const char* name, const char** von, const char** bis) {
  const size_t l = strlen(name);
  for (; (p = strchr(p, '<')); ++p) {
    if (strncmp(p + 1, name, l) || (p[l + 1] != '>' && p[l + 1] != ' ')) continue;
    const char* a = strchr(p, '>');
    if (!a) return nullptr;
    if (a[-1] == '/') continue;
    for (const char* e = ++a; (e = strstr(e, "</")); ++e) if (!strncmp(e + 2, name, l) && e[l + 2] == '>') return *von = a, *bis = e, e + l + 3;
    return nullptr;
  }
  return nullptr;
}
bool wort(const char* t, const char* name, char* z, size_t max) { const char *a, *b; if (!feld(t, name, &a, &b)) return false; klartext(a, b, z, max); return *z; }
int nummer(const char* t, const char* name, int sonst) { char b[16]; return wort(t, name, b, sizeof b) && ziffer(*b) ? atoi(b) : sonst; }
}  // namespace

static const struct { const char *art, *mime; } kArten[] = {{"mp4", "video/mp4"}, {"m4v", "video/mp4"}, {"mkv", "video/x-matroska"}, {"webm", "video/webm"}, {"mov", "video/mp4"}, {"avi", "video/x-msvideo"}, {"mpg", "video/mpeg"}, {"mpeg", "video/mpeg"},
  {"ts", "video/mp2t"}, {"m2ts", "video/mp2t"}, {"mts", "video/mp2t"}, {"wmv", "video/x-ms-wmv"}, {"ogv", "video/ogg"}, {"3gp", "video/3gpp"}, {"flv", "video/x-flv"}};
const char* filmart(const char* p) {
  const char* r = nullptr;
  for (; *p; ++p) if (*p == '.') r = p + 1; else if (*p == '/') r = nullptr;
  if (r) for (const auto& a : kArten) if (gleich(r, a.art)) return a.art;
  return "";
}
const char* filmmime(const char* art) { for (const auto& a : kArten) if (gleich(art, a.art)) return a.mime; return "application/octet-stream"; }
const char* formatname(const char* a) {
  static const struct { const char *a, *b; } k[] = {{"avc", "H.264"}, {"hvc", "HEVC"}, {"av01", "AV1"}, {"vp09", "VP9"}, {"vp9", "VP9"}, {"vp8", "VP8"}, {"mp4v", "MPEG-4"}, {"mpeg2", "MPEG-2"}, {"mp4a", "AAC"}, {"ac-3", "AC3"}, {"ec-3", "E-AC3"}, {"opus", "Opus"}, {"vorbis", "Vorbis"}, {"mp3", "MP3"}, {"flac", "FLAC"}, {"dts", "DTS"}, {"mlpa", "TrueHD"}, {"pcm", "PCM"}, {"A_PCM", "PCM"}};
  for (const auto& e : k) if (!strncmp(a, e.a, strlen(e.a))) return e.b;
  return a;
}

void filmbau(Filmrolle& q, const char* name, Filmbau* b) {
  uint8_t k[12];
  b->mime = filmmime(filmart(name));
  if (q.lies(0, k, 12) != 12) return;
  Halt h{q, b, 4000};
  if (gross(k, 4) == 0x1A45DFA3) mkv(h);
  else if (!memcmp(k, "RIFF", 4) && !memcmp(k + 8, "AVI ", 4)) avi(q, b), b->mime = "video/x-msvideo";
  else if (!memcmp(k + 4, "ftyp", 4) || !memcmp(k + 4, "moov", 4) || !memcmp(k + 4, "mdat", 4) || !memcmp(k + 4, "wide", 4) || !memcmp(k + 4, "free", 4)) mp4(h, 0, q.groesse, 0, nullptr), b->mime = "video/mp4";
  if (b->bildLen && (b->bildAb > q.groesse || b->bildLen > q.groesse - b->bildAb)) b->bildLen = 0;
}

bool staffelordner(const char* n) {
  if (gleich(n, "specials") || gleich(n, "extras")) return true;
  const char* q = beginnt(n, "staffel") ? n + 7 : beginnt(n, "season") ? n + 6 : beginnt(n, "s") ? n + 1 : nullptr;
  if (!q) { q = n; while (ziffer(*q)) ++q; return q != n && beginnt(q, ". staffel"); }
  while (*q == ' ' || *q == '_' || *q == '-' || *q == '.') ++q;
  if (!ziffer(*q)) return false;
  while (ziffer(*q)) ++q;
  return !*q || *q == ' ' || *q == '(';
}

// Schneidet ab, was Aufnahmen und Umwandler an den Namen hängen, und räumt auf. Gibt das Jahr zurück
static int putze(const char* a, const char* e, char* z, size_t max) {
  static const char* const marken[] = {"2160p", "1080p", "1080i", "720p", "576p", "480p", "bluray", "blu-ray", "bdrip", "brrip", "webrip", "web-dl", "webdl", "hdtv", "hdrip", "dvdrip", "remux", "x264", "x265", "h264", "h265", "hevc", "xvid", "divx"};
  bool leer = false;
  for (const char* p = a; p < e; ++p) if (*p == ' ') leer = true;
  const auto trenner = [&](const char* p) { return p < a || p >= e || strchr(" ._-()[]", *p); };
  int jahr = 0;
  const char* schnitt = e;
  for (const char* p = a; p < e; ++p) {
    if (!trenner(p - 1)) continue;
    if (e - p >= 4 && ziffer(p[0]) && ziffer(p[1]) && ziffer(p[2]) && ziffer(p[3]) && trenner(p + 4)) {
      const int j = atoi(p);
      if (j >= 1895 && j <= 2035 && p > a) { jahr = j, schnitt = p; continue; }  // Das letzte zählt: „2001 (1968)“
    }
    if (p == a) continue;
    bool marke = false;
    for (const char* m : marken) if (beginnt(p, m) && trenner(p + strlen(m))) marke = true;
    if (marke) { if (p < schnitt) schnitt = p; break; }
  }
  while (schnitt > a && strchr(" ._-([", schnitt[-1])) --schnitt;
  if (schnitt == a) schnitt = e;
  Ziel t{z, max};
  *z = 0;
  for (const char* p = a; p < schnitt;) { const char c = *p; if (c == '_' || (c == '.' && !leer)) t.u(' '), ++p; else t.u(zeichen(p, schnitt)); }
  t.ende();
  return jahr;
}
void filmname(const char* d, Filmname* n) {
  const char* e = nullptr;
  for (const char* p = d; *p; ++p) if (*p == '.') e = p;
  if (!e || e == d) e = d + strlen(d);
  { Ziel t{n->roh, sizeof n->roh}; for (const char* p = d; p < e;) { if (*p == '_') t.u(' '), ++p; else t.u(zeichen(p, e)); } t.ende(); }
  // „S01E02“, „s1e2“ oder „1x02“
  for (const char* p = d; p < e; ++p) {
    if (p > d && !strchr(" ._-([", p[-1])) continue;
    const char* q = p;
    const bool s = tief(*q) == 's';
    if (s) ++q;
    const char* za = q;
    while (ziffer(*q)) ++q;
    if (q == za || q - za > (s ? 4 : 2) || q >= e) continue;
    const int staffel = atoi(za);
    if (s) while (*q == ' ' || *q == '.' || *q == '_') ++q;
    if (tief(*q) != (s ? 'e' : 'x') || !ziffer(q[1])) continue;
    const char* fa = ++q;
    while (ziffer(*q)) ++q;
    if (q - fa > 3 || q - fa < (s ? 1 : 2) || (q < e && !strchr(" ._-)]", *q) && !(s && tief(*q) == 'e'))) continue;
    n->staffel = staffel > 999 ? 999 : staffel, n->folge = atoi(fa);
    const char* r = q;
    while (r < e && (tief(*r) == 'e' || ziffer(*r) || (*r == '-' && tief(r[1]) == 'e')) && *r != ' ') ++r;  // Doppelfolge „E01E02“
    while (r < e && strchr(" ._-)]", *r)) ++r;
    if (r < e) putze(r, e, n->titel, sizeof n->titel);
    const char* v = p;
    while (v > d && strchr(" ._-([", v[-1])) --v;
    if (v > d) n->jahr = putze(d, v, n->serie, sizeof n->serie);
    if (!n->titel[0]) snprintf(n->titel, sizeof n->titel, "Folge %d", n->folge);
    return;
  }
  n->jahr = putze(d, e, n->titel, sizeof n->titel);
  if (!n->titel[0]) strcpy(n->titel, n->roh);
}
void filmblatt(const char* t, size_t, Filmblatt* b) {
  const char *a, *e;
  if (feld(t, "episodedetails", &a, &e)) b->art = Filmblatt::Folge;
  else if (feld(t, "movie", &a, &e)) b->art = Filmblatt::Film;
  else return;
  t = a;
  wort(t, "title", b->titel, sizeof b->titel);
  if (b->art == Filmblatt::Folge) wort(t, "showtitle", b->serie, sizeof b->serie), b->staffel = nummer(t, "season", -1), b->folge = nummer(t, "episode", 0);
  b->jahr = nummer(t, "year", 0);
  if (!b->jahr) b->jahr = nummer(t, "premiered", 0);
  if (!b->jahr) b->jahr = nummer(t, "aired", 0);
  if (b->jahr < 1895 || b->jahr > 2035) b->jahr = 0;
  if (b->staffel > 999) b->staffel = 999;
  if (b->folge > 999) b->folge = 999;
  if (!wort(t, "plot", b->inhalt, sizeof b->inhalt)) wort(t, "outline", b->inhalt, sizeof b->inhalt);
  size_t n = 0;
  char g[40];
  for (const char* p = t; (p = feld(p, "genre", &a, &e)) && a < e;) {
    klartext(a, e, g, sizeof g);
    const size_t l = strlen(g);
    if (!l || n + l + 3 > sizeof b->genre) continue;
    n += static_cast<size_t>(snprintf(b->genre + n, sizeof b->genre - n, "%s%s", n ? ", " : "", g));
  }
}
