// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
#include "google.h"

#include <stdio.h>
#include <string.h>

const char* Google::dienst = "embeddedassistant.googleapis.com";
const char* Google::anmeldung = "https://oauth2.googleapis.com/token";

// ---------------------------------------------------------------- Zugang
static size_t feld(char* z, size_t n, size_t max, const char* name, const char* wert) {
  n += static_cast<size_t>(snprintf(z + n, n < max ? max - n : 0, "%s%s=", n ? "&" : "", name));
  for (; *wert && n + 4 < max; ++wert) {
    const char c = *wert;
    if ((c >= '0' && c <= '9') || ((c | 32) >= 'a' && (c | 32) <= 'z') || strchr("-_.~", c)) z[n++] = c;
    else n += static_cast<size_t>(snprintf(z + n, max - n, "%%%02X", static_cast<uint8_t>(c)));
  }
  z[n < max ? n : max - 1] = 0;
  return n;
}
int Google::hole(const char* felder, char* p, size_t max) {
  const Http::Teil t{felder, strlen(felder)};
  size_t n;
  const int s = http_.ruf("POST", anmeldung, "Content-Type: application/x-www-form-urlencoded\r\n", &t, 1, p, max, &n, 15000);
  if (s != 200) return s == 400 ? 401 : s;
  const Json j(p);
  if (!j["access_token"].text(marke_, sizeof marke_)) return marke_[0] = 0, 1;
  if (j["refresh_token"]) j["refresh_token"].text(dauer, sizeof dauer);
  bis_ = plattform::uhrzeit() + 3000;
  return 200;
}
int Google::tausche(const char* code, char* p, size_t max) {
  static char f[1400];
  size_t n = feld(f, 0, sizeof f, "client_id", id);
  n = feld(f, n, sizeof f, "client_secret", geheim), n = feld(f, n, sizeof f, "code", code);
  n = feld(f, n, sizeof f, "redirect_uri", kZurueck), feld(f, n, sizeof f, "grant_type", "authorization_code");
  dauer[0] = 0;
  const int s = hole(f, p, max);
  return s == 200 && !dauer[0] ? 1 : s;
}

// ---------------------------------------------------------------- Protobuf, nur Text, Zahl und Verschachteltes
struct Bau {
  uint8_t d[1200];
  size_t n = 0;
  void b(uint32_t v) { if (n < sizeof d) d[n] = static_cast<uint8_t>(v); ++n; }
  void zahl(uint32_t v) { for (; v > 127; v >>= 7) b(v | 128); b(v); }
  void z(uint32_t f, uint32_t v) { zahl(f << 3), zahl(v); }
  void t(uint32_t f, const void* p, size_t l) { zahl(f << 3 | 2), zahl(static_cast<uint32_t>(l)); for (size_t i = 0; i < l; ++i) b(static_cast<const uint8_t*>(p)[i]); }
  void t(uint32_t f, const char* s) { t(f, s, strlen(s)); }
  void t(uint32_t f, const Bau& u) { t(f, u.d, u.n); }
};
struct Leser {
  const uint8_t* p; const uint8_t* e;
  uint32_t feld = 0; const uint8_t* d = nullptr; size_t n = 0;
  bool zahl(uint64_t& v) { v = 0; for (int s = 0; p < e && s < 64; s += 7) { const uint8_t c = *p++; v |= static_cast<uint64_t>(c & 127) << s; if (c < 128) return true; } return false; }
  bool weiter() {
    uint64_t k, l;
    if (p >= e || !zahl(k)) return false;
    feld = static_cast<uint32_t>(k >> 3), d = nullptr, n = 0;
    switch (k & 7) {
      case 0: return zahl(l);
      case 1: if (e - p < 8) return false; p += 8; return true;
      case 5: if (e - p < 4) return false; p += 4; return true;
      case 2: if (!zahl(l) || l > static_cast<uint64_t>(e - p)) return false; d = p, n = static_cast<size_t>(l), p += l; return true;
      default: return false;
    }
  }
};

// Der gezeigte Text steht in der Bildschirm-Antwort (HTML). Fehlt er, bleibt nur der Ton
static void ausHtml(const char* h, size_t n, char* z, size_t max) {
  const char* e = h + n;
  auto suche = [&](const char* p, const char* w) { const size_t l = strlen(w); for (; p + l <= e; ++p) if (!memcmp(p, w, l)) return p; return e; };
  const char* p = suche(h, "show_text_content");
  p = suche(p, ">");
  if (p >= e) return;
  const char* q = suche(++p, "</div>");
  size_t m = 0;
  bool marke = false;
  for (; p < q && m + 1 < max; ++p) {
    if (*p == '<') { marke = true; if (m && z[m - 1] != ' ') z[m++] = ' '; continue; }
    if (*p == '>' && marke) { marke = false; continue; }
    if (marke) continue;
    if (*p == '&') {
      static const struct { const char* n; char c; } k[] = {{"&amp;", '&'}, {"&quot;", '"'}, {"&#39;", '\''}, {"&nbsp;", ' '}, {"&lt;", '<'}, {"&gt;", '>'}};
      bool gut = false;
      for (const auto& x : k) if (static_cast<size_t>(q - p) >= strlen(x.n) && !memcmp(p, x.n, strlen(x.n))) { z[m++] = x.c, p += strlen(x.n) - 1, gut = true; break; }
      if (gut) continue;
    }
    if (static_cast<uint8_t>(*p) <= ' ') { if (m && z[m - 1] != ' ') z[m++] = ' '; continue; }
    z[m++] = *p;
  }
  while (m && z[m - 1] == ' ') --m;
  z[m] = 0;
}

// ---------------------------------------------------------------- Aufruf über HTTP/2
bool Google::rahmen(uint8_t art, uint8_t flags, uint32_t strom, const uint8_t* d, size_t n) {
  uint8_t k[9] = {static_cast<uint8_t>(n >> 16), static_cast<uint8_t>(n >> 8), static_cast<uint8_t>(n), art, flags, static_cast<uint8_t>(strom >> 24), static_cast<uint8_t>(strom >> 16), static_cast<uint8_t>(strom >> 8), static_cast<uint8_t>(strom)};
  return tls_.schreibe(k, 9) && (!n || tls_.schreibe(d, static_cast<int>(n)));
}

int Google::frage(const char* satz, char* text, size_t textMax, int16_t* ton, size_t tonMax, size_t* tonN, char* p, size_t max) {
  *tonN = 0, *text = 0;
  if (!da()) return 401;
  if (!marke_[0] || plattform::uhrzeit() >= bis_) {
    static char f[1400];
    size_t n = feld(f, 0, sizeof f, "client_id", id);
    n = feld(f, n, sizeof f, "client_secret", geheim), n = feld(f, n, sizeof f, "refresh_token", dauer), feld(f, n, sizeof f, "grant_type", "refresh_token");
    if (const int s = hole(f, p, max); s != 200) return s;
  }
  static Bau a, b, c;
  a.n = b.n = 0;
  c.n = 0, c.z(1, 1), c.z(2, 16000), c.z(3, 100), b.t(2, c);             // Ton: LINEAR16
  c.n = 0, c.t(2, "de-DE"), c.z(7, 1), b.t(3, c);                         // Deutsch, neues Gespräch
  c.n = 0, c.t(1, "default"), c.t(3, "default"), b.t(4, c);
  b.t(6, satz);
  c.n = 0, c.z(1, 3), b.t(8, c);                                          // auch als Bildschirm-Antwort
  a.t(1, b);
  if (a.n > sizeof a.d) return 1;

  static uint8_t k[1000];
  size_t kn = 0;
  auto kopf = [&](const char* n, const char* w) {  // wörtlich, ohne Tabelle und ohne Huffman
    auto lang = [&](size_t l) { if (l < 127) k[kn++] = static_cast<uint8_t>(l); else { k[kn++] = 127; for (l -= 127; l > 127; l >>= 7) k[kn++] = static_cast<uint8_t>(l | 128); k[kn++] = static_cast<uint8_t>(l); } };
    const size_t nl = strlen(n), wl = strlen(w);
    if (kn + nl + wl + 8 > sizeof k) return;
    k[kn++] = 0x10;  // nie zwischenspeichern
    lang(nl), memcpy(k + kn, n, nl), kn += nl, lang(wl), memcpy(k + kn, w, wl), kn += wl;
  };
  char host[80], bearer[420];
  snprintf(host, sizeof host, "%s", dienst);
  uint16_t port = 443;
  if (char* d = strchr(host, ':')) { *d = 0; port = 0; for (++d; *d; ++d) port = static_cast<uint16_t>(port * 10 + *d - '0'); }
  snprintf(bearer, sizeof bearer, "Bearer %s", marke_);
  kopf(":method", "POST"), kopf(":scheme", "https"), kopf(":authority", host), kopf(":path", "/google.assistant.embedded.v1alpha2.EmbeddedAssistant/Assist");
  kopf("te", "trailers"), kopf("content-type", "application/grpc"), kopf("user-agent", "TafflynOS"), kopf("authorization", bearer);

  struct Zu { Netzleitung& n; ~Zu() { n.trenne(); } } zu{netz_};
  const unsigned long ab = plattform::ms();
  auto zeit = [&] { return plattform::ms() - ab < 20000; };
  if (!netz_.verbinde(host, port) || !tls_.beginne(host, plattform::uhrzeit(), "h2")) return 0;
  while (!tls_.bereit()) { if (!tls_.verbunden() || !zeit()) return 0; plattform::warte(5); }
  static const uint8_t kGruss[] = "PRI * HTTP/2.0\r\n\r\nSM\r\n\r\n";
  static const uint8_t kWahl[] = {0, 2, 0, 0, 0, 0, 0, 4, 0, 0x40, 0, 0}, kFenster[] = {0, 0x3F, 0, 0};  // kein Push, 4 MB Fenster: Quittieren entfällt
  uint8_t g[5] = {0, 0, 0, static_cast<uint8_t>(a.n >> 8), static_cast<uint8_t>(a.n)};
  static uint8_t d[5 + sizeof a.d];
  memcpy(d, g, 5), memcpy(d + 5, a.d, a.n);
  if (!tls_.schreibe(kGruss, 24) || !rahmen(4, 0, 0, kWahl, sizeof kWahl) || !rahmen(8, 0, 0, kFenster, 4) || !rahmen(1, 4, 1, k, kn) || !rahmen(0, 1, 1, d, 5 + a.n)) return 0;

  // Rahmen lesen. Daten sind gRPC-Nachrichten: 1 Byte gepackt, 4 Byte Länge, Inhalt. Eine nach der anderen landet in p
  uint8_t rk[9], e[512], klein[64];
  size_t rn = 0, rest = 0, gelesen = 0, gn = 0, gl = 0;
  uint8_t gk[5];
  bool etwas = false, fertig = false;
  auto nachricht = [&] {
    etwas = true;
    for (Leser l{reinterpret_cast<uint8_t*>(p), reinterpret_cast<uint8_t*>(p) + gl}; l.weiter();) {
      if (!l.d) continue;
      for (Leser u{l.d, l.d + l.n}; u.weiter();) {
        if (l.feld == 3 && u.feld == 1 && u.d) { size_t m = u.n / 2; if (m > tonMax - *tonN) m = tonMax - *tonN; memcpy(ton + *tonN, u.d, m * 2), *tonN += m; }
        if (l.feld == 4 && u.feld == 2 && u.d && !text[0]) ausHtml(reinterpret_cast<const char*>(u.d), u.n, text, textMax);
        if (l.feld == 5 && u.feld == 1 && u.n && u.n < textMax) memcpy(text, u.d, u.n), text[u.n] = 0;
      }
    }
  };
  auto daten = [&](const uint8_t* q, size_t n) {
    while (n) {
      if (gn < 5) { gk[gn++] = *q++, --n; if (gn == 5) { gl = static_cast<size_t>(gk[1]) << 24 | static_cast<size_t>(gk[2]) << 16 | static_cast<size_t>(gk[3]) << 8 | gk[4]; if (gk[0] || gl > max) return false; if (!gl) gn = 0; } continue; }
      size_t m = gl - (gn - 5);
      if (m > n) m = n;
      memcpy(p + gn - 5, q, m), gn += m, q += m, n -= m;
      if (gn - 5 == gl) nachricht(), gn = 0;
    }
    return true;
  };
  size_t auffuellen = 0;
  while (!fertig) {
    const int m = tls_.lies(e, sizeof e);
    if (m <= 0) { if (!tls_.verbunden()) break; if (!zeit()) return 0; plattform::warte(4); continue; }
    for (int i = 0; i < m && !fertig;) {
      if (rn < 9) { rk[rn++] = e[i++]; if (rn < 9) continue; rest = static_cast<size_t>(rk[0]) << 16 | static_cast<size_t>(rk[1]) << 8 | rk[2]; gelesen = auffuellen = 0; }
      else {
        size_t n = static_cast<size_t>(m - i);
        if (n > rest) n = rest;
        if (rk[3] == 0) {
          size_t o = 0;
          if (rk[4] & 8 && !gelesen && n) auffuellen = e[i], o = 1;
          const size_t bis = rest > auffuellen ? rest - auffuellen : 0;
          if (n > o && bis > o && !daten(e + i + o, (n < bis ? n : bis) - o)) return 1;
        } else for (size_t j = 0; j < n && gelesen + j < sizeof klein; ++j) klein[gelesen + j] = e[i + static_cast<int>(j)];
        gelesen += n, rest -= n, i += static_cast<int>(n);
      }
      if (rest) continue;
      rn = 0;
      switch (rk[3]) {
        case 0: case 1: if (rk[4] & 1) fertig = true; break;             // Ende des Stroms
        case 3: case 7: return etwas ? 200 : 503;                        // abgebrochen
        case 4: if (!(rk[4] & 1)) rahmen(4, 1, 0, nullptr, 0); break;
        case 6: if (!(rk[4] & 1) && gelesen == 8) rahmen(6, 1, 0, klein, 8); break;
        default: break;
      }
    }
  }
  // Ohne eine einzige Nachricht hat Google abgelehnt. Meistens ist die Schnittstelle im Projekt nicht eingeschaltet
  return etwas ? 200 : 403;
}

// ---------------------------------------------------------------- Befehl oder Frage?
bool istBefehl(const char* s) {
  char t[402];
  size_t n = 1;
  t[0] = ' ';
  for (; *s && n + 2 < sizeof t; ++s) { const char c = *s; t[n++] = c >= 'A' && c <= 'Z' ? static_cast<char>(c + 32) : strchr(".,!?;:", c) ? ' ' : c; }
  while (n > 1 && t[n - 1] == ' ') --n;
  t[n] = 0;
  auto anfang = [&](const char* w) { size_t i = 1; while (t[i] == ' ') ++i; const char* p = t + i; if (!strncmp(p, "bitte ", 6)) p += 6; return !strncmp(p, w, strlen(w)); };
  auto endet = [&](const char* w) { const size_t l = strlen(w); return n >= l && !strcmp(t + n - l, w); };
  static const char* const kStart[] = {"mach ", "mache ", "schalt", "stell", "dreh", "dimm", "öffne", "schließ", "schliess", "fahr", "start", "stopp", "stop ", "aktivier", "deaktivier", "setz", "reduzier", "erhöh", "saug", "verriegel", "beende"};
  static const char* const kWort[] = {"einschalt", "ausschalt", "anschalt", "abschalt", "anmach", "ausmach", "aufmach", "zumach", "hochfahr", "runterfahr"};
  static const char* const kFrage[] = {"wie ", "was ", "wer ", "wann ", "wo ", "warum ", "wieso ", "welche", "ist ", "sind ", "hast ", "bist ", "gibt "};
  static const char* const kEnde[] = {" an", " aus", " ein", " auf", " zu", " hoch", " runter", " heller", " dunkler", " wärmer", " kälter", " lauter", " leiser"};
  for (const char* w : kStart) if (anfang(w)) return true;
  for (const char* w : kWort) if (strstr(t, w)) return true;
  for (const char* w : kFrage) if (anfang(w)) return false;
  for (const char* w : kEnde) if (endet(w)) return true;
  return false;
}
