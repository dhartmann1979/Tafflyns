// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
#include "streaming.h"

#include <bearssl.h>
#include <stdio.h>
#include <string.h>

const char* const Spotify::kZurueck = "http://127.0.0.1:8099/";
static const char kDienst[] = "https://api.spotify.com/v1";

static bool zeichen(char c) { return (c >= '0' && c <= '9') || ((c | 32) >= 'a' && (c | 32) <= 'z') || c == '-' || c == '_'; }
static void wuerfle(char* z, int n) {  // n Zeichen aus 64
  static const char k[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789-_";
  uint8_t b[64];
  plattform::zufall(b, static_cast<size_t>(n));
  for (int i = 0; i < n; ++i) z[i] = k[b[i] & 63];
  z[n] = 0;
}
// Holt den Wert eines Feldes aus einer Adresse, so verschlüsselt, wie er dasteht
static bool feld(const char* adresse, const char* name, char* z, size_t max) {
  const size_t l = strlen(name);
  for (const char* p = adresse; *p; ++p) {
    if ((*p != '?' && *p != '&') || strncmp(p + 1, name, l) || p[1 + l] != '=') continue;
    size_t n = 0;
    for (p += l + 2; *p && !strchr("&# \r\n", *p); ++p) { if (n + 1 >= max) return false; z[n++] = *p; }
    return z[n] = 0, n != 0;
  }
  return false;
}
static char* zeile(char*& p) { char* a = p; while (*p && *p != '\n') ++p; if (*p) *p++ = 0; return a; }

// ---------------------------------------------------------------- Anmelden
bool Spotify::lade(char* t) {
  kopiere(kennung, sizeof kennung, zeile(t)), kopiere(dauer_, sizeof dauer_, zeile(t)), kopiere(geraet, sizeof geraet, zeile(t)), kopiere(geraetName, sizeof geraetName, zeile(t));
  return da();
}
bool Spotify::merke(Schreiber& s) const { s.f("%s\n%s\n%s\n%s\n", kennung, dauer_, geraet, geraetName); return s.passt(); }
void Spotify::vergiss() { dauer_[0] = zugang_[0] = pruefer_[0] = geraet[0] = geraetName[0] = fehler_[0] = 0, bis_ = 0, stand = Stand(), neu = true; }

bool Spotify::anmeldung(const char* kenn, char* url, size_t max) {
  if (strlen(kenn) != 32) return snprintf(fehler_, sizeof fehler_, "Die Client ID hat 32 Zeichen."), false;
  for (const char* p = kenn; *p; ++p) if (!zeichen(*p)) return snprintf(fehler_, sizeof fehler_, "Die Client ID besteht nur aus Ziffern und Buchstaben."), false;
  strcpy(wartet_, kenn), wuerfle(pruefer_, 64), wuerfle(zustand_, 16);
  uint8_t h[32];
  br_sha256_context c;
  br_sha256_init(&c), br_sha256_update(&c, pruefer_, 64), br_sha256_out(&c, h);
  static const char k[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789-_";
  char b[44];
  for (int i = 0; i < 43; ++i) { const int bit = i * 6, o = bit / 8; const uint32_t v = static_cast<uint32_t>(h[o]) << 8 | (o < 31 ? h[o + 1] : 0); b[i] = k[v >> (10 - bit % 8) & 63]; }
  b[43] = 0;
  const int n = snprintf(url, max, "https://accounts.spotify.com/authorize?response_type=code&client_id=%s&redirect_uri=http%%3A%%2F%%2F127.0.0.1%%3A8099%%2F&code_challenge_method=S256&code_challenge=%s&state=%s"
    "&scope=user-read-playback-state%%20user-modify-playback-state%%20playlist-read-private%%20playlist-read-collaborative", kenn, b, zustand_);
  return n > 0 && static_cast<size_t>(n) < max;
}
bool Spotify::marke(const char* felder) {
  const Http::Teil t{felder, strlen(felder)};
  size_t n;
  const int s = http_.ruf("POST", "https://accounts.spotify.com/api/token", "Content-Type: application/x-www-form-urlencoded\r\n", &t, 1, p_, max_, &n, 15000);
  zugang_[0] = 0;
  if (s != 200) {
    if (s == 400 || s == 401) dauer_[0] = 0, neu = true, snprintf(fehler_, sizeof fehler_, "Spotify nimmt die Anmeldung nicht mehr an. Verbinde es neu.");
    else snprintf(fehler_, sizeof fehler_, "Spotify ist gerade nicht erreichbar.");
    return false;
  }
  const Json j(p_);
  if (!j["access_token"].text(zugang_, sizeof zugang_)) return zugang_[0] = 0, snprintf(fehler_, sizeof fehler_, "Spotify antwortet unverständlich."), false;
  char d[sizeof dauer_];
  if (j["refresh_token"].text(d, sizeof d) && strcmp(d, dauer_)) strcpy(dauer_, d), neu = true;  // Spotify wechselt ihn mit jedem Mal
  const int sek = j["expires_in"].zahl(3600);
  bis_ = plattform::uhrzeit() + static_cast<uint32_t>(sek > 120 ? sek - 60 : 60);
  return true;
}
bool Spotify::code(const char* adresse) {
  static char c[1000], f[1600];
  char z[40];
  if (!pruefer_[0]) return snprintf(fehler_, sizeof fehler_, "Drücke zuerst auf „Bei Spotify anmelden“."), false;
  if (feld(adresse, "error", z, sizeof z)) return snprintf(fehler_, sizeof fehler_, "Du hast die Anmeldung bei Spotify abgebrochen."), false;
  if (!feld(adresse, "code", c, sizeof c)) return snprintf(fehler_, sizeof fehler_, "In dieser Adresse steht kein Code. Kopiere die ganze Adresse der leeren Seite."), false;
  if (!feld(adresse, "state", z, sizeof z) || strcmp(z, zustand_)) return snprintf(fehler_, sizeof fehler_, "Diese Adresse gehört zu einer älteren Anmeldung. Drücke noch einmal auf „Bei Spotify anmelden“."), false;
  for (const char* p = c; *p; ++p) if (!zeichen(*p) && !strchr("%.~", *p)) return snprintf(fehler_, sizeof fehler_, "In dieser Adresse steht kein gültiger Code."), false;
  snprintf(f, sizeof f, "grant_type=authorization_code&code=%s&redirect_uri=http%%3A%%2F%%2F127.0.0.1%%3A8099%%2F&client_id=%s&code_verifier=%s", c, wartet_, pruefer_);
  char alt[sizeof dauer_];
  strcpy(alt, dauer_), dauer_[0] = 0;
  if (!marke(f) || !dauer_[0]) { strcpy(dauer_, alt); if (zugang_[0] || strstr(fehler_, "nicht mehr")) snprintf(fehler_, sizeof fehler_, "Spotify nimmt den Code nicht an. Er gilt nur ein paar Minuten, melde dich noch einmal an."); return false; }
  strcpy(kennung, wartet_), pruefer_[0] = 0, fehler_[0] = 0, neu = true;
  return true;
}

// ---------------------------------------------------------------- Aufrufe
int Spotify::ruf(const char* art, const char* pfad, const char* inhalt) {
  static char k[1100], url[600];
  size_t n;
  if (!da()) return 401;
  if (snprintf(url, sizeof url, "%s%s", kDienst, pfad) >= static_cast<int>(sizeof url)) return 400;
  for (int mal = 0; ; ++mal) {
    if (!zugang_[0] || plattform::uhrzeit() >= bis_) {
      static char f[900];
      snprintf(f, sizeof f, "grant_type=refresh_token&refresh_token=%s&client_id=%s", dauer_, kennung);
      if (!marke(f)) return da() ? 0 : 401;
    }
    snprintf(k, sizeof k, "Authorization: Bearer %s\r\n%s", zugang_, inhalt ? "Content-Type: application/json\r\n" : "");
    const Http::Teil t{inhalt ? inhalt : "", inhalt ? strlen(inhalt) : 0};
    p_[0] = 0;
    const int s = http_.ruf(art, url, k, strcmp(art, "GET") ? &t : nullptr, strcmp(art, "GET") ? 1 : 0, p_, max_, &n, 12000);
    if (s != 401 || mal) return s;
    zugang_[0] = 0;
  }
}
bool Spotify::gut(int s) {
  if (s >= 200 && s < 300) return fehler_[0] = 0, true;
  if (!da()) return false;  // marke hat schon gesagt, warum
  char g[40] = "";
  if (s) Json(p_)["error"]["reason"].text(g, sizeof g);
  snprintf(fehler_, sizeof fehler_, "%s", s == 403 && !strcmp(g, "PREMIUM_REQUIRED") ? "Fernsteuern erlaubt Spotify nur mit Premium."
    : s == 403 ? "Spotify lässt das gerade nicht zu." : s == 404 ? "Spotify spielt gerade nirgends. Wähle ein Gerät, oder öffne Spotify kurz auf dem Handy."
    : s == 429 ? "Spotify bittet um eine Pause. Versuch es gleich noch einmal." : "Spotify ist gerade nicht erreichbar.");
  return false;
}
bool Spotify::schaue() {
  const int s = ruf("GET", "/me/player?market=from_token");
  if (s == 204) { stand = Stand(); return true; }
  if (!gut(s)) { if (!da()) stand = Stand(); return false; }
  const Json j(p_), t = j["item"];
  stand = Stand();
  stand.spielt = j["is_playing"].art() == 't';
  if (t.art() == '{') {
    t["name"].text(stand.titel, sizeof stand.titel);
    t[t["artists"] ? "artists" : "show"][0]["name"].text(stand.kuenstler, sizeof stand.kuenstler);
    Json b = t["album"]["images"];
    if (!b) b = t["images"];
    if (b[1]) b = b[1]; else b = b[0];
    if (!b["url"].text(stand.bild, sizeof stand.bild)) stand.bild[0] = 0;
  }
  char id[80] = "";
  if (j["device"]["id"].text(id, sizeof id) && id[0] && strcmp(id, geraet)) strcpy(geraet, id), j["device"]["name"].text(geraetName, sizeof geraetName), neu = true;  // am Handy umgeschaltet
  return true;
}
static void mitGeraet(char* z, size_t max, const char* pfad, const char* geraet) {
  char g[240] = "";
  if (geraet[0]) urlText(g, sizeof g, geraet);
  snprintf(z, max, "%s%s%s", pfad, g[0] ? "?device_id=" : "", g);
}
bool Spotify::tu(const char* was) {
  char u[320];
  if (!strcmp(was, "previous")) return mitGeraet(u, sizeof u, "/me/player/previous", geraet), gut(ruf("POST", u));
  if (!strcmp(was, "next")) return mitGeraet(u, sizeof u, "/me/player/next", geraet), gut(ruf("POST", u));
  if (!schaue()) return false;
  mitGeraet(u, sizeof u, stand.spielt ? "/me/player/pause" : "/me/player/play", geraet);
  if (!gut(ruf("PUT", u))) return false;
  stand.spielt = !stand.spielt;
  return true;
}
bool Spotify::spiele(const char* uri) {
  if (strncmp(uri, "spotify:", 8) || strlen(uri) > 100) return snprintf(fehler_, sizeof fehler_, "Das kennt Spotify nicht."), false;
  for (const char* p = uri; *p; ++p) if (!zeichen(*p) && *p != ':') return snprintf(fehler_, sizeof fehler_, "Das kennt Spotify nicht."), false;
  char u[320], t[180];
  mitGeraet(u, sizeof u, "/me/player/play", geraet);
  snprintf(t, sizeof t, !strncmp(uri + 8, "track:", 6) ? "{\"uris\":[\"%s\"]}" : "{\"context_uri\":\"%s\"}", uri);
  if (!gut(ruf("PUT", u, t))) return false;
  plattform::warte(500);
  schaue();
  return true;
}
bool Spotify::nimm(const char* id, const char* name) {
  static char t[300];
  size_t n = static_cast<size_t>(snprintf(t, sizeof t, "{\"device_ids\":["));
  n = jsonText(t, n, sizeof t, id);
  if (n + 3 >= sizeof t || strlen(id) >= sizeof geraet) return false;
  strcpy(t + n, "]}");
  if (!gut(ruf("PUT", "/me/player", t))) return false;
  strcpy(geraet, id), kopiere(geraetName, sizeof geraetName, name), neu = true;
  for (char* p = geraetName; *p; ++p) if (static_cast<uint8_t>(*p) < 32) *p = ' ';
  return true;
}
void Spotify::eintrag(Schreiber& s, Json o, const char* art, bool* erstes) {
  char uri[110], n[120], k[100] = "", b[200] = "";
  if (o.art() != '{' || !o["uri"].text(uri, sizeof uri) || !(o["name"].text(n, sizeof n) || n[0]) || s.n + 900 > s.max) return;
  if (o["artists"][0]) o["artists"][0]["name"].text(k, sizeof k);
  Json i = o["images"];
  if (!i[0]) i = o["album"]["images"];
  if (!(i[1] ? i[1] : i[0])["url"].text(b, sizeof b)) b[0] = 0;
  char t[130];
  snprintf(t, sizeof t, k[0] ? "%s · %s" : "%s%s", art, k);
  s.f("%s{\"uri\":", *erstes ? "" : ","), s.text(uri), s.f(",\"n\":"), s.text(n), s.f(",\"k\":"), s.text(t), s.f(",\"bild\":"), s.text(b), s.f("}");
  *erstes = false;
}
bool Spotify::listen(Schreiber& s) {
  if (!gut(ruf("GET", "/me/playlists?limit=50"))) return false;
  bool e = true;
  s.f("[");
  for (Json j = Json(p_)["items"][0]; j; j = j.weiter()) eintrag(s, j, "Playlist", &e);
  s.f("]");
  return true;
}
bool Spotify::suche(const char* wonach, Schreiber& s) {
  char u[420], w[300];
  if (!urlText(w, sizeof w, wonach)) return snprintf(fehler_, sizeof fehler_, "Die Suche ist zu lang."), false;
  snprintf(u, sizeof u, "/search?type=album,playlist,track&limit=10&market=from_token&q=%s", w);
  if (!gut(ruf("GET", u))) return false;
  bool e = true;
  s.f("[");
  static const char* const k[3][2] = {{"albums", "Album"}, {"playlists", "Playlist"}, {"tracks", "Lied"}};
  for (const auto& a : k) for (Json j = Json(p_)[a[0]]["items"][0]; j; j = j.weiter()) eintrag(s, j, a[1], &e);
  s.f("]");
  return true;
}
bool Spotify::geraete(Schreiber& s) {
  if (!gut(ruf("GET", "/me/player/devices"))) return false;
  bool e = true;
  s.f("[");
  for (Json j = Json(p_)["devices"][0]; j; j = j.weiter()) {
    char id[80], n[60];
    if (j["is_restricted"].art() == 't' || !j["id"].text(id, sizeof id) || !(j["name"].text(n, sizeof n) || n[0]) || s.n + 500 > s.max) continue;
    s.f("%s{\"id\":", e ? "" : ","), s.text(id), s.f(",\"n\":"), s.text(n), s.f(",\"an\":%s}", j["is_active"].art() == 't' ? "true" : "false"), e = false;
  }
  s.f("]");
  return true;
}

// ---------------------------------------------------------------- YouTube Music
bool YouTube::lies(const char* p, char* id, size_t max) {
  while (*p == ' ') ++p;
  if (!strncmp(p, "https://", 8)) p += 8; else if (!strncmp(p, "http://", 7)) p += 7;
  const char* pfad = strchr(p, '/');
  char h[32];
  if (!pfad || pfad - p >= static_cast<int>(sizeof h)) return false;
  memcpy(h, p, static_cast<size_t>(pfad - p)), h[pfad - p] = 0;
  const bool kurz = !strcmp(h, "youtu.be");
  if (!kurz && strcmp(h, "music.youtube.com") && strcmp(h, "www.youtube.com") && strcmp(h, "youtube.com") && strcmp(h, "m.youtube.com")) return false;
  char w[80] = "";
  char art = 'l';
  // Ein Lied aus einer Playlist nennt beides. Bei „watch“ ist das Lied gemeint, außer die Playlist ist eine richtige und kein Radio („RD…“)
  const bool liste = feld(pfad, "list", w, sizeof w);
  if (!liste || !strncmp(w, "RD", 2)) {
    char v[80] = "";
    if (feld(pfad, "v", v, sizeof v)) strcpy(w, v), art = 'v';
    else if (kurz || !strncmp(pfad, "/shorts/", 8)) { const char* q = kurz ? pfad + 1 : pfad + 8; size_t n = 0; while (zeichen(q[n]) && n < 20) ++n; memcpy(w, q, n), w[n] = 0, art = 'v'; }
    else if (!strncmp(pfad, "/browse/VL", 10)) { const char* q = pfad + 10; size_t n = 0; while (zeichen(q[n]) && n < 70) ++n; memcpy(w, q, n), w[n] = 0; }
    else if (!liste) return false;
  }
  const size_t n = strlen(w);
  for (const char* q = w; *q; ++q) if (!zeichen(*q)) return false;
  if (art == 'v' ? n != 11 : n < 2) return false;
  return snprintf(id, max, "%c%s", art, w) < static_cast<int>(max);
}
bool YouTube::frage(Http& h, char* p, size_t max, Link* l) {
  char u[300];
  size_t n;
  snprintf(u, sizeof u, "https://www.youtube.com/oembed?format=json&url=https%%3A%%2F%%2Fwww.youtube.com%%2F%s%%3D%s", l->id[0] == 'l' ? "playlist%3Flist" : "watch%3Fv", l->id + 1);
  l->bild[0] = 0, strcpy(l->art, l->id[0] == 'l' ? "Playlist" : "Lied");
  if (h.hole(u, "", p, max, &n, 12000) != 200) return false;
  const Json j(p);
  char k[48];
  if (!l->name[0]) j["title"].text(l->name, sizeof l->name);
  if (j["author_name"].text(k, sizeof k) && k[0]) strcpy(l->art, k);
  if (!j["thumbnail_url"].text(l->bild, sizeof l->bild) || strncmp(l->bild, "https://", 8)) l->bild[0] = 0;
  return l->name[0];
}
void YouTube::lade(char* t) {
  for (n = 0; *t && n < kMax;) {
    char* z = zeile(t);
    char* f[4] = {z, nullptr, nullptr, nullptr};
    int k = 1;
    for (char* q = z; *q; ++q) if (*q == '\t' && k < 4) *q = 0, f[k++] = q + 1;
    if (k < 4 || (z[0] != 'l' && z[0] != 'v')) continue;
    Link& x = l[n++];
    kopiere(x.id, sizeof x.id, f[0]), kopiere(x.name, sizeof x.name, f[1]), kopiere(x.art, sizeof x.art, f[2]), kopiere(x.bild, sizeof x.bild, f[3]);
  }
}
bool YouTube::merke(Schreiber& s) const {
  const auto t = [&](const char* w, char ende) { for (; *w; ++w) s.f("%c", static_cast<uint8_t>(*w) < 32 ? ' ' : *w); s.f("%c", ende); };
  for (int i = 0; i < n; ++i) t(l[i].id, '\t'), t(l[i].name, '\t'), t(l[i].art, '\t'), t(l[i].bild, '\n');
  return s.passt();
}
