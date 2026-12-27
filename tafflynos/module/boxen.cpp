// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
#include "boxen.h"
#include "xmltext.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int Boxen::finde(const char* id) const { for (int i = 0; i < n; ++i) if (!strcmp(b[i].id, id)) return i; return -1; }

void lied(char* z, const char* u) {
  *z = 0;
  const char* p = strstr(u, ":8091/");
  if (!p) return;
  p += 6;
  if (!strncmp(p, "e/", 2)) p += 2;  // durch den Equalizer
  if ((*p != 'm' && *p != 'n') || p[1] != '/' || strspn(p + 2, "0123456789abcdef") != 8) return;
  if (*p == 'n') *z++ = 'n';
  memcpy(z, p + 2, 8);
  z[8] = 0;
}
int Boxen::seife(const char* ip, const char* pfad, const char* dienst, const char* aktion, const char* innen) {
  static char t[6400];
  char url[120], k[240];
  snprintf(url, sizeof url, "http://%s%s/Control", ip, pfad);
  snprintf(k, sizeof k, "Content-Type: text/xml; charset=\"utf-8\"\r\nSOAPACTION: \"urn:schemas-upnp-org:service:%s:1#%s\"\r\n", dienst, aktion);
  const int l = snprintf(t, sizeof t, "<?xml version=\"1.0\"?><s:Envelope xmlns:s=\"http://schemas.xmlsoap.org/soap/envelope/\" s:encodingStyle=\"http://schemas.xmlsoap.org/soap/encoding/\"><s:Body><u:%s xmlns:u=\"urn:schemas-upnp-org:service:%s:1\">%s%s</u:%s></s:Body></s:Envelope>", aktion, dienst, !strncmp(pfad, "/MediaRenderer/", 15) ? "<InstanceID>0</InstanceID>" : "", innen, aktion);
  if (l < 0 || l >= static_cast<int>(sizeof t)) return 1;
  const Http::Teil q{t, static_cast<size_t>(l)};
  size_t m;
  return http_.ruf("POST", url, k, &q, 1, p_, max_, &m, 5000);
}
bool Boxen::feld(const char* f, char* z, size_t max) const {
  char a[48], e[48];
  snprintf(a, sizeof a, "<%s>", f), snprintf(e, sizeof e, "</%s>", f);
  const bool g = zwischen(p_, a, e, z, max);
  entxml(z);
  return g;
}
bool Boxen::gut(int s) {
  if (s == 200) return fehler_[0] = 0, true;
  snprintf(fehler_, sizeof fehler_, "%s", s ? "Der Lautsprecher lehnt ab. In der Sonos-App muss UPnP erlaubt sein." : "Der Lautsprecher ist nicht erreichbar.");
  return false;
}

// Wert eines Attributs innerhalb eines Elements, das bei e endet
static bool merkmal(const char* p, const char* e, const char* name, char* z, size_t max) {
  char s[40];
  *z = 0;
  const int l = snprintf(s, sizeof s, " %s=\"", name);
  const char* a = strstr(p, s);
  if (!a || a >= e) return false;
  a += l;
  const char* q = strchr(a, '"');
  if (!q || q > e || static_cast<size_t>(q - a) >= max) return false;
  memcpy(z, a, static_cast<size_t>(q - a)), z[q - a] = 0;
  entxml(z);
  return true;
}
bool Boxen::lies(const char* ip) {
  const int s = seife(ip, "/ZoneGroupTopology", "ZoneGroupTopology", "GetZoneGroupState", "");
  if (!gut(s)) return false;
  char* t = strstr(p_, "<ZoneGroupState>");
  if (!t) return snprintf(fehler_, sizeof fehler_, "Der Lautsprecher nennt seine Räume nicht."), false;
  entxml(t);
  static Box neu[kBoxen];
  int k = 0;
  char chef[sizeof Box::chef] = "";
  for (char* p = t; (p = strstr(p, "<ZoneGroup")) && k < kBoxen; ++p) {
    const char* e = strchr(p, '>');
    if (!e) break;
    if (!strncmp(p, "<ZoneGroup ", 11)) { merkmal(p, e, "Coordinator", chef, sizeof chef); continue; }
    if (strncmp(p, "<ZoneGroupMember ", 17)) continue;
    char u[96], w[4];
    if (merkmal(p, e, "Invisible", w, sizeof w) && w[0] == '1') continue;  // zweiter Lautsprecher eines Paars, Bass, Brücke
    Box& x = neu[k];
    x = Box();
    if (!merkmal(p, e, "UUID", x.id, sizeof x.id) || !merkmal(p, e, "ZoneName", x.name, sizeof x.name) || !merkmal(p, e, "Location", u, sizeof u) || strncmp(u, "http://", 7)) continue;
    char* h = u + 7;
    if (char* q = strchr(h, '/')) *q = 0;
    if (!h[0] || strlen(h) >= sizeof x.ip) continue;
    strcpy(x.ip, h), strcpy(x.chef, chef);
    ++k;
  }
  if (!k) return snprintf(fehler_, sizeof fehler_, "Der Lautsprecher nennt seine Räume nicht."), false;
  // Nach Namen, damit die Liste ruhig bleibt
  for (int i = 1; i < k; ++i) for (int j = i; j && strcmp(neu[j].name, neu[j - 1].name) < 0; --j) { const Box x = neu[j]; neu[j] = neu[j - 1], neu[j - 1] = x; }
  static BoxStand alt[kBoxen];
  for (int i = 0; i < k; ++i) {
    const int a = finde(neu[i].id);
    alt[i] = a < 0 ? BoxStand() : st[a];
    if (a >= 0) neu[i].laut = b[a].laut, neu[i].stumm = b[a].stumm, neu[i].bass = b[a].bass, neu[i].hoehen = b[a].hoehen, neu[i].fuelle = b[a].fuelle;
  }
  for (int i = 0; i < k; ++i) b[i] = neu[i], st[i] = alt[i];
  n = k;
  return true;
}
bool Boxen::lautLesen(int i) {
  char z[8];
  if (!gut(regler(i, "GetVolume", "<Channel>Master</Channel>"))) return false;
  if (feld("CurrentVolume", z, sizeof z)) b[i].laut = atoi(z);
  if (regler(i, "GetMute", "<Channel>Master</Channel>") == 200 && feld("CurrentMute", z, sizeof z)) b[i].stumm = z[0] == '1';
  return true;
}
bool Boxen::laut(int i, int v) {
  char t[100];
  snprintf(t, sizeof t, "<Channel>Master</Channel><DesiredVolume>%d</DesiredVolume>", v);
  if (!gut(regler(i, "SetVolume", t))) return false;
  b[i].laut = v;
  return true;
}
bool Boxen::stumm(int i, bool an) {
  char t[100];
  snprintf(t, sizeof t, "<Channel>Master</Channel><DesiredMute>%d</DesiredMute>", an);
  if (!gut(regler(i, "SetMute", t))) return false;
  b[i].stumm = an;
  return true;
}
bool Boxen::klangLesen(int i) {
  char z[8];
  if (!gut(regler(i, "GetBass", ""))) return false;
  if (feld("CurrentBass", z, sizeof z)) b[i].bass = atoi(z);
  if (regler(i, "GetTreble", "") == 200 && feld("CurrentTreble", z, sizeof z)) b[i].hoehen = atoi(z);
  if (regler(i, "GetLoudness", "<Channel>Master</Channel>") == 200 && feld("CurrentLoudness", z, sizeof z)) b[i].fuelle = z[0] == '1';
  return true;
}
bool Boxen::bass(int i, int v) {
  char t[60];
  snprintf(t, sizeof t, "<DesiredBass>%d</DesiredBass>", v);
  return gut(regler(i, "SetBass", t)) && (b[i].bass = v, true);
}
bool Boxen::hoehen(int i, int v) {
  char t[60];
  snprintf(t, sizeof t, "<DesiredTreble>%d</DesiredTreble>", v);
  return gut(regler(i, "SetTreble", t)) && (b[i].hoehen = v, true);
}
bool Boxen::fuelle(int i, bool an) {
  char t[100];
  snprintf(t, sizeof t, "<Channel>Master</Channel><DesiredLoudness>%d</DesiredLoudness>", an);
  return gut(regler(i, "SetLoudness", t)) && (b[i].fuelle = an, true);
}
bool Boxen::tauf(int i, const char* name) {  // Symbol und Aufbau (Stereopaar) müssen unverändert mit zurück
  char symbol[100] = "", aufbau[40] = "", t[600], n[200];
  if (!gut(seife(b[i].ip, "/DeviceProperties", "DeviceProperties", "GetZoneAttributes", ""))) return false;
  feld("CurrentIcon", symbol, sizeof symbol), feld("CurrentConfiguration", aufbau, sizeof aufbau);
  if (!xml(n, sizeof n, name)) return false;
  snprintf(t, sizeof t, "<DesiredZoneName>%s</DesiredZoneName><DesiredIcon>%s</DesiredIcon><DesiredConfiguration>%s</DesiredConfiguration><DesiredTargetRoomName></DesiredTargetRoomName>", n, symbol, aufbau);
  char ip[sizeof Box::ip];
  strcpy(ip, b[i].ip);
  return gut(seife(ip, "/DeviceProperties", "DeviceProperties", "SetZoneAttributes", t)) && (plattform::warte(400), lies(ip));
}
bool Boxen::dazu(int i, int chef) {
  if (i == chef) return true;
  char t[200];
  snprintf(t, sizeof t, "<CurrentURI>x-rincon:%s</CurrentURI><CurrentURIMetaData></CurrentURIMetaData>", b[chef].id);
  return gut(spieler(i, "SetAVTransportURI", t)) && lies(b[chef].ip);
}
bool Boxen::allein(int i) {
  char ip[sizeof Box::ip];
  strcpy(ip, b[i].ip);
  return gut(spieler(i, "BecomeCoordinatorOfStandaloneGroup")) && (plattform::warte(300), lies(ip));
}

static int sekunden(const char* t) {  // „0:03:21“
  int v = 0, teil = 0, k = 0;
  if (*t < '0' || *t > '9') return 0;
  for (;; ++t) {
    if (*t >= '0' && *t <= '9') teil = teil * 10 + *t - '0';
    else { v = v * 60 + teil, teil = 0, ++k; if (*t != ':' || k > 3) return v; }
  }
}
bool Boxen::schaue(int c) {
  BoxStand& s = st[c];
  char z[32];
  static char m[6000], a[400];
  if (!gut(spieler(c, "GetTransportInfo"))) return s.lage = BoxStand::Lage::Unbekannt, false;
  feld("CurrentTransportState", z, sizeof z);
  using L = BoxStand::Lage;
  s.lage = !strcmp(z, "PLAYING") ? L::Spielt : !strcmp(z, "TRANSITIONING") ? L::Laedt : !strcmp(z, "PAUSED_PLAYBACK") ? L::Pause : L::Aus;
  if (spieler(c, "GetMediaInfo") == 200) {
    feld("CurrentURI", a, sizeof a);
    s.schlange = !strncmp(a, "x-rincon-queue:", 15);
    s.von = feld("NrTracks", z, sizeof z) ? atoi(z) : 0;
    s.quelle[0] = 0;
    if (!s.schlange && feld("CurrentURIMetaData", m, sizeof m)) zwischen(m, "<dc:title>", "</dc:title>", s.quelle, sizeof s.quelle), entxml(s.quelle);
  }
  if (spieler(c, "GetPositionInfo") == 200) {
    s.nr = feld("Track", z, sizeof z) ? atoi(z) : 0;
    s.dauer = feld("TrackDuration", z, sizeof z) ? sekunden(z) : 0;
    s.stelle = feld("RelTime", z, sizeof z) ? sekunden(z) : 0;
    s.titel[0] = s.kuenstler[0] = s.album[0] = s.bild[0] = 0;
    lied(s.lied, feld("TrackURI", a, sizeof a) ? a : "");
    if (feld("TrackMetaData", m, sizeof m)) {
      auto hole = [&](const char* von, const char* bis, char* ziel, size_t max) { if (zwischen(m, von, bis, a, sizeof a)) entxml(a), kopiere(ziel, max, a); };
      hole("<r:streamContent>", "</r:streamContent>", s.titel, sizeof s.titel);
      if (!strncmp(s.titel, "ZPSTR_", 6)) s.titel[0] = 0;  // „verbindet noch“
      if (!strncmp(s.titel, "TYPE=", 5)) {                 // „TYPE=SNG|TITLE …|ARTIST …|ALBUM …“
        strcpy(a, s.titel);
        zwischen(a, "|ARTIST ", "|", s.kuenstler, sizeof s.kuenstler);
        if (!zwischen(a, "|TITLE ", "|", s.titel, sizeof s.titel)) s.titel[0] = 0;
      }
      if (!s.titel[0]) {
        hole("<dc:title>", "</dc:title>", s.titel, sizeof s.titel);
        if (s.quelle[0] && !strcmp(s.titel, s.quelle)) s.titel[0] = 0;
        hole("<dc:creator>", "</dc:creator>", s.kuenstler, sizeof s.kuenstler);
      }
      hole("<upnp:album>", "</upnp:album>", s.album, sizeof s.album);
      const char* w = strstr(m, "<upnp:albumArtURI");
      if (w && (w = strchr(w, '>')) && zwischen(w, ">", "</upnp:albumArtURI>", a, sizeof a)) {
        entxml(a);
        if (a[0] == '/') snprintf(s.bild, sizeof s.bild, "http://%s%.160s", b[c].ip, a); else kopiere(s.bild, sizeof s.bild, a);
      }
    }
  }
  if (spieler(c, "GetTransportSettings") == 200 && feld("PlayMode", z, sizeof z)) s.zufall = !strncmp(z, "SHUFFLE", 7), s.wieder = !strcmp(z, "REPEAT_ALL") || !strcmp(z, "SHUFFLE");
  return true;
}
bool Boxen::weiter(int c, int schritt) { return gut(spieler(c, schritt < 0 ? "Previous" : "Next")); }
bool Boxen::pause(int c) {
  if (!schaue(c)) return false;
  if (st[c].lage != BoxStand::Lage::Spielt && st[c].lage != BoxStand::Lage::Laedt) return gut(spieler(c, "Play", "<Speed>1</Speed>"));
  const int s = spieler(c, "Pause");
  return gut(s && s != 200 ? spieler(c, "Stop") : s);  // manche Sender lassen sich nur anhalten
}
bool Boxen::springe(int c, int s) {
  char t[100];
  snprintf(t, sizeof t, "<Unit>REL_TIME</Unit><Target>%d:%02d:%02d</Target>", s / 3600, s / 60 % 60, s % 60);
  return gut(spieler(c, "Seek", t));
}
bool Boxen::modus(int c, bool zufall, bool wieder) {
  char t[80];
  snprintf(t, sizeof t, "<NewPlayMode>%s</NewPlayMode>", zufall ? wieder ? "SHUFFLE" : "SHUFFLE_NOREPEAT" : wieder ? "REPEAT_ALL" : "NORMAL");
  if (!gut(spieler(c, "SetPlayMode", t))) return false;
  st[c].zufall = zufall, st[c].wieder = wieder;
  return true;
}
bool Boxen::leeren(int c) { return gut(spieler(c, "RemoveAllTracksFromQueue")); }
bool Boxen::anhaengen(int c, const BoxTitel& t) {
  static char didl[2600], innen[5000], u[1300], ti[500], ku[400], al[400], bi[300], ad[300];
  if (!xml(ti, sizeof ti, t.titel) || (t.kuenstler[0] && !xml(ku, sizeof ku, t.kuenstler)) || (t.album[0] && !xml(al, sizeof al, t.album)) || (t.bild[0] && !xml(bi, sizeof bi, t.bild)) || !xml(ad, sizeof ad, t.url)) return gut(1);
  int l = snprintf(didl, sizeof didl, "<DIDL-Lite xmlns:dc=\"http://purl.org/dc/elements/1.1/\" xmlns:upnp=\"urn:schemas-upnp-org:metadata-1-0/upnp/\" xmlns=\"urn:schemas-upnp-org:metadata-1-0/DIDL-Lite/\">"
    "<item id=\"-1\" parentID=\"-1\" restricted=\"true\"><res protocolInfo=\"http-get:*:%s:*\">%s</res><dc:title>%s</dc:title><dc:creator>%s</dc:creator><upnp:album>%s</upnp:album>%s%s%s<upnp:class>object.item.audioItem.musicTrack</upnp:class></item></DIDL-Lite>",
    t.art, ad, ti, t.kuenstler[0] ? ku : "", t.album[0] ? al : "", t.bild[0] ? "<upnp:albumArtURI>" : "", t.bild[0] ? bi : "", t.bild[0] ? "</upnp:albumArtURI>" : "");
  static char dx[4200];
  if (l < 0 || l >= static_cast<int>(sizeof didl) || !xml(dx, sizeof dx, didl) || !xml(u, sizeof u, t.url)) return gut(1);
  l = snprintf(innen, sizeof innen, "<EnqueuedURI>%s</EnqueuedURI><EnqueuedURIMetaData>%s</EnqueuedURIMetaData><DesiredFirstTrackNumberEnqueued>0</DesiredFirstTrackNumberEnqueued><EnqueueAsNext>0</EnqueueAsNext>", u, dx);
  return l < 0 || l >= static_cast<int>(sizeof innen) ? gut(1) : gut(spieler(c, "AddURIToQueue", innen));
}
// ---------------------------------------------------------------- Favoriten aus der Sonos-App
static bool stueck(const char* von, const char* bis, const char* a, const char* e, char* z, size_t max) {  // nur innerhalb eines Eintrags
  const char* p = strstr(von, a);
  return p && p < bis ? zwischen(p, a, e, z, max) : (*z = 0, false);
}
int Boxen::favoriten(int i, Favorit* f, int max) {
  if (!gut(seife(b[i].ip, "/MediaServer/ContentDirectory", "ContentDirectory", "Browse", "<ObjectID>FV:2</ObjectID><BrowseFlag>BrowseDirectChildren</BrowseFlag><Filter>*</Filter><StartingIndex>0</StartingIndex><RequestedCount>100</RequestedCount><SortCriteria></SortCriteria>"))) return -1;
  char* r = strstr(p_, "<Result>");
  if (!r) return 0;
  entxml(r);
  int n = 0;
  for (char* p = r; n < max && (p = strstr(p, "<item ")); ++p) {
    const char* e = strstr(p, "</item>");
    char t[300];
    Favorit& x = f[n];
    if (!e) break;
    if (!stueck(p, e, "id=\"", "\"", x.id, sizeof x.id) || strncmp(x.id, "FV:2/", 5) || !stueck(p, e, "<dc:title>", "</dc:title>", t, sizeof t)) continue;
    entxml(t), kopiere(x.name, sizeof x.name, t);
    stueck(p, e, "<r:description>", "</r:description>", t, sizeof t), entxml(t), kopiere(x.art, sizeof x.art, t);
    stueck(p, e, "<upnp:albumArtURI>", "</upnp:albumArtURI>", t, sizeof t), entxml(t);
    if (t[0] == '/') snprintf(x.bild, sizeof x.bild, "http://%s%.160s", b[i].ip, t); else kopiere(x.bild, sizeof x.bild, strlen(t) < sizeof x.bild ? t : "");
    if (stueck(p, e, "<res ", "</res>", t, sizeof t) && strchr(t, '>') && strchr(t, '>')[1]) ++n;  // ohne Adresse ist es nur eine Verknüpfung in der App
  }
  return n;
}
bool Boxen::favorit(int c, const char* id) {
  static char u[900], ux[1400], md[3400], innen[5400];
  char t[400];
  for (const char* p = id; *p; ++p) if ((*p < '0' || *p > '9') && !strchr("FV:/", *p)) return gut(1);
  snprintf(t, sizeof t, "<ObjectID>%s</ObjectID><BrowseFlag>BrowseMetadata</BrowseFlag><Filter>*</Filter><StartingIndex>0</StartingIndex><RequestedCount>1</RequestedCount><SortCriteria></SortCriteria>", id);
  if (!gut(seife(b[c].ip, "/MediaServer/ContentDirectory", "ContentDirectory", "Browse", t))) return false;
  char* r = strstr(p_, "<Result>");
  if (r) entxml(r);
  char* a = r ? strstr(r, "<res ") : nullptr;
  if (!a || !(a = strchr(a, '>')) || !zwischen(a, ">", "</res>", u, sizeof u)) return snprintf(fehler_, sizeof fehler_, "Diesen Favoriten gibt es nicht mehr."), false;
  entxml(u);
  zwischen(r, "<r:resMD>", "</r:resMD>", md, sizeof md);  // bleibt verschlüsselt, genau so will ihn der Lautsprecher zurück
  if (!xml(ux, sizeof ux, u)) return gut(1);
  // Sender laufen ohne Warteschlange, alles andere kommt hinein
  static const char* const sender[] = {"x-sonosapi-stream:", "x-sonosapi-radio:", "x-sonosapi-hls:", "x-rincon-mp3radio:", "x-rincon-stream:", "hls-radio:", "aac:", "http:", "https:"};
  bool direkt = false;
  for (const char* s : sender) direkt |= !strncmp(u, s, strlen(s));
  if (direkt) {
    if (snprintf(innen, sizeof innen, "<CurrentURI>%s</CurrentURI><CurrentURIMetaData>%s</CurrentURIMetaData>", ux, md) >= static_cast<int>(sizeof innen)) return gut(1);
    return gut(spieler(c, "SetAVTransportURI", innen)) && gut(spieler(c, "Play", "<Speed>1</Speed>"));
  }
  if (snprintf(innen, sizeof innen, "<EnqueuedURI>%s</EnqueuedURI><EnqueuedURIMetaData>%s</EnqueuedURIMetaData><DesiredFirstTrackNumberEnqueued>0</DesiredFirstTrackNumberEnqueued><EnqueueAsNext>0</EnqueueAsNext>", ux, md) >= static_cast<int>(sizeof innen)) return gut(1);
  return leeren(c) && gut(spieler(c, "AddURIToQueue", innen)) && abspielen(c, 1);
}
bool Boxen::abspielen(int c, int nr) {
  char t[160];
  snprintf(t, sizeof t, "<CurrentURI>x-rincon-queue:%s#0</CurrentURI><CurrentURIMetaData></CurrentURIMetaData>", b[c].id);
  if (!gut(spieler(c, "SetAVTransportURI", t))) return false;
  if (nr > 1) { snprintf(t, sizeof t, "<Unit>TRACK_NR</Unit><Target>%d</Target>", nr); if (!gut(spieler(c, "Seek", t))) return false; }
  return gut(spieler(c, "Play", "<Speed>1</Speed>"));
}
