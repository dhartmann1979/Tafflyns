// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
#include "guss.h"

#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static const char kLeitung[] = "urn:x-cast:com.google.cast.tp.connection", kPuls[] = "urn:x-cast:com.google.cast.tp.heartbeat", kGeraet[] = "urn:x-cast:com.google.cast.receiver", kMedien[] = "urn:x-cast:com.google.cast.media";
static const char kApp[] = "CC1AD845";  // der Medienspieler, den jedes Gerät mitbringt

static int tausendstel(Json j) {  // „0.35“ -> 350. Für Lautstärke und Zeit
  char z[24];
  if (!j || !j.roh(z, sizeof z)) return 0;
  int v = 0, k = 0;
  bool komma = false;
  for (const char* p = z; *p && k < 3; ++p) {
    if (*p == '.') komma = true;
    else if (*p < '0' || *p > '9') break;
    else if (v < 100000000) v = v * 10 + *p - '0', k += komma;
  }
  for (; k < 3; ++k) v = v < 2000000 ? v * 10 : v;
  return v;
}

void Guss::auflegen() { netz_.trenne(); offen_ = abonniert_ = false; ip_[0] = app_[0] = weg_[0] = 0; sitzung_ = 0; }
void Guss::ruhe() { if (offen_ && plattform::ms() - zuletzt_ > 12000) auflegen(); }

bool Guss::raus(const char* raum, const char* ziel, const char* text) {
  uint8_t k[260];
  size_t n = 4;
  auto feld = [&](int nr, const char* t) { const size_t l = strlen(t); k[n++] = static_cast<uint8_t>(nr << 3 | 2), k[n++] = static_cast<uint8_t>(l), memcpy(k + n, t, l), n += l; };
  k[n++] = 1 << 3, k[n++] = 0;
  feld(2, "tafflynos"), feld(3, ziel), feld(4, raum);  // zusammen weit unter 128 Zeichen je Feld
  k[n++] = 5 << 3, k[n++] = 0, k[n++] = 6 << 3 | 2;
  const size_t l = strlen(text);
  for (size_t v = l; ; v >>= 7) { k[n++] = static_cast<uint8_t>(v > 127 ? (v & 127) | 128 : v); if (v <= 127) break; }
  const size_t alle = n - 4 + l;
  for (int i = 0; i < 4; ++i) k[i] = static_cast<uint8_t>(alle >> (24 - 8 * i));
  if (!tls_.schreibe(k, static_cast<int>(n))) return false;
  for (size_t o = 0; o < l; o += 4096) if (!tls_.schreibe(reinterpret_cast<const uint8_t*>(text) + o, static_cast<int>(l - o > 4096 ? 4096 : l - o))) return false;
  return true;
}

bool Guss::lies(uint32_t frist) {
  const unsigned long ab = plattform::ms();
  size_t da = 0, soll = 4;
  uint32_t weg = 0;
  bool kopf = true;
  while (plattform::ms() - ab < frist) {
    uint8_t* z = reinterpret_cast<uint8_t*>(p_) + da;
    uint8_t verwerfen[256];
    const int m = weg ? tls_.lies(verwerfen, static_cast<int>(weg > sizeof verwerfen ? sizeof verwerfen : weg)) : tls_.lies(z, static_cast<int>(soll - da > 4096 ? 4096 : soll - da));
    if (m <= 0) { if (!tls_.verbunden()) return auflegen(), false; plattform::warte(5); continue; }
    if (weg) { weg -= static_cast<uint32_t>(m); if (!weg) kopf = true, da = 0, soll = 4; continue; }
    da += static_cast<size_t>(m);
    if (da < soll) continue;
    const uint8_t* q = reinterpret_cast<uint8_t*>(p_);
    if (kopf) {
      const uint32_t l = static_cast<uint32_t>(q[0]) << 24 | static_cast<uint32_t>(q[1]) << 16 | static_cast<uint32_t>(q[2]) << 8 | q[3];
      kopf = false, da = 0, soll = l;
      if (!l) kopf = true, soll = 4;
      if (l >= kMax) weg = l;  // zu groß: übergehen
      continue;
    }
    // Felder: 2 Absender, 4 Raum, 6 Text
    const char *raum = "", *text = "";
    size_t rn = 0, tn = 0;
    for (size_t i = 0; i < soll;) {
      const uint8_t art = q[i++];
      size_t v = 0;
      for (int s = 0; i < soll && s < 35; s += 7) { const uint8_t c = q[i++]; v |= static_cast<size_t>(c & 127) << s; if (c < 128) break; }
      if ((art & 7) == 0) continue;
      if ((art & 7) != 2 || v > soll - i) break;
      if (art >> 3 == 4) raum = p_ + i, rn = v;
      if (art >> 3 == 6) text = p_ + i, tn = v;
      i += v;
    }
    const bool puls = rn == sizeof kPuls - 1 && !memcmp(raum, kPuls, rn), zu = rn == sizeof kLeitung - 1 && !memcmp(raum, kLeitung, rn);
    if (tn) p_[static_cast<size_t>(text - p_) + tn] = 0;  // Der Puffer ist ein Byte größer
    da = 0, soll = 4, kopf = true;
    if (!tn) continue;
    if (puls) { if (strstr(text, "PING") && !raus(kPuls, "receiver-0", "{\"type\":\"PONG\"}")) return false; continue; }
    if (zu) { if (strstr(text, "CLOSE")) abonniert_ = false, weg_[0] = 0; continue; }
    t_ = text;
    return true;
  }
  return false;
}

bool Guss::frage(const char* raum, const char* ziel, const char* form, ...) {  // form beginnt nach „{"requestId":…,“
  va_list l;
  va_start(l, form);
  int n = snprintf(a_, kMax, "{\"requestId\":%u,", static_cast<unsigned>(++nr_));
  n += vsnprintf(a_ + n, kMax - static_cast<size_t>(n), form, l);
  va_end(l);
  if (n >= static_cast<int>(kMax) || !raus(raum, ziel, a_)) return false;
  zuletzt_ = plattform::ms();
  const unsigned long ab = plattform::ms();
  while (plattform::ms() - ab < 6000 && lies(6000)) if (Json(t_)["requestId"].zahl() == static_cast<int>(nr_)) return true;
  return false;
}

bool Guss::verbinde(const char* ip) {
  if (!p_) p_ = new char[kMax + 1], a_ = p_ ? new char[kMax] : nullptr;
  if (!a_) return false;
  if (offen_ && !strcmp(ip, ip_) && tls_.verbunden()) return true;
  auflegen();
  char h[24];
  strcpy(h, ip);
  uint16_t port = 8009;
  if (char* d = strchr(h, ':')) port = static_cast<uint16_t>(atoi(d + 1)), *d = 0;
  if (!netz_.verbinde(h, port)) return false;
  tls_.jeder();  // Diese Geräte weisen sich mit einem selbst gemachten Zertifikat aus
  if (!tls_.beginne(h, plattform::uhrzeit())) return auflegen(), false;
  for (const unsigned long ab = plattform::ms(); !tls_.bereit(); plattform::warte(5)) if (!tls_.verbunden() || plattform::ms() - ab > 6000) return auflegen(), false;
  offen_ = true;
  strcpy(ip_, ip);
  zuletzt_ = plattform::ms();
  return raus(kLeitung, "receiver-0", "{\"type\":\"CONNECT\"}") || (auflegen(), false);
}

static void merkeApp(Json st, char* app, size_t am, char* weg, size_t wm, int* laut, bool* stumm) {
  app[0] = weg[0] = 0;
  st["applications"][0]["appId"].text(app, am);
  st["applications"][0]["transportId"].text(weg, wm);
  *laut = (tausendstel(st["volume"]["level"]) + 5) / 10;
  *stumm = st["volume"]["muted"].ist("true") || st["volume"]["muted"].art() == 't';
}
bool Guss::empfaenger() {
  char vorher[sizeof weg_];
  strcpy(vorher, weg_);
  if (!frage(kGeraet, "receiver-0", "\"type\":\"GET_STATUS\"}")) return false;
  merkeApp(Json(t_)["status"], app_, sizeof app_, weg_, sizeof weg_, &laut_, &stumm_);
  if (strcmp(vorher, weg_)) abonniert_ = false, sitzung_ = 0;
  return true;
}
bool Guss::medien() {
  sitzung_ = 0;
  if (!weg_[0]) return false;
  if (!abonniert_) { if (!raus(kLeitung, weg_, "{\"type\":\"CONNECT\"}")) return false; abonniert_ = true; }
  if (!frage(kMedien, weg_, "\"type\":\"GET_STATUS\"}")) return false;
  sitzung_ = Json(t_)["status"][0]["mediaSessionId"].zahl();
  return true;
}
bool Guss::starte() {
  if (!empfaenger()) return false;
  if (strcmp(app_, kApp)) {
    if (!frage(kGeraet, "receiver-0", "\"type\":\"LAUNCH\",\"appId\":\"%s\"}", kApp)) return false;
    for (int i = 0; i < 20 && strcmp(app_, kApp); ++i) { if (i) plattform::warte(250); if (!empfaenger()) return false; }
    if (strcmp(app_, kApp)) return false;
  }
  if (!abonniert_) { if (!raus(kLeitung, weg_, "{\"type\":\"CONNECT\"}")) return false; abonniert_ = true; }
  return true;
}

bool Guss::schaue(const char* ip, Box& b, BoxStand& s) {
  using L = BoxStand::Lage;
  if (!verbinde(ip) || !empfaenger()) return s.lage = L::Unbekannt, false;
  b.laut = laut_, b.stumm = stumm_;
  s.titel[0] = s.kuenstler[0] = s.album[0] = s.bild[0] = s.quelle[0] = s.lied[0] = 0;
  s.dauer = s.stelle = s.nr = s.von = 0, s.schlange = s.zufall = s.wieder = false, s.lage = L::Aus;
  if (!medien() || !sitzung_) return true;
  const Json m = Json(t_)["status"][0], d = m["media"], w = d["metadata"];
  char z[24] = "";
  m["playerState"].text(z, sizeof z);
  s.lage = !strcmp(z, "PLAYING") ? L::Spielt : !strcmp(z, "BUFFERING") || !strcmp(z, "LOADING") ? L::Laedt : !strcmp(z, "PAUSED") ? L::Pause : L::Aus;
  s.stelle = tausendstel(m["currentTime"]) / 1000, s.dauer = tausendstel(d["duration"]) / 1000;
  w["title"].text(s.titel, sizeof s.titel), w["artist"].text(s.kuenstler, sizeof s.kuenstler), w["albumName"].text(s.album, sizeof s.album), w["images"][0]["url"].text(s.bild, sizeof s.bild);
  char u[160] = "";
  d["contentId"].text(u, sizeof u), lied(s.lied, u);
  char art[12] = "";
  d["streamType"].text(art, sizeof art);
  if (!strcmp(art, "LIVE")) strcpy(s.quelle, s.titel), s.titel[0] = 0, s.dauer = 0;
  s.schlange = !strcmp(app_, kApp) && s.dauer;
  char r[24] = "";
  m["repeatMode"].text(r, sizeof r);
  s.wieder = !strncmp(r, "REPEAT_ALL", 10), s.zufall = !strcmp(r, "REPEAT_ALL_AND_SHUFFLE");
  return true;
}
bool Guss::laut(const char* ip, int v) { return verbinde(ip) && frage(kGeraet, "receiver-0", "\"type\":\"SET_VOLUME\",\"volume\":{\"level\":%d.%02d}}", v / 100, v % 100); }
bool Guss::stumm(const char* ip, bool an) { return verbinde(ip) && frage(kGeraet, "receiver-0", "\"type\":\"SET_VOLUME\",\"volume\":{\"muted\":%s}}", an ? "true" : "false"); }
bool Guss::tu(const char* ip, const char* was) { return verbinde(ip) && empfaenger() && medien() && sitzung_ && frage(kMedien, weg_, "\"type\":\"%s\",\"mediaSessionId\":%d}", was, sitzung_); }
bool Guss::springe(const char* ip, int s) { return verbinde(ip) && empfaenger() && medien() && sitzung_ && frage(kMedien, weg_, "\"type\":\"SEEK\",\"mediaSessionId\":%d,\"currentTime\":%d}", sitzung_, s); }
bool Guss::weiter(const char* ip, int k) { return verbinde(ip) && empfaenger() && medien() && sitzung_ && frage(kMedien, weg_, "\"type\":\"QUEUE_UPDATE\",\"mediaSessionId\":%d,\"jump\":%d}", sitzung_, k < 0 ? -1 : 1); }
bool Guss::modus(const char* ip, bool zufall, bool wieder) {
  return verbinde(ip) && empfaenger() && medien() && sitzung_ && frage(kMedien, weg_, "\"type\":\"QUEUE_UPDATE\",\"mediaSessionId\":%d,\"repeatMode\":\"%s\",\"shuffle\":%s}", sitzung_, wieder ? zufall ? "REPEAT_ALL_AND_SHUFFLE" : "REPEAT_ALL" : "REPEAT_OFF", zufall ? "true" : "false");
}

// Lange Aufträge entstehen hinten im Empfangspuffer: Beim Senden steht dort nichts Wichtiges
bool Guss::teil(const char* form, ...) {
  va_list l;
  va_start(l, form);
  const int k = vsnprintf(p_ + n_, kMax - n_, form, l);
  va_end(l);
  if (k < 0 || n_ + static_cast<size_t>(k) >= kMax) return false;
  n_ += static_cast<size_t>(k);
  return true;
}
void Guss::eintrag(const BoxTitel& t) {
  auto text = [&](const char* name, const char* w) { if (*w) teil(",\"%s\":", name), n_ = jsonText(p_, n_, kMax, w); };
  teil("{\"autoplay\":true,\"preloadTime\":10,\"media\":{\"streamType\":\"BUFFERED\",\"contentType\":\"%s\"", t.art);
  text("contentId", t.url);
  teil(",\"metadata\":{\"metadataType\":3");
  text("title", t.titel), text("artist", t.kuenstler), text("albumName", t.album);
  if (t.bild[0]) teil(",\"images\":[{\"url\":\"%s\"}]", t.bild);
  teil("}}}");
}
bool Guss::lade(const char* ip, const BoxTitel* t, int n, int start) {
  if (!verbinde(ip) || !starte()) return false;
  n_ = 0;
  int k = 0;
  for (; k < n && n_ + 1600 < kMax; ++k) { if (k) teil(","); eintrag(t[k]); }
  if (start >= k) return false;
  return frage(kMedien, weg_, "\"type\":\"QUEUE_LOAD\",\"repeatMode\":\"REPEAT_OFF\",\"startIndex\":%d,\"items\":[%s]}", start, p_);
}
bool Guss::dahinter(const char* ip, const BoxTitel* t, int n) {
  if (!verbinde(ip) || !empfaenger() || !medien() || !sitzung_) return false;
  n_ = 0;
  for (int k = 0; k < n && n_ + 1600 < kMax; ++k) { if (k) teil(","); eintrag(t[k]); }
  return frage(kMedien, weg_, "\"type\":\"QUEUE_INSERT\",\"mediaSessionId\":%d,\"items\":[%s]}", sitzung_, p_);
}
bool Guss::sender(const char* ip, const char* name, const char* url, const char* logo) {
  if (!verbinde(ip) || !starte()) return false;
  n_ = 0;
  teil("{\"streamType\":\"LIVE\",\"contentType\":\"%s\",\"contentId\":", strstr(url, "aac") ? "audio/aac" : "audio/mpeg"), n_ = jsonText(p_, n_, kMax, url);
  teil(",\"metadata\":{\"metadataType\":0,\"title\":"), n_ = jsonText(p_, n_, kMax, name);
  if (*logo) teil(",\"images\":[{\"url\":"), n_ = jsonText(p_, n_, kMax, logo), teil("}]");
  return teil("}}") && frage(kMedien, weg_, "\"type\":\"LOAD\",\"autoplay\":true,\"media\":%s}", p_);
}

bool Guss::ansage(const char* ip, const char* url, unsigned dauer, int v) {
  if (!verbinde(ip) || !empfaenger()) return false;
  const int war = laut_;
  const bool still = stumm_;
  if (v) laut(ip, v);
  if (still) stumm(ip, false);
  bool gut = starte() && frage(kMedien, weg_, "\"type\":\"LOAD\",\"autoplay\":true,\"media\":{\"streamType\":\"BUFFERED\",\"contentType\":\"audio/wav\",\"contentId\":\"%s\",\"metadata\":{\"metadataType\":0,\"title\":\"Ansage\"}}}", url);
  gut = gut && !strstr(t_, "LOAD_FAILED") && !strstr(t_, "LOAD_CANCELLED");
  bool an = false;
  for (const unsigned long ab = plattform::ms(); gut && plattform::ms() - ab < dauer + 8000;) {
    plattform::warte(400);
    if (!medien() && !offen_) break;
    char z[24] = "";
    if (sitzung_) Json(t_)["status"][0]["playerState"].text(z, sizeof z);
    if (!strcmp(z, "PLAYING")) an = true;
    else if ((!z[0] || !strcmp(z, "IDLE")) && (an || plattform::ms() - ab > 5000)) break;
  }
  if (v && war >= 0) laut(ip, war);
  if (still) stumm(ip, true);
  return gut;
}

// ---------------------------------------------------------------- Suche
// Eine Frage: _googlecast._tcp.local, Art PTR, Antwort bitte an den Frager
const uint8_t Guss::kFrage[40] = {0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 11, '_', 'g', 'o', 'o', 'g', 'l', 'e', 'c', 'a', 's', 't', 4, '_', 't', 'c', 'p', 5, 'l', 'o', 'c', 'a', 'l', 0, 0, 12, 0x80, 1};
static size_t namen(const uint8_t* p, size_t n, size_t i, char* z, size_t max) {  // Name ab i lesen, gibt die Stelle dahinter zurück. 0: kaputt
  size_t ende = 0, k = 0;
  for (int spruenge = 0; i < n;) {
    const uint8_t l = p[i];
    if (l >= 0xC0) {
      if (i + 1 >= n || ++spruenge > 20) return 0;
      if (!ende) ende = i + 2;
      i = static_cast<size_t>(l & 0x3F) << 8 | p[i + 1];
      continue;
    }
    if (!l) return z[k] = 0, ende ? ende : i + 1;
    if (l > 63 || i + 1 + l > n || k + l + 2 > max) return 0;
    memcpy(z + k, p + i + 1, l), k += l, z[k++] = '.', i += 1u + l;
  }
  return 0;
}
int Guss::finde(const uint8_t* p, size_t n, const char* ip, Box* z, int hoechstens) {
  if (n < 12 || !(p[2] & 0x80)) return 0;
  struct { char name[160]; Box b; int port; } d[8];
  int k = 0;
  char w[256];
  size_t i = 12;
  for (int f = p[4] << 8 | p[5]; f > 0; --f) if (!(i = namen(p, n, i, w, sizeof w)) || (i += 4) > n) return 0;
  for (int f = (p[6] << 8 | p[7]) + (p[8] << 8 | p[9]) + (p[10] << 8 | p[11]); f > 0; --f) {
    if (!(i = namen(p, n, i, w, sizeof w)) || i + 10 > n) break;
    const int art = p[i] << 8 | p[i + 1];
    const size_t l = static_cast<size_t>(p[i + 8]) << 8 | p[i + 9], a = i += 10;
    if ((i += l) > n) break;
    if ((art != 16 && art != 33) || !strstr(w, "._googlecast._tcp.") || strlen(w) >= sizeof d[0].name) continue;
    int x = 0;
    while (x < k && strcmp(d[x].name, w)) ++x;
    if (x == 8) continue;
    if (x == k) ++k, strcpy(d[x].name, w), d[x].b = Box(), d[x].port = 0;
    if (art == 33 && l > 6) d[x].port = p[a + 4] << 8 | p[a + 5];
    if (art == 16) for (size_t o = a; o < i; o += 1u + p[o]) {
      const size_t m = p[o];
      if (m < 4 || o + 1 + m > i || p[o + 3] != '=') continue;
      const char* t = reinterpret_cast<const char*>(p) + o + 1;
      Box& b = d[x].b;
      if (!memcmp(t, "fn", 2)) { size_t c = m - 3 < sizeof b.name ? m - 3 : sizeof b.name - 1; while (c < m - 3 && c && (static_cast<uint8_t>(t[3 + c]) & 0xC0) == 0x80) --c; memcpy(b.name, t + 3, c), b.name[c] = 0; }
      if (!memcmp(t, "id", 2) && m - 3 < sizeof b.id - 2) memcpy(b.id, "g-", 2), memcpy(b.id + 2, t + 3, m - 3), b.id[m - 1] = 0;
    }
  }
  int g = 0;
  for (int x = 0; x < k && g < hoechstens; ++x) {
    Box& b = d[x].b;
    bool rein = b.id[0] && b.name[0] && d[x].port;
    for (const char* q = b.id; *q; ++q) rein = rein && ((*q >= '0' && *q <= '9') || (*q >= 'a' && *q <= 'z') || (*q >= 'A' && *q <= 'Z') || *q == '-');
    if (!rein) continue;
    snprintf(b.ip, sizeof b.ip, "%.15s:%d", ip, d[x].port), strcpy(b.chef, b.id), b.typ = Box::kGoogle, z[g++] = b;
  }
  return g;
}
