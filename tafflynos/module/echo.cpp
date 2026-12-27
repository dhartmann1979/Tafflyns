// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
#include "echo.h"

#include <stdio.h>
#include <string.h>

// Home Assistant rechnet die Liste selbst zusammen. Der ganze Bestand wäre schnell ein paar Hundert Kilobyte groß
static const char kVorlage[] =
    "{%- set n = namespace(l=[]) -%}{%- for i in (integration_entities('alexa_media') + integration_entities('alexa_devices')) | unique if i[:13] == 'media_player.' and states[i] -%}"
    "{%- set s = states[i] -%}{%- set a = s.attributes -%}{%- set v = a.get('volume_level') -%}"
    "{%- set n.l = n.l + [{'i': i[13:], 'n': s.name, 'z': s.state, 'v': -1 if v is none else (v * 100) | round | int, 'm': 1 if a.get('is_volume_muted') else 0, 't': a.get('media_title') or '', "
    "'k': a.get('media_artist') or '', 'a': a.get('media_album_name') or '', 'b': a.get('entity_picture') or '', 'd': (a.get('media_duration') or 0) | int, 'p': (a.get('media_position') or 0) | int, "
    "'s': 1 if a.get('shuffle') else 0, 'w': 0 if (a.get('repeat') or 'off') == 'off' else 1}] -%}{%- endfor -%}{{ n.l | to_json }}";

int Echo::liste(const char* haus, const char* schluessel, Box* b, BoxStand* s, int hoechstens) {
  using L = BoxStand::Lage;
  snprintf(haus_, sizeof haus_, "%s", haus), snprintf(schluessel_, sizeof schluessel_, "%s", schluessel);
  static char t[sizeof kVorlage + 200];
  size_t n = jsonText(t, static_cast<size_t>(snprintf(t, sizeof t, "{\"template\":")), sizeof t, kVorlage);
  snprintf(t + n, sizeof t - n, "}");
  char url[180], k[300];
  snprintf(url, sizeof url, "%s/api/template", haus_), snprintf(k, sizeof k, "Authorization: Bearer %s\r\n", schluessel_);
  if (http_.sende(url, k, t, p_, max_, 6000) != 200) return -1;
  int z = 0;
  for (Json j = Json(p_)[0]; j && z < hoechstens; j = j.weiter()) {
    Box x;
    BoxStand y;
    char w[24] = "";
    strcpy(x.id, "e-");
    if (!j["i"].text(x.id + 2, sizeof x.id - 2)) continue;
    j["n"].text(x.name, sizeof x.name), j["z"].text(w, sizeof w);
    if (!strcmp(w, "unavailable")) continue;
    strcpy(x.chef, x.id), x.typ = Box::kEcho, x.laut = j["v"].zahl(-1), x.stumm = j["m"].zahl();
    y.lage = !strcmp(w, "playing") ? L::Spielt : !strcmp(w, "buffering") ? L::Laedt : !strcmp(w, "paused") ? L::Pause : L::Aus;
    if (y.lage != L::Aus) j["t"].text(y.titel, sizeof y.titel), j["k"].text(y.kuenstler, sizeof y.kuenstler), j["a"].text(y.album, sizeof y.album), j["b"].text(y.bild, sizeof y.bild), y.dauer = j["d"].zahl(), y.stelle = j["p"].zahl();
    if (strncmp(y.bild, "http", 4)) y.bild[0] = 0;
    y.zufall = j["s"].zahl(), y.wieder = j["w"].zahl(), y.schlange = y.dauer > 0;
    b[z] = x, s[z++] = y;
  }
  return z;
}
bool Echo::ruf(const char* id, const char* dienst, const char* mehr) {
  char url[220], k[300], t[500];
  if (!haus_[0] || strncmp(id, "e-", 2)) return false;
  snprintf(url, sizeof url, "%s/api/services/media_player/%s", haus_, dienst), snprintf(k, sizeof k, "Authorization: Bearer %s\r\n", schluessel_);
  const int n = snprintf(t, sizeof t, "{\"entity_id\":\"media_player.%s\"%s}", id + 2, mehr);
  return n > 0 && n < static_cast<int>(sizeof t) && http_.sende(url, k, t, p_, max_, 10000) == 200;
}
bool Echo::laut(const char* id, int v) { char t[40]; snprintf(t, sizeof t, ",\"volume_level\":%d.%02d", v / 100, v % 100); return ruf(id, "volume_set", t); }
bool Echo::stumm(const char* id, bool an) { return ruf(id, "volume_mute", an ? ",\"is_volume_muted\":true" : ",\"is_volume_muted\":false"); }
bool Echo::tu(const char* id, const char* dienst) { return ruf(id, dienst); }
bool Echo::modus(const char* id, bool zufall, bool wieder) { return ruf(id, "shuffle_set", zufall ? ",\"shuffle\":true" : ",\"shuffle\":false") && ruf(id, "repeat_set", wieder ? ",\"repeat\":\"all\"" : ",\"repeat\":\"off\""); }
bool Echo::sender(const char* id, const char* name) {
  char t[400] = ",\"media_content_type\":\"custom\",\"media_content_id\":", s[90];
  snprintf(s, sizeof s, "spiele den Radiosender %s", name);
  jsonText(t, strlen(t), sizeof t, s);
  return ruf(id, "play_media", t);
}
