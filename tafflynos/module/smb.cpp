// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
// Nach [MS-SMB2], [MS-CIFS], [MS-SMB] und [MS-NLMP]. Was von der NAS kommt, wird vor dem Benutzen geprüft
#include "smb.h"

#include <stdio.h>
#include <string.h>

namespace {
enum Befehl : uint16_t { Aushandeln, Sitzung, Abmelden, Baum, BaumWeg, Oeffnen, Schliessen, Lesen = 8, Ordner = 14 };
enum Befehl1 : uint8_t { Zu1 = 4, Lesen1 = 0x2E, Trans1 = 0x32, SucheZu1 = 0x34, Aushandeln1 = 0x72, Sitzung1 = 0x73, Baum1 = 0x75, Oeffnen1 = 0xA2 };
constexpr uint32_t kMehr = 0xC0000016, kWartet = 0x103, kEnde = 0xC0000011, kKeineMehr = 0x80000006, kKopf = 64, kKopf1 = 32, kNichts = 0xC000000F, kVerboten = 0xC0000022;

void s16(uint8_t* p, uint32_t v) { p[0] = static_cast<uint8_t>(v), p[1] = static_cast<uint8_t>(v >> 8); }
void s32(uint8_t* p, uint32_t v) { s16(p, v), s16(p + 2, v >> 16); }
void s64(uint8_t* p, uint64_t v) { s32(p, static_cast<uint32_t>(v)), s32(p + 4, static_cast<uint32_t>(v >> 32)); }
uint32_t l16(const uint8_t* p) { return p[0] | static_cast<uint32_t>(p[1]) << 8; }
uint32_t l32(const uint8_t* p) { return l16(p) | l16(p + 2) << 16; }
uint64_t l64(const uint8_t* p) { return l32(p) | static_cast<uint64_t>(l32(p + 4)) << 32; }

// UTF-8 zu UTF-16. Gibt Bytes zurück, 0 = passt nicht. gross: für Benutzernamen
uint32_t weit(const char* t, uint8_t* z, uint32_t max, bool gross = false) {
  uint32_t n = 0;
  for (const uint8_t* p = reinterpret_cast<const uint8_t*>(t); *p;) {
    int l = *p < 0x80 ? 1 : *p >> 5 == 6 ? 2 : *p >> 4 == 14 ? 3 : *p >> 3 == 30 ? 4 : 1;
    uint32_t c = l == 1 ? *p : *p & (0x7Fu >> l);
    ++p;
    for (; l > 1 && *p >> 6 == 2; --l) c = c << 6 | (*p++ & 63);
    if (gross && ((c >= 'a' && c <= 'z') || (c >= 0xE0 && c <= 0xFE && c != 0xF7))) c -= 32;
    if (n + 4 > max) return 0;
    if (c > 0xFFFF) c -= 0x10000, s16(z + n, 0xD800 | c >> 10), n += 2, c = 0xDC00 | (c & 0x3FF);
    s16(z + n, c), n += 2;
  }
  return n;
}
bool schmal(const uint8_t* p, uint32_t n, char* z, size_t max) {
  size_t k = 0;
  for (uint32_t i = 0; i + 1 < n; i += 2) {
    uint32_t c = l16(p + i);
    if (c >= 0xD800 && c < 0xDC00 && i + 3 < n) { const uint32_t d = l16(p + i + 2); if (d >= 0xDC00 && d < 0xE000) c = 0x10000 + ((c - 0xD800) << 10) + (d - 0xDC00), i += 2; }
    if (!c || c == '/' || c == '\\' || k + 5 > max) return false;
    if (c < 0x80) z[k++] = static_cast<char>(c);
    else {
      const int l = c < 0x800 ? 2 : c < 0x10000 ? 3 : 4;
      for (int q = l - 1; q; --q) z[k + static_cast<size_t>(q)] = static_cast<char>(0x80 | (c & 63)), c >>= 6;
      z[k] = static_cast<char>((l == 2 ? 0xC0 : l == 3 ? 0xE0 : 0xF0) | c), k += static_cast<size_t>(l);
    }
  }
  z[k] = 0;
  return k;
}

// MD4 braucht nur noch NTLM, BearSSL bringt es nicht mit
void md4(const uint8_t* d, uint32_t n, uint8_t* z) {
  uint32_t a = 0x67452301, b = 0xEFCDAB89, c = 0x98BADCFE, e = 0x10325476;
  uint8_t bl[64];
  const auto dreh = [](uint32_t v, int s) { return v << s | v >> (32 - s); };
  const uint32_t bloecke = (n + 8) / 64 + 1;
  for (uint32_t i = 0; i < bloecke; ++i) {
    const uint32_t ab = i * 64, da = ab >= n ? 0 : n - ab > 64 ? 64 : n - ab;
    memset(bl, 0, 64);
    if (da) memcpy(bl, d + ab, da);
    if (da < 64 && ab <= n) bl[da] = 0x80;
    if (i == bloecke - 1) s32(bl + 56, n * 8);
    uint32_t x[16], v[4] = {a, b, c, e};
    for (int k = 0; k < 16; ++k) x[k] = l32(bl + 4 * k);
    static const uint8_t folge[3][16] = {{0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15}, {0, 4, 8, 12, 1, 5, 9, 13, 2, 6, 10, 14, 3, 7, 11, 15}, {0, 8, 4, 12, 2, 10, 6, 14, 1, 9, 5, 13, 3, 11, 7, 15}};
    static const uint8_t schub[3][4] = {{3, 7, 11, 19}, {3, 5, 9, 13}, {3, 9, 11, 15}};
    for (int r = 0; r < 3; ++r) for (int k = 0; k < 16; ++k) {
      uint32_t* w[4];
      for (int q = 0; q < 4; ++q) w[q] = &v[(q + 16 - k) & 3];
      const uint32_t B = *w[1], C = *w[2], D = *w[3], f = r == 0 ? (B & C) | (~B & D) : r == 1 ? (B & C) | (B & D) | (C & D) : B ^ C ^ D;
      *w[0] = dreh(*w[0] + f + x[folge[r][k]] + (r == 0 ? 0 : r == 1 ? 0x5A827999 : 0x6ED9EBA1), schub[r][k & 3]);
    }
    a += v[0], b += v[1], c += v[2], e += v[3];
  }
  s32(z, a), s32(z + 4, b), s32(z + 8, c), s32(z + 12, e);
}
// Ein Pfad ab der Freigabe für SMB 1: vorn mit „\\“. 0 = passt nicht
uint32_t pfad1(const char* p, uint8_t* z, uint32_t max) {
  s16(z, '\\');
  const uint32_t n = weit(p, z + 2, max - 2);
  if (*p && !n) return 0;
  for (uint32_t i = 0; i < n; i += 2) if (l16(z + 2 + i) == '/') z[2 + i] = '\\';
  return n + 2;
}
struct Teil { const void* d; size_t n; };
void hmac(const br_hash_class* art, const uint8_t* k, size_t kn, const Teil* t, int teile, uint8_t* z) {
  br_hmac_key_context s;
  br_hmac_context h;
  br_hmac_key_init(&s, art, k, kn), br_hmac_init(&h, &s, 0);
  for (int i = 0; i < teile; ++i) br_hmac_update(&h, t[i].d, t[i].n);
  br_hmac_out(&h, z);
}
void cmac(const uint8_t* k, const uint8_t* m, uint32_t n, uint8_t* z) {  // AES-128-CMAC, n > 0
  br_aes_small_ctrcbc_keys c;
  br_aes_small_ctrcbc_init(&c, k, 16);
  uint8_t sub[16] = {}, null[16] = {}, l[16] = {};
  br_aes_small_ctrcbc_mac(&c, sub, null, 16);
  const uint32_t voll = (n - 1) / 16 * 16, rest = n - voll;
  for (int mal = 0; mal < (rest == 16 ? 1 : 2); ++mal) {
    const bool u = sub[0] & 0x80;
    for (int i = 0; i < 16; ++i) sub[i] = static_cast<uint8_t>(sub[i] << 1 | (i < 15 ? sub[i + 1] >> 7 : 0));
    if (u) sub[15] ^= 0x87;
  }
  memcpy(l, m + voll, rest);
  if (rest < 16) l[rest] = 0x80;
  for (int i = 0; i < 16; ++i) l[i] ^= sub[i];
  memset(z, 0, 16);
  if (voll) br_aes_small_ctrcbc_mac(&c, z, m, voll);
  br_aes_small_ctrcbc_mac(&c, z, l, 16);
}
// Ein ASN.1-Feld um etwas herum, das schon ab z + 4 steht. Immer mit langer Längenangabe, dann verschiebt sich nichts
uint32_t huelle(uint8_t* z, uint8_t art, uint32_t n) { z[0] = art, z[1] = 0x82, z[2] = static_cast<uint8_t>(n >> 8), z[3] = static_cast<uint8_t>(n); return n + 4; }
const uint8_t kNtlm[] = {'N', 'T', 'L', 'M', 'S', 'S', 'P', 0};
constexpr uint32_t kFlaggen = 0x00000001 | 0x4 | 0x10 | 0x200 | 0x8000 | 0x80000 | 0x800000 | 0x20000000;  // Unicode, Ziel, Unterschrift, NTLM, immer, erweitert, Zielangaben, 128 Bit
// Wer sich anmeldet: „BEREICH\\name“ oder nur der Name, ohne Namen als Gast
struct Wer {
  const char* nutzer;
  char bereich[64] = "";
  explicit Wer(const char* n) : nutzer(n) {
    if (const char* q = strchr(n, '\\')) snprintf(bereich, sizeof bereich, "%.*s", static_cast<int>(q - n), n), nutzer = q + 1;
    if (!*nutzer) nutzer = "guest";
  }
};
// NTLMv2: Nachweis (16 Byte) über Aufgabe und Angaben, dazu der Sitzungsschlüssel
void ntlmv2(const Wer& wer, const char* passwort, const uint8_t* aufgabe, const uint8_t* info, uint32_t in, uint8_t* proof, uint8_t* basis, uint8_t* lm = nullptr) {
  uint8_t w[260], nt[16], v2[16];
  md4(w, weit(passwort, w, sizeof w), nt);
  uint32_t wn = weit(wer.nutzer, w, 128, true);
  wn += weit(wer.bereich, w + wn, sizeof w - wn);
  { const Teil t{w, wn}; hmac(&br_md5_vtable, nt, 16, &t, 1, v2); }
  { const Teil t[2] = {{aufgabe, 8}, {info, in}}; hmac(&br_md5_vtable, v2, 16, t, 2, proof); }
  { const Teil t{proof, 16}; hmac(&br_md5_vtable, v2, 16, &t, 1, basis); }
  if (lm) { memcpy(lm + 16, info + 16, 8); const Teil t[2] = {{aufgabe, 8}, {lm + 16, 8}}; hmac(&br_md5_vtable, v2, 16, t, 2, lm); }
}
// NTLMv1: dreimal DES mit Stücken des Schlüssels, z: 24 Byte
void ntlmv1(const char* passwort, const uint8_t* aufgabe, uint8_t* z, uint8_t* basis) {
  uint8_t w[260], nt[21] = {};
  md4(w, weit(passwort, w, sizeof w), nt), md4(nt, 16, basis);
  for (int i = 0; i < 3; ++i) {
    const uint8_t* q = nt + 7 * i;
    uint8_t k[8], null[8] = {};
    k[0] = q[0], k[7] = static_cast<uint8_t>(q[6] << 1);
    for (int j = 1; j < 7; ++j) k[j] = static_cast<uint8_t>(q[j - 1] << (8 - j) | q[j] >> j);
    br_des_ct_cbcenc_keys c;
    br_des_ct_cbcenc_init(&c, k, 8);
    memcpy(z + 8 * i, aufgabe, 8), br_des_ct_cbcenc_run(&c, null, z + 8 * i, 8);
  }
}
// Die Angaben dazu, ziele: was die NAS über sich sagt. z ist genullt
uint32_t angaben(uint8_t* z, const uint8_t* zeit, const uint8_t* ziele, uint32_t n) {
  z[0] = z[1] = 1;
  if (zeit && l64(zeit)) memcpy(z + 8, zeit, 8); else s64(z + 8, (static_cast<uint64_t>(plattform::uhrzeit()) + 11644473600ull) * 10000000ull);
  plattform::zufall(z + 16, 8);
  if (n) memcpy(z + 28, ziele, n);
  return 28 + n + 4;
}
// Erste Runde: NegTokenInit mit NTLM als einzigem Verfahren. g: genullt, 100 Byte
uint32_t ersterBrief(uint8_t* g) {
  static const uint8_t oid[] = {6, 6, 0x2B, 6, 1, 5, 5, 2}, mech[] = {0xA0, 0x0E, 0x30, 0x0C, 6, 0x0A, 0x2B, 6, 1, 4, 1, 0x82, 0x37, 2, 2, 0x0A};
  // 0x60 { oid, A0 { 30 { mech, A2 { 04 { ntlm }}}}}
  uint8_t* i = g + 4 + sizeof oid + 8 + sizeof mech + 8;
  memcpy(i, kNtlm, 8), s32(i + 8, 1), s32(i + 12, kFlaggen);
  uint32_t n = 32;
  n = huelle(i - 4, 4, n), n = huelle(i - 8, 0xA2, n);
  memcpy(i - 8 - sizeof mech, mech, sizeof mech), n += sizeof mech;
  n = huelle(i - 12 - sizeof mech, 0x30, n), n = huelle(i - 16 - sizeof mech, 0xA0, n);
  memcpy(g + 4, oid, sizeof oid);
  return huelle(g, 0x60, n + sizeof oid);
}
// Zweite Runde: NegTokenResp mit der Lösung. Die Aufgabe steckt irgendwo in der Antwort r. g: genullt, 1500 Byte. 0 = unverständlich
constexpr uint32_t kBrief = 16 + 72 + 24 + 16 + 1032 + 128 + 128 + 40;
uint32_t zweiterBrief(const uint8_t* r, uint32_t rn, const SmbZiel& z, uint8_t* g, uint8_t* basis) {
  const Wer wer(z.nutzer);
  const uint8_t* c = nullptr;
  for (uint32_t k = 0; k + 48 <= rn; ++k) if (!memcmp(r + k, kNtlm, 8) && l32(r + k + 8) == 2) { c = r + k; break; }
  if (!c) return 0;
  const uint32_t rest = rn - static_cast<uint32_t>(c - r), an = l16(c + 40), ao = l32(c + 44);
  if (an > 1000 || ao > rest || an > rest - ao) return 0;
  const uint8_t* zeit = nullptr;
  for (uint32_t k = 0; k + 4 <= an;) { const uint8_t* f = c + ao + k; const uint32_t art = l16(f), l = l16(f + 2); if (!art || k + 4 + l > an) break; if (art == 7 && l == 8) zeit = f + 4; k += 4 + l; }
  uint8_t* i = g + 16;  // A1 { 30 { A2 { 04 { ntlm }}}}
  memcpy(i, kNtlm, 8), s32(i + 8, 3), s32(i + 60, kFlaggen);
  uint32_t o = 64;
  const auto feld = [&](uint32_t wo, uint32_t l) { s16(i + wo, l), s16(i + wo + 2, l), s32(i + wo + 4, o), o += l; };
  feld(28, weit(wer.bereich, i + o, 128)), feld(36, weit(wer.nutzer, i + o, 128)), feld(44, weit("TafflynOS", i + o, 40));
  feld(12, 24);  // LM bleibt null
  const uint32_t in = angaben(i + o + 16, zeit, c + ao, an);
  ntlmv2(wer, z.passwort, c + 24, i + o + 16, in, i + o, basis), feld(20, 16 + in);
  feld(52, 0);
  uint32_t n = huelle(i - 4, 4, o);
  n = huelle(i - 8, 0xA2, n), n = huelle(i - 12, 0x30, n);
  return huelle(i - 16, 0xA1, n);
}
}  // namespace

const char* Smb::text(Lage l) {
  switch (l) {
    case Lage::Gut: return "";
    case Lage::Netz: return "Die NAS ist nicht erreichbar. Ist sie eingeschaltet, und stimmt die Adresse?";
    case Lage::Anmeldung: return "Benutzer oder Passwort stimmen nicht.";
    case Lage::Freigabe: return "Diese Freigabe gibt es dort nicht, oder der Benutzer darf sie nicht sehen.";
    case Lage::Verboten: return "Der Benutzer darf diese Freigabe nicht öffnen, oder sie verlangt SMB-Verschlüsselung. Die kann TafflynOS nicht.";
    case Lage::Alt: return "Die NAS spricht keine passende Fassung von SMB. Erlaube dort SMB 2 oder SMB 3.0.";
    case Lage::Geheim: return "Die Freigabe verlangt SMB-Verschlüsselung. Das kann TafflynOS nicht, stelle sie dort auf „optional“.";
    case Lage::Weg: return "Diesen Ordner gibt es in der Freigabe nicht.";
    case Lage::Uralt: return "Benutzer oder Passwort stimmen nicht, oder die NAS kennt nur die alte CIFS-Anmeldung.";
    case Lage::Klartext: return "Die NAS will das Passwort unverschlüsselt haben. Das kann TafflynOS nicht. Schalte dort verschlüsselte Passwörter ein.";
    case Lage::Kaputt: break;
  }
  return "Die NAS hat unverständlich geantwortet.";
}
void Smb::meldung(char* z, size_t max) const {
  const bool code = abgelehnt_ && (lage_ == Lage::Anmeldung || lage_ == Lage::Uralt);
  snprintf(z, max, code ? "%s (SMB %d, Code %08X)" : "%s", text(lage_), mit1_ ? 1 : 2, static_cast<unsigned>(abgelehnt_));
}
bool SmbZiel::lies(const char* p) {
  char t[340];
  if (!strncmp(p, "smb:", 4)) p += 4;
  while (*p == ' ') ++p;
  if (strlen(p) >= sizeof t) return false;
  strcpy(t, p);
  for (char* q = t; *q; ++q) if (*q == '\\') *q = '/';
  size_t n = strlen(t);
  while (n && (t[n - 1] == '/' || t[n - 1] == ' ')) t[--n] = 0;
  char* h = t;
  while (*h == '/') ++h;
  char* f = strchr(h, '/');
  if (!f || f == h || !f[1] || f[1] == '/') return false;
  *f++ = 0;
  char* o = strchr(f, '/');
  if (o) { *o++ = 0; while (*o == '/') ++o; }
  if (strlen(h) >= sizeof host || strlen(f) >= sizeof freigabe || (o && strlen(o) >= sizeof ordner)) return false;
  for (const char* q = h; *q; ++q) if (!((*q >= '0' && *q <= '9') || (*q >= 'a' && *q <= 'z') || (*q >= 'A' && *q <= 'Z') || *q == '.' || *q == '-' || *q == '_')) return false;
  strcpy(host, h), strcpy(freigabe, f), strcpy(ordner, o ? o : "");
  return true;
}

uint8_t* Smb::anfang(uint16_t b, uint32_t n) {
  if (kKopf + n > kSenden - 4) return nullptr;
  memset(s_, 0, 4 + kKopf + n);
  uint8_t* k = s_ + 4;
  memcpy(k, "\xFESMB", 4), s16(k + 4, 64), s16(k + 6, dialekt_ > 0x0202), s16(k + 12, b), s16(k + 14, 32);
  s64(k + 24, nr_), s32(k + 36, b == Baum ? 0 : baum_), s64(k + 40, sitzung_);
  befehl_ = b;
  return k + kKopf;
}
void Smb::unterschreibe(uint8_t* m, uint32_t n) {
  uint8_t h[32];
  if (eins_) {
    br_md5_context c;
    s64(m + 14, 2 * (nr_ - ersteNr_));
    br_md5_init(&c), br_md5_update(&c, schluessel_, 16), br_md5_update(&c, antwort_, antwortLen_), br_md5_update(&c, m, n), br_md5_out(&c, h);
    memcpy(m + 14, h, 8);
    return;
  }
  s32(m + 16, l32(m + 16) | 8), memset(m + 48, 0, 16);
  const Teil t{m, n};
  if (dialekt_ >= 0x0300) cmac(schluessel_, m, n, h); else hmac(&br_sha256_vtable, schluessel_, 16, &t, 1, h);
  memcpy(m + 48, h, 16);
}
bool Smb::genau(uint8_t* z, uint32_t n, uint32_t ab, uint32_t frist) {
  while (n) {
    const int k = netz_.lies(z, static_cast<int>(n));
    if (k > 0) { z += k, n -= static_cast<uint32_t>(k); continue; }
    if (!netz_.verbunden() || plattform::ms() - ab > frist) return false;
    plattform::warte(1);
  }
  return true;
}
bool Smb::ruf(uint32_t n, uint32_t* status, uint32_t frist) {
  return tausche(n + kKopf, status, frist);
}
bool Smb::tausche(uint32_t n, uint32_t* status, uint32_t frist) {
  if (!p_) p_ = new uint8_t[kPlatz];
  s_[0] = 0, s_[1] = static_cast<uint8_t>(n >> 16), s_[2] = static_cast<uint8_t>(n >> 8), s_[3] = static_cast<uint8_t>(n);
  if (signiert_) unterschreibe(s_ + 4, n);
  const uint32_t ab = static_cast<uint32_t>(plattform::ms());
  while (!netz_.schreibe(s_, static_cast<int>(n + 4))) { if (!netz_.verbunden() || plattform::ms() - ab > frist) { netz_.trenne(), baum_ = 0; return scheitere(Lage::Netz); } plattform::warte(5); }
  if (!empfange(status, ab, frist)) return false;
  ++nr_;
  return true;
}
bool Smb::empfange(uint32_t* status, uint32_t ab, uint32_t frist) {
  const auto weg = [&](Lage l) { netz_.trenne(), baum_ = 0; return scheitere(l); };
  for (;;) {
    uint8_t k[4];
    if (!genau(k, 4, ab, frist)) return weg(Lage::Netz);
    n_ = static_cast<uint32_t>(k[1]) << 16 | static_cast<uint32_t>(k[2]) << 8 | k[3];
    if (k[0] == 0x85 && !n_) continue;  // Lebenszeichen auf Port 139
    if (k[0] || n_ < (eins_ ? kKopf1 + 3 : kKopf + 2) || n_ > kPlatz) return weg(Lage::Kaputt);
    if (!genau(p_, n_, ab, frist)) return weg(Lage::Netz);
    if (eins_) {
      if (memcmp(p_, "\xFFSMB", 4) || kKopf1 + 3 + 2u * p_[kKopf1] > n_) return weg(Lage::Kaputt);
      if (l16(p_ + 30) != nr_ % 65000 || p_[4] != befehl_) continue;
      *status = l32(p_ + 5);
      if (*status && !(*status >> 31) && !(l16(p_ + 10) & 0x4000)) {  // Fehler nach alter Zählung: Klasse und Nummer
        const uint32_t art = p_[5], f = l16(p_ + 7);
        *status = art == 1 && f == 234 ? kMehr : art == 1 && f == 18 ? kKeineMehr : art < 3 && (f == 5 || f == 4) ? kVerboten : 0xC0000001;
      }
      return true;
    }
    if (!memcmp(p_, "\xFDSMB", 4)) return weg(Lage::Geheim);
    if (!memcmp(p_, "\xFFSMB", 4)) return weg(Lage::Alt);
    if (memcmp(p_, "\xFESMB", 4) || l16(p_ + 4) != 64) return weg(Lage::Kaputt);
    if (l64(p_ + 24) != nr_ || l16(p_ + 12) != befehl_ || l32(p_ + 8) == kWartet) continue;  // fremde Meldung oder „dauert noch“
    *status = l32(p_ + 8);
    return true;
  }
}
void Smb::trenne() { netz_.trenne(); baum_ = 0, sitzung_ = 0, nr_ = 0, dialekt_ = 0, signiert_ = eins_ = false; }

bool Smb::anmelden(const SmbZiel& z) {
  uint32_t st;
  uint8_t basis[16];
  uint8_t* b = anfang(Sitzung, 24 + 100);
  uint32_t n = ersterBrief(b + 24);
  s16(b, 25), b[3] = 1, s16(b + 12, kKopf + 24), s16(b + 14, n);
  if (!ruf(24 + n, &st)) return false;
  if (st != kMehr || n_ < kKopf + 8) return abgelehnt_ = st, scheitere(st == 0 ? Lage::Kaputt : Lage::Anmeldung);
  sitzung_ = l64(p_ + 40);
  b = anfang(Sitzung, 24 + kBrief);
  if (!(n = zweiterBrief(p_ + kKopf + 8, n_ - kKopf - 8, z, b + 24, basis))) return scheitere(Lage::Kaputt);
  s16(b, 25), b[3] = 1, s16(b + 12, kKopf + 24), s16(b + 14, n);
  if (!ruf(24 + n, &st)) return false;
  if (st) return abgelehnt_ = st, scheitere(st == kVerboten && dialekt_ >= 0x0300 ? Lage::Geheim : Lage::Anmeldung);  // verboten, obwohl das Passwort stimmt: So lehnt Samba ab, wenn Verschlüsselung Pflicht ist
  const uint32_t art = l16(p_ + kKopf + 2);
  if (art & 4) return scheitere(Lage::Geheim);
  if (art & 3) return true;  // Gast: keine Unterschrift
  memcpy(schluessel_, basis, 16);
  if (dialekt_ >= 0x0300) {
    static const uint8_t eins[4] = {0, 0, 0, 1}, laenge[4] = {0, 0, 0, 128}, null = 0;
    const Teil t[5] = {{eins, 4}, {"SMB2AESCMAC", 12}, {&null, 1}, {"SmbSign", 8}, {laenge, 4}};
    uint8_t h[32];
    hmac(&br_sha256_vtable, basis, 16, t, 5, h), memcpy(schluessel_, h, 16);
  }
  signiert_ = true;
  return true;
}
bool Smb::zwei(const SmbZiel& z, uint16_t port, bool* stumm) {
  uint32_t st;
  trenne();
  lage_ = Lage::Gut;
  if (!netz_.verbinde(z.host, port)) return scheitere(Lage::Netz);
  uint8_t* b = anfang(Aushandeln, 36 + 8);
  static const uint16_t kann[] = {0x0202, 0x0210, 0x0300, 0x0302};
  s16(b, 36), s16(b + 2, 4), s16(b + 4, 1), plattform::zufall(b + 12, 16);
  for (int i = 0; i < 4; ++i) s16(b + 36 + 2 * i, kann[i]);
  const uint32_t los = static_cast<uint32_t>(plattform::ms());
  if (!ruf(44, &st, 8000)) return *stumm = plattform::ms() - los > 8000, weg(Lage::Alt);  // manche legen bei fremden Fassungen einfach auf, andere schweigen
  if (st || n_ < kKopf + 64) return weg(Lage::Alt);
  dialekt_ = static_cast<uint16_t>(l16(p_ + kKopf + 4)), lesen_ = l32(p_ + kKopf + 32);
  if (dialekt_ < 0x0202 || dialekt_ > 0x0302) return weg(Lage::Alt);
  if (lesen_ > kStueck) lesen_ = kStueck;
  if (lesen_ < 4096) return weg(Lage::Kaputt);
  if (!anmelden(z)) { const Lage l = lage_; return weg(l); }
  char pfad[160];
  snprintf(pfad, sizeof pfad, "\\\\%s\\%s", z.host, z.freigabe);
  b = anfang(Baum, 8 + 330);
  const uint32_t n = weit(pfad, b + 8, 330);
  s16(b, 9), s16(b + 4, kKopf + 8), s16(b + 6, n);
  if (!ruf(8 + n, &st)) return false;
  if (st || n_ < kKopf + 16) return weg(st == kVerboten ? Lage::Verboten : Lage::Freigabe);
  if (l32(p_ + kKopf + 4) & 0x8000) return weg(Lage::Geheim);
  baum_ = l32(p_ + 36);
  return baum_ || weg(Lage::Kaputt);
}
// ---------------------------------------------------------------- SMB 1, für alte NAS
// Wer nur SMB 1 kann, ist eine Stunde lang bekannt. Sonst ginge jedes Lied und jeder Film erst den Umweg über SMB 2
static char s_alt[64];
static uint32_t s_altSeit;
static uint8_t s_altArt;

// Lehnt die NAS die Anmeldung ab, versteht sie vielleicht nur die Form nicht. NTLMv1 nur, wenn es erlaubt ist
bool Smb::einsReihum(const SmbZiel& z, uint16_t port) {
  const uint8_t zuerst = !strcmp(s_alt, z.host) ? s_altArt : 0;
  bool blank = false;  // die NAS kennt NTLMSSP nicht
  for (int i = -1; i < 3; ++i) {
    const uint8_t a = i < 0 ? zuerst : static_cast<uint8_t>(i);
    if ((i >= 0 && a == zuerst) || (a == static_cast<uint8_t>(Art::Alt) && !z.cifs && *z.passwort)) continue;
    if (a == static_cast<uint8_t>(Art::Neu) && blank) continue;  // das war gerade eben schon so
    const uint32_t ab = static_cast<uint32_t>(plattform::ms());
    if (eins(z, port, static_cast<Art>(a))) return snprintf(s_alt, sizeof s_alt, "%s", z.host), s_altSeit = static_cast<uint32_t>(plattform::ms()), s_altArt = a, true;
    blank = !(faehig_ >> 31);
    if (lage_ == Lage::Anmeldung) lage_ = Lage::Uralt;
    else if (!z.cifs || (lage_ != Lage::Netz && lage_ != Lage::Kaputt) || plattform::ms() - ab > 3000) return false;  // manche legen bei fremder Anmeldung einfach auf
  }
  if (lage_ == Lage::Uralt && z.cifs) lage_ = Lage::Anmeldung;  // alles probiert, dann stimmt das Passwort nicht
  return false;
}

bool Smb::verbinde(const SmbZiel& z, uint16_t port) {
  const auto jetzt = [] { return static_cast<uint32_t>(plattform::ms()); };
  const auto gut = [&](bool a) { alt_ = a; return true; };
  const bool bekannt = !strcmp(s_alt, z.host) && jetzt() - s_altSeit < 3600000u;
  const auto fremd = [&] { return lage_ == Lage::Alt || lage_ == Lage::Netz; };
  bool stumm = false;
  abgelehnt_ = 0, mit1_ = false;
  if (bekannt) {
    if (einsReihum(z, port)) return gut(true);
    if (!fremd()) return false;
    s_alt[0] = 0;
  }
  const uint32_t ab = jetzt();
  mit1_ = false;
  if (zwei(z, port, &stumm)) return gut(false);
  if (lage_ == Lage::Netz && port == 445 && jetzt() - ab < 3000) return einsReihum(z, 139) && gut(true);  // sehr alte hören nur dort. Wer gar nicht antwortet, ist aus
  if (lage_ != Lage::Alt || bekannt) return false;
  if (einsReihum(z, port)) return gut(true);
  return fremd() ? scheitere(stumm ? Lage::Netz : Lage::Alt) : false;
}
uint8_t* Smb::anfang1(uint8_t b, uint8_t worte) {
  memset(s_, 0, sizeof s_);
  uint8_t* k = s_ + 4;
  memcpy(k, "\xFFSMB", 4), k[4] = b, k[9] = 0x18, s16(k + 10, zeichen_), s16(k + 24, baum_), s16(k + 26, 0x5446), s16(k + 28, static_cast<uint32_t>(sitzung_)), s16(k + 30, static_cast<uint32_t>(nr_ % 65000));
  befehl_ = b, k[kKopf1] = worte;
  return k + kKopf1 + 1;
}
bool Smb::ruf1(uint32_t ende, uint32_t* st, uint8_t worte, uint32_t frist) {
  uint8_t* k = s_ + 4;
  const uint32_t ab = kKopf1 + 3 + 2u * k[kKopf1];
  s16(k + ab - 2, ende - ab);
  if (!tausche(ende, st, frist)) return false;
  return (*st && *st != kMehr) || p_[kKopf1] >= worte || weg(Lage::Kaputt);
}
bool Smb::anmelden1(const SmbZiel& z, const uint8_t* aufgabe, uint32_t marke, uint8_t modus, Art art) {
  uint32_t st, n;
  const auto worte = [&](uint8_t* w) { w[0] = 0xFF, s16(w + 4, 0xFFFF), s16(w + 6, 1), s16(w + 8, 1), s32(w + 10, marke); };
  uint8_t basis[16], *w;
  if (!aufgabe) {  // mit NTLMSSP wie bei SMB 2, die Briefe liegen ab 59
    w = anfang1(Sitzung1, 12), worte(w);
    n = ersterBrief(w + 26), s16(w + 14, n), s32(w + 20, faehig_);
    if (!ruf1((59 + n + 1) / 2 * 2 + 4, &st)) return false;
    if (st != kMehr) return abgelehnt_ = st, scheitere(st ? Lage::Anmeldung : Lage::Kaputt);
    sitzung_ = l16(p_ + 28);
    w = anfang1(Sitzung1, 12), worte(w);
    if (!(n = zweiterBrief(p_ + kKopf1, n_ - kKopf1, z, w + 26, basis))) return scheitere(Lage::Kaputt);
    s16(w + 14, n), s32(w + 20, faehig_), n = (59 + n + 1) / 2 * 2 + 4;
  } else {  // Nachweis ohne Umschlag, ab 61
    const Wer wer(z.nutzer);
    w = anfang1(Sitzung1, 13), worte(w), s32(w + 22, faehig_), n = 61;
    if (modus & 2) {  // sonst will die NAS das Passwort im Klartext: Dann geht nur Gast
      static const uint8_t keine[4] = {};
      uint8_t *lm = w + 28, *a = lm + 24;  // manche wollen das alte Feld nicht leer sehen
      if (art == Art::Alt) ntlmv1(z.passwort, aufgabe, a, basis), memcpy(lm, a, 24), antwortLen_ = 24;
      else {
        const uint32_t in = angaben(a + 16, nullptr, keine, 4);
        ntlmv2(wer, z.passwort, aufgabe, a + 16, in, a, basis, lm), antwortLen_ = 16 + in;
      }
      s16(w + 14, 24), s16(w + 16, antwortLen_), memcpy(antwort_, a, antwortLen_), n += 24 + antwortLen_;
    } else if (*z.nutzer) return scheitere(Lage::Klartext);
    n = (n + 1) / 2 * 2;
    uint8_t* k = s_ + 4;
    n += weit(wer.nutzer, k + n, 128) + 2, n += weit(wer.bereich, k + n, 128) + 2, n += 4;
  }
  ersteNr_ = nr_;
  if (!ruf1(n, &st, 3)) return false;
  if (st) return abgelehnt_ = st, scheitere(Lage::Anmeldung);
  sitzung_ = l16(p_ + 28);
  if (modus & 8 && !(p_[kKopf1 + 5] & 1)) memcpy(schluessel_, basis, 16), signiert_ = modus & 2;  // nur wo es Pflicht ist, Gäste haben keinen Schlüssel
  return true;
}
bool Smb::eins(const SmbZiel& z, uint16_t port, Art art) {
  uint32_t st;
  trenne();
  lage_ = Lage::Gut, faehig_ = 0, mit1_ = true;
  if (!netz_.verbinde(z.host, port)) return scheitere(Lage::Netz);
  if (port == 139) {  // NetBIOS will vorher wissen, wer wen anruft
    uint8_t* q = s_ + 4;
    memset(s_, 0, 76), s_[0] = 0x81, s_[3] = 68;
    static const char* const namen[] = {"*SMBSERVER      ", "TAFFLYNOS      "};
    for (const char* t : namen) {
      *q++ = 32;
      for (int i = 0; i < 16; ++i) *q++ = static_cast<uint8_t>('A' + (t[i] >> 4)), *q++ = static_cast<uint8_t>('A' + (t[i] & 15));
      ++q;
    }
    uint8_t k[4];
    if (!netz_.schreibe(s_, 72) || !genau(k, 4, static_cast<uint32_t>(plattform::ms()), 5000)) return weg(Lage::Netz);
    if (k[0] != 0x82) return weg(Lage::Alt);
  }
  eins_ = true, antwortLen_ = 0, zeichen_ = art == Art::Brief ? 0xC801 : 0xC001;  // Unicode, neue Fehlernummern, NTLMSSP, lange Namen
  anfang1(Aushandeln1, 0);
  memcpy(s_ + 4 + 35, "\2NT LM 0.12", 12);
  if (!ruf1(47, &st, 0, 8000)) return weg(Lage::Alt);
  const uint8_t* a = p_ + kKopf1 + 1;
  if (st || p_[kKopf1] != 17 || l16(a)) return weg(Lage::Alt);
  const uint8_t modus = a[2];
  const uint32_t kann = l32(a + 19), platz = l32(a + 7), marke = l32(a + 15);
  if (~kann & 0x14) return weg(Lage::Alt);  // ohne Unicode und die Befehle von NT
  faehig_ = kann & (art == Art::Brief ? 0x8000405Cu : 0x405Cu);
  lesen_ = kann & 0x4000 ? 61440 : platz > 16448 ? 16384 : platz > 1088 ? platz - 64 : 0;
  if (!lesen_) return weg(Lage::Kaputt);
  uint8_t aufgabe[8];
  const bool brief = kann >> 31 && art == Art::Brief;
  if (!brief) {
    if (modus & 2 && (a[33] != 8 || n_ < kKopf1 + 45)) return weg(Lage::Kaputt);
    if (modus & 2) memcpy(aufgabe, a + 36, 8);
    zeichen_ = 0xC001;
  }
  if (modus & 8) zeichen_ |= 4;
  if (!anmelden1(z, brief ? nullptr : aufgabe, marke, modus, art)) { const Lage l = lage_; return weg(l); }
  char pfad[160];
  snprintf(pfad, sizeof pfad, "\\\\%s\\%s", z.host, z.freigabe);
  uint8_t* w = anfang1(Baum1, 4);
  w[0] = 0xFF, s16(w + 6, 1);  // ein leeres Passwort, der Pfad liegt ab 44
  uint32_t n = 44;
  if (!(modus & 1) && modus & 2 && !brief && *z.passwort && z.cifs) {  // die NAS fragt das Passwort nicht je Benutzer ab, sondern je Freigabe
    uint8_t basis[16];
    ntlmv1(z.passwort, aufgabe, w + 10, basis), s16(w + 6, 24), n = 68;
  }
  n += weit(pfad, s_ + 4 + n, 330) + 2;
  memcpy(s_ + 4 + n, "?????", 6);
  if (!ruf1(n + 6, &st, 2)) return weg(lage_);
  if (st) return weg(st == kVerboten ? Lage::Verboten : Lage::Freigabe);
  baum_ = l16(p_ + 24) | 0x10000;  // die Null ist hier eine gültige Nummer
  return true;
}
int Smb::lies1(const Datei& d, uint64_t ab, uint8_t* z, uint32_t n) {
  uint32_t st;
  if (n > lesen_) n = lesen_;
  uint8_t* w = anfang1(Lesen1, 12);
  w[0] = 0xFF, memcpy(w + 4, d.id, 2), s32(w + 6, static_cast<uint32_t>(ab)), s16(w + 10, n), s32(w + 20, static_cast<uint32_t>(ab >> 32));
  if (!ruf1(kKopf1 + 27, &st, 12)) return -1;
  if (st == kEnde) return 0;
  const uint8_t* a = p_ + kKopf1 + 1;
  const uint32_t k = st ? 0 : l16(a + 10) | l16(a + 14) << 16, wo = st ? 0 : l16(a + 12);
  if (st || k > n || (k && (wo > n_ || k > n_ - wo))) return scheitere(Lage::Kaputt), -1;
  memcpy(z, p_ + wo, k);
  return static_cast<int>(k);
}
void Smb::sucheZu(uint16_t nummer) {
  uint32_t st;
  if (!da() || !eins_) return;
  const Lage alt = lage_;
  s16(anfang1(SucheZu1, 1), nummer);
  if (ruf1(kKopf1 + 5, &st)) lage_ = alt;
}
bool Smb::Liste::suche(const char* pfad) {
  uint32_t st, n;
  if (!s_.da()) return s_.scheitere(Lage::Netz);
  uint8_t *w = s_.anfang1(Trans1, 15), *q = w + 35;  // ab 68
  if (pfad) {
    n = pfad1(pfad, q + 12, 1800);
    if (!n) return s_.scheitere(Lage::Weg);
    if (n > 2) s16(q + 12 + n, '\\'), n += 2;
    s16(q + 12 + n, '*'), n += 2;
    s16(q, 0x16), s16(q + 2, 1000), s16(q + 4, 6), s16(q + 6, 0x104);  // auch versteckte und Ordner; am Ende von selbst zu
  } else {  // weiter hinter dem letzten Namen
    n = l32(p_ + zuletzt_ + 60);
    if (n > 1000) return s_.scheitere(Lage::Kaputt);
    s16(q, nummer_), s16(q + 2, 1000), s16(q + 4, 0x104), s32(q + 6, l32(p_ + zuletzt_ + 4)), s16(q + 10, 6), memcpy(q + 12, p_ + zuletzt_ + 94, n);
  }
  n += 14;
  s16(w, n), s16(w + 4, 10), s16(w + 6, 16384), s16(w + 18, n), s16(w + 20, 68), s16(w + 24, 68 + n), w[26] = 1, w[28] = pfad ? 1 : 2;
  const uint32_t ab = static_cast<uint32_t>(plattform::ms());
  if (!s_.ruf1(68 + n, &st)) return false;
  n_ = ab_ = 0;
  if (st == kKeineMehr || st == kNichts) { sucht_ = false, ende_ = true, s_.lage_ = Lage::Gut; return pfad; }
  if (st) return s_.scheitere(pfad ? Lage::Weg : Lage::Kaputt);
  if (!p_) p_ = new uint8_t[32768];
  uint8_t kopf[10] = {};
  for (bool erst = true;; erst = false) {  // eine lange Antwort kommt in Stücken
    const uint8_t* a = s_.p_ + kKopf1 + 1;
    if (s_.p_[kKopf1] < 10) return s_.weg(Lage::Kaputt);
    const uint32_t alles = l16(a + 2), pn = l16(a + 6), po = l16(a + 8), dn = l16(a + 12), dof = l16(a + 14), wo = l16(a + 16), muss = pfad ? 10 : 8;
    if (po + pn > s_.n_ || dof + dn > s_.n_ || wo != n_ || wo + dn > 32768 || (erst && pn < muss) || (!erst && !dn)) return s_.weg(Lage::Kaputt);
    if (erst) memcpy(kopf, s_.p_ + po, muss);
    memcpy(p_ + n_, s_.p_ + dof, dn), n_ += dn;
    if (n_ >= alles) break;
    --s_.nr_;
    const bool g = s_.empfange(&st, ab, 15000);
    ++s_.nr_;
    if (!g) return false;
    if (st) return s_.weg(Lage::Kaputt);
  }
  const uint8_t* k = pfad ? kopf + 2 : kopf;
  if (pfad) nummer_ = static_cast<uint16_t>(l16(kopf));
  zahl_ = l16(k), sucht_ = !l16(k + 2);
  if (!zahl_) n_ = 0;
  // Kommt derselbe Schwung noch einmal, versteht die NAS das Weiterblättern nicht: lieber aufhören als ewig lesen
  uint32_t h = 2166136261u;
  for (uint32_t i = 0; i < n_; ++i) h = (h ^ p_[i]) * 16777619u;
  if (n_ && !pfad && h == spur_) return s_.weg(Lage::Kaputt);
  spur_ = h, s_.lage_ = Lage::Gut;
  return true;
}
bool Smb::oeffne(const char* pfad, Datei* d, bool ordner) {
  uint32_t st;
  d->offen = false;
  if (!da()) return scheitere(Lage::Netz);
  if (eins_ && ordner) {  // nur nachsehen, ob er da ist, so wie beim Einlesen
    Liste l(*this);
    return l.suche(pfad);
  }
  if (eins_) {
    uint8_t* w = anfang1(Oeffnen1, 24);
    const uint32_t n = pfad1(pfad, w + 51, 1800);  // ab 84
    if (!n) return scheitere(Lage::Weg);
    w[0] = 0xFF, s16(w + 5, n), s32(w + 15, 0x00120089), s32(w + 31, 7), s32(w + 35, 1), s32(w + 39, 0x40), s32(w + 43, 2);
    if (!ruf1(84 + n + 2, &st, 34)) return false;
    if (st) return scheitere(Lage::Weg);
    const uint8_t* a = p_ + kKopf1 + 1;
    d->groesse = l64(a + 55), memcpy(d->id, a + 5, 2), d->offen = true, lage_ = Lage::Gut;
    return true;
  }
  uint8_t* b = anfang(Oeffnen, 56 + 1600);
  const uint32_t n = weit(pfad, b + 56, 1600);
  if (*pfad && !n) return scheitere(Lage::Weg);
  for (uint32_t i = 0; i < n; i += 2) if (l16(b + 56 + i) == '/') b[56 + i] = '\\';
  s16(b, 57), s32(b + 4, 2), s32(b + 24, ordner ? 0x00100081 : 0x00120089), s32(b + 32, 7), s32(b + 36, 1), s32(b + 40, ordner ? 1 : 0x40), s16(b + 44, kKopf + 56), s16(b + 46, n);
  if (!ruf(56 + (n ? n : 1), &st)) return false;
  if (st) return scheitere(Lage::Weg);
  if (n_ < kKopf + 80) return scheitere(Lage::Kaputt);
  d->groesse = l64(p_ + kKopf + 48), memcpy(d->id, p_ + kKopf + 64, 16), d->offen = true, lage_ = Lage::Gut;
  return true;
}
int Smb::lies(Datei& d, uint64_t ab, void* z, uint32_t n) {
  uint32_t st, da_ = 0;
  if (!d.offen || !da()) return scheitere(Lage::Netz), -1;
  while (da_ < n && ab < d.groesse) {
    if (eins_) {
      const int k = lies1(d, ab, static_cast<uint8_t*>(z) + da_, n - da_);
      if (k < 0) return -1;
      if (!k) break;
      da_ += static_cast<uint32_t>(k), ab += static_cast<uint32_t>(k);
      continue;
    }
    const uint32_t will = n - da_ < lesen_ ? n - da_ : lesen_;
    uint8_t* b = anfang(Lesen, 49);
    s16(b, 49), b[2] = 0x50, s32(b + 4, will), s64(b + 8, ab), memcpy(b + 16, d.id, 16);
    if (!ruf(49, &st)) return -1;
    if (st == kEnde) break;
    const uint32_t wo = p_[kKopf + 2], k = n_ >= kKopf + 16 ? l32(p_ + kKopf + 4) : 0;
    if (st || !k || k > will || wo > n_ || k > n_ - wo) return scheitere(Lage::Kaputt), -1;
    memcpy(static_cast<uint8_t*>(z) + da_, p_ + wo, k), da_ += k, ab += k;
  }
  return static_cast<int>(da_);
}
void Smb::schliesse(Datei& d) {
  uint32_t st;
  if (!d.offen) return;
  d.offen = false;
  if (!da()) return;
  const Lage alt = lage_;
  if (eins_) {
    uint8_t* w = anfang1(Zu1, 3);
    memcpy(w, d.id, 2), s32(w + 2, 0xFFFFFFFF);
    if (ruf1(kKopf1 + 9, &st)) lage_ = alt;
    return;
  }
  uint8_t* b = anfang(Schliessen, 24);
  s16(b, 24), memcpy(b + 8, d.id, 16);
  if (ruf(24, &st)) lage_ = alt;
}
bool Smb::Liste::naechster(Eintrag* e) {
  while (!ende_) {
    if (ab_ >= n_ && s_.eins_) {
      if (!sucht_ || !suche(nullptr)) { ende_ = true; if (!sucht_ && s_.da()) s_.lage_ = Lage::Gut; return false; }
      continue;
    }
    if (ab_ >= n_) {
      uint32_t st;
      if (!d_.offen || !s_.da()) { ende_ = true; return s_.scheitere(Lage::Netz); }
      uint8_t* b = s_.anfang(Ordner, 34);
      s16(b, 33), b[2] = 1, b[3] = erstes_, memcpy(b + 8, d_.id, 16), s16(b + 24, kKopf + 32), s16(b + 26, 2), s32(b + 28, s_.lesen_ < 32768 ? s_.lesen_ : 32768), b[32] = '*';
      erstes_ = false;
      if (!s_.ruf(34, &st)) { ende_ = true; return false; }
      if (st == kKeineMehr || st == 0xC000000F) { ende_ = true, s_.lage_ = Lage::Gut; return false; }
      const uint32_t wo = l16(s_.p_ + kKopf + 2), n = s_.n_ >= kKopf + 8 ? l32(s_.p_ + kKopf + 4) : 0;
      if (st || n < 64 || n > 32768 || wo > s_.n_ || n > s_.n_ - wo) { ende_ = true; return s_.scheitere(Lage::Kaputt); }
      if (!p_) p_ = new uint8_t[32768];
      memcpy(p_, s_.p_ + wo, n), n_ = n, ab_ = 0;
    }
    const uint8_t* f = p_ + ab_;
    const uint32_t rest = n_ - ab_;
    const uint32_t kopf = s_.eins_ ? 94 : 64;  // vorn gleich, SMB 1 legt noch den kurzen Namen dazu
    if (rest < kopf) { ende_ = true; return s_.scheitere(Lage::Kaputt); }
    const uint32_t weiter = l32(f);
    uint32_t l = l32(f + 60);
    if (l > rest - kopf || (weiter && (weiter < kopf || weiter > rest))) { ende_ = true; return s_.scheitere(Lage::Kaputt); }
    zuletzt_ = ab_, ab_ = weiter ? ab_ + weiter : n_;
    if (s_.eins_) {
      if (zahl_ < 2) ab_ = n_; else --zahl_;
      while (l > 1 && !l16(f + kopf + l - 2)) l -= 2;
    }
    if (!schmal(f + kopf, l, e->name, sizeof e->name) || !strcmp(e->name, ".") || !strcmp(e->name, "..")) continue;
    e->groesse = l64(f + 40), e->zeit = l64(f + 24), e->ordner = l32(f + 56) & 0x10;
    if (l32(f + 56) & 0x400) continue;  // Verweise könnten im Kreis führen
    s_.lage_ = Lage::Gut;
    return true;
  }
  return false;
}
