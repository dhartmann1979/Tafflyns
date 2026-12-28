// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
#include "echo.h"

#include <stdio.h>
#include <string.h>

// Home Assistant rechnet die Liste selbst zusammen. Der ganze Bestand wäre schnell ein paar Hundert Kilobyte groß.
// Fernseher und bloße Fernbedienungen für Programme bleiben draußen, ebenso alles, was TafflynOS selbst anspricht. 512: nimmt Stücke an, 1048576: unterbricht für Ansagen
static const char kVorlage[] =
    "{%- set n = namespace(l=[], x=[]) -%}{%- set alexa = integration_entities('alexa_media') + integration_entities('alexa_devices') -%}"
    "{%- for d in ['sonos','cast','dlna_dmr','spotify','plex','jellyfin','emby','kodi','universal','group','androidtv','androidtv_remote','webostv','samsungtv','braviatv','philips_js','roku','browser_mod'] -%}{%- set n.x = n.x + (integration_entities(d) | list) -%}{%- endfor -%}"
    "{%- for s in states.media_player if s.state != 'unavailable' and (s.entity_id in alexa or (s.entity_id not in n.x and s.attributes.get('device_class') != 'tv' and ((s.attributes.get('supported_features') or 0) | int) // 512 % 2 == 1)) -%}"
    "{%- set a = s.attributes -%}{%- set v = a.get('volume_level') -%}{%- set u = a.get('media_position_updated_at') -%}"
    "{%- set n.l = n.l + [{'i': s.entity_id[13:], 'e': 1 if s.entity_id in alexa else 0, 'n': s.name, 'g': (device_attr(s.entity_id, 'manufacturer') or '') ~ ' ' ~ (device_attr(s.entity_id, 'model') or ''), 'r': ((a.get('supported_features') or 0) | int) // 1048576 % 2, "
    "'z': s.state, 'v': -1 if v is none else (v * 100) | round | int, 'm': 1 if a.get('is_volume_muted') else 0, 't': a.get('media_title') or '', "
    "'k': a.get('media_artist') or '', 'a': a.get('media_album_name') or '', 'b': a.get('entity_picture') or '', 'c': (a.get('media_content_id') or '') | string | truncate(200, true, ''), 'd': (a.get('media_duration') or 0) | int, "
    "'p': (a.get('media_position') or 0) | int + ((now() - u).total_seconds() | int if u and s.state == 'playing' else 0), "
    "'s': 1 if a.get('shuffle') else 0, 'w': 0 if (a.get('repeat') or 'off') == 'off' else 1}] -%}{%- endfor -%}{{ n.l | to_json }}";

int Echo::vorlage(const char* text) {
  static char t[sizeof kVorlage + 400];
  const size_t n = jsonText(t, static_cast<size_t>(snprintf(t, sizeof t, "{\"template\":")), sizeof t, text);
  if (n + 2 > sizeof t) return 1;
  strcpy(t + n, "}");
  return tuDort("template", t, 6000);
}
int Echo::tuDort(const char* dienst, const char* text, uint32_t frist) {
  char url[260], k[300];
  if (!haus_[0]) return 1;
  snprintf(url, sizeof url, "%s/api/%s", haus_, dienst), snprintf(k, sizeof k, "Authorization: Bearer %s\r\n", schluessel_);
  return http_.sende(url, k, text, p_, max_, frist);
}
int Echo::liste(const char* haus, const char* schluessel, Box* b, BoxStand* s, int hoechstens) {
  using L = BoxStand::Lage;
  snprintf(haus_, sizeof haus_, "%s", haus), snprintf(schluessel_, sizeof schluessel_, "%s", schluessel);
  if (vorlage(kVorlage) != 200) return -1;
  int z = 0;
  for (Json j = Json(p_)[0]; j && z < hoechstens; j = j.weiter()) {
    Box x;
    BoxStand y;
    char w[24] = "";
    const bool echo = j["e"].zahl();
    strcpy(x.id, echo ? "e-" : "h-");
    if (!j["i"].text(x.id + 2, sizeof x.id - 2)) continue;
    j["n"].text(x.name, sizeof x.name), j["z"].text(w, sizeof w);
    char g[100] = "";
    j["g"].text(g, sizeof g);
    kopiere(x.marke, sizeof x.marke, echo ? "" : *g == ' ' ? g + 1 : g), x.ruft = j["r"].zahl();
    strcpy(x.chef, x.id), x.typ = echo ? Box::kEcho : Box::kHaus, x.laut = j["v"].zahl(-1), x.stumm = j["m"].zahl();
    y.lage = !strcmp(w, "playing") ? L::Spielt : !strcmp(w, "buffering") ? L::Laedt : !strcmp(w, "paused") ? L::Pause : L::Aus;
    if (y.lage != L::Aus) j["t"].text(y.titel, sizeof y.titel), j["k"].text(y.kuenstler, sizeof y.kuenstler), j["a"].text(y.album, sizeof y.album), j["b"].text(y.bild, sizeof y.bild), y.dauer = j["d"].zahl(), y.stelle = j["p"].zahl();
    char c[210] = "";
    if (y.lage != L::Aus) j["c"].text(c, sizeof c), lied(y.lied, c);
    if (strncmp(y.bild, "http", 4)) y.bild[0] = 0;
    y.zufall = j["s"].zahl(), y.wieder = j["w"].zahl(), y.schlange = y.dauer > 0;
    b[z] = x, s[z++] = y;
  }
  return z;
}
int Echo::ruf(const char* id, const char* dienst, const char* mehr, uint32_t frist) {
  char d[80], t[700];
  if (strncmp(id, "e-", 2) && strncmp(id, "h-", 2)) return 1;
  snprintf(d, sizeof d, "services/media_player/%s", dienst);
  const int n = snprintf(t, sizeof t, "{\"entity_id\":\"media_player.%s\"%s}", id + 2, mehr);
  return n > 0 && n < static_cast<int>(sizeof t) ? tuDort(d, t, frist) : 1;
}
bool Echo::laut(const char* id, int v) { char t[40]; snprintf(t, sizeof t, ",\"volume_level\":%d.%02d", v / 100, v % 100); return ruf(id, "volume_set", t) == 200; }
bool Echo::stumm(const char* id, bool an) { return ruf(id, "volume_mute", an ? ",\"is_volume_muted\":true" : ",\"is_volume_muted\":false") == 200; }
bool Echo::tu(const char* id, const char* dienst) { return ruf(id, dienst) == 200; }
bool Echo::modus(const char* id, bool zufall, bool wieder) { return ruf(id, "shuffle_set", zufall ? ",\"shuffle\":true" : ",\"shuffle\":false") == 200 && ruf(id, "repeat_set", wieder ? ",\"repeat\":\"all\"" : ",\"repeat\":\"off\"") == 200; }
bool Echo::springe(const char* id, int s) { char t[40]; snprintf(t, sizeof t, ",\"seek_position\":%d", s); return ruf(id, "media_seek", t) == 200; }

static bool stueck(char* t, size_t max, const char* art, const char* url) {
  const size_t n = jsonText(t, static_cast<size_t>(snprintf(t, max, ",\"media_content_type\":\"%s\",\"media_content_id\":", art)), max, url);
  return n < max;
}
// Manche, zum Beispiel HomePods, antworten erst, wenn das Stück zu Ende ist. Keine Antwort heißt darum nicht, dass es nicht läuft
bool Echo::spiele(const char* id, const char* url) {
  char t[500];
  if (id[0] != 'h' || !stueck(t, sizeof t, "music", url)) return false;
  const int s = ruf(id, "play_media", t, 4000);
  return s == 200 || !s;
}
bool Echo::ansage(const char* id, const char* url) {
  char t[500];
  if (id[0] != 'h' || !stueck(t, sizeof t - 20, "music", url)) return false;
  strcat(t, ",\"announce\":true");
  const int s = ruf(id, "play_media", t, 4000);
  return s == 200 || !s;
}
bool Echo::geraet(const char* id, char* kennung, char* melder) {  // je 80 Zeichen
  char v[700];
  const int n = snprintf(v, sizeof v,
    "{%%- set e = 'media_player.%s' -%%}{%%- set g = device_id(e) -%%}{%%- set m = device_entities(g) | select('match', 'notify[.]') | list if g else [] -%%}"
    "{{ {'g': g if g and e in integration_entities('alexa_devices') else '', 'm': ((m | select('search', 'announce|ansage|ankuend|ankund|durchsage') | list) + m + ['']) | first} | to_json }}", id + 2);
  kennung[0] = melder[0] = 0;
  if (n < 0 || n >= static_cast<int>(sizeof v) || vorlage(v) != 200) return false;
  Json(p_)["g"].text(kennung, 80), Json(p_)["m"].text(melder, 80);
  return true;
}
bool Echo::sender(const char* id, const char* name, const char* url) {
  if (id[0] == 'h') return spiele(id, url);
  char t[600], s[90], g[80], m[80];
  snprintf(s, sizeof s, "spiele den Radiosender %s", name);
  if (geraet(id, g, m) && g[0]) {  // „Alexa Devices“ hat dafür einen eigenen Dienst
    const size_t n = jsonText(t, static_cast<size_t>(snprintf(t, sizeof t, "{\"device_id\":\"%s\",\"text_command\":", g)), sizeof t, s);
    if (n + 2 > sizeof t) return false;
    strcpy(t + n, "}");
    return tuDort("services/alexa_devices/send_text_command", t, 10000) == 200;
  }
  return stueck(t, sizeof t, "custom", s) && ruf(id, "play_media", t) == 200;
}
bool Echo::sage(const char* id, const char* text) {
  static char t[2200];
  char g[80], m[80];
  if (id[0] != 'e' || !geraet(id, g, m)) return false;
  const size_t n = jsonText(t, static_cast<size_t>(snprintf(t, sizeof t, "{\"message\":")), sizeof t, text);
  if (n + 200 > sizeof t) return false;
  if (m[0]) snprintf(t + n, sizeof t - n, ",\"entity_id\":\"%s\"}", m);
  else snprintf(t + n, sizeof t - n, ",\"target\":[\"media_player.%s\"],\"data\":{\"type\":\"announce\"}}", id + 2);
  return tuDort(m[0] ? "services/notify/send_message" : "services/notify/alexa_media", t, 10000) == 200;
}
