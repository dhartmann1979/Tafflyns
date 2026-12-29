// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
#include "dlna.h"
#include "xmltext.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int Dlna::finde(const char* id) const { for (int i = 0; i < n; ++i) if (!strcmp(g[i].b.id, id)) return i; return -1; }

// ---------------------------------------------------------------- Suche
const char* Dlna::ruf() { return "M-SEARCH * HTTP/1.1\r\nHOST: 239.255.255.250:1900\r\nMAN: \"ssdp:discover\"\r\nMX: 2\r\nST: urn:schemas-upnp-org:device:MediaRenderer:1\r\n\r\n"; }
static const char* zeile(const char* t, const char* name) {  // Wert hinter „\nname:“, Groß und Klein egal
  for (; (t = strchr(t, '\n'));) {
    const char* q = name;
    for (++t; *q && (*t | 32) == *q; ++t) ++q;
    if (*q || *t != ':') continue;
    for (++t; *t == ' ';) ++t;
    return t;
  }
  return nullptr;
}
bool Dlna::antwort(const char* t, char* ort, size_t max) {
  if (strncmp(t, "HTTP/1.1 200", 12) || strstr(t, "Sonos/") || strstr(t, "ZonePlayer") || !strstr(t, ":MediaRenderer:")) return false;
  const char* p = zeile(t, "location");
  if (!p || strncmp(p, "http://", 7)) return false;
  const size_t l = strcspn(p, "\r\n \t");
  if (l >= max) return false;
  memcpy(ort, p, l), ort[l] = 0;
  return true;
}
// Macht aus einer Angabe im Gerät eine ganze Adresse
static bool adresse(char* z, size_t max, const char* grund, const char* w) {
  if (!*w) return false;
  if (!strncmp(w, "http://", 7)) return static_cast<size_t>(snprintf(z, max, "%s", w)) < max;
  const char* h = grund + 7;
  const size_t wirt = strcspn(h, "/") + 7;
  return static_cast<size_t>(snprintf(z, max, "%.*s%s%s", static_cast<int>(wirt), grund, *w == '/' ? "" : "/", w)) < max;
}
bool Dlna::kennen(const char* ort) {
  static Geraet x;
  size_t m;
  if (strncmp(ort, "http://", 7) || strlen(ort) >= sizeof x.ort || http_.hole(ort, "", p_, max_, &m, 4000) != 200) return false;
  x = Geraet();
  strcpy(x.ort, ort);
  char w[200], grund[128], schema[200] = "", schemaOrt[160] = "", modell[80] = "", marke[80] = "";
  if (!zwischen(p_, "<URLBase>", "</URLBase>", grund, sizeof grund) || strncmp(grund, "http://", 7)) strcpy(grund, ort);
  zwischen(p_, "<manufacturer>", "</manufacturer>", marke, sizeof marke), entxml(marke);
  zwischen(p_, "<modelName>", "</modelName>", modell, sizeof modell), entxml(modell);
  if (!strncmp(marke, "Sonos", 5)) return false;
  if (!zwischen(p_, "<friendlyName>", "</friendlyName>", w, sizeof w)) return false;
  entxml(w), kopiere(x.b.name, sizeof x.b.name, w);
  if (!zwischen(p_, "<UDN>", "</UDN>", w, sizeof w)) return false;
  size_t k = 2;
  strcpy(x.b.id, "u-");
  for (const char* q = !strncmp(w, "uuid:", 5) ? w + 5 : w; *q && k + 1 < sizeof x.b.id; ++q) if ((*q >= '0' && *q <= '9') || ((*q | 32) >= 'a' && (*q | 32) <= 'z') || *q == '-') x.b.id[k++] = *q;
  x.b.id[k] = 0;
  if (k < 6 || !x.b.name[0]) return false;
  for (const char* p = p_; (p = strstr(p, "<service>")); ++p) {
    const char* e = strstr(p, "</service>");
    if (!e) break;
    const char *a = strstr(p, ":service:AVTransport:"), *r = strstr(p, ":service:RenderingControl:"), *c = strstr(p, "<controlURL>"), *s = strstr(p, "<SCPDURL>");
    if (!c || c > e || !zwischen(c, "<controlURL>", "</controlURL>", w, sizeof w)) continue;
    entxml(w);
    if (a && a < e && !x.spieler[0]) adresse(x.spieler, sizeof x.spieler, grund, w);
    if (r && r < e && !x.regler[0]) {
      adresse(x.regler, sizeof x.regler, grund, w);
      if (s && s < e && zwischen(s, "<SCPDURL>", "</SCPDURL>", schema, sizeof schema)) entxml(schema), adresse(schemaOrt, sizeof schemaOrt, grund, schema);
    }
  }
  if (!x.spieler[0] || !x.regler[0]) return false;
  // Marke und Modell, ohne die Marke zweimal zu nennen: „Denon Home 150“
  if (modell[0] && !strncmp(modell, marke, strlen(marke))) kopiere(x.b.marke, sizeof x.b.marke, modell);
  else snprintf(w, sizeof w, "%.80s%s%.80s", marke, marke[0] && modell[0] ? " " : "", modell), kopiere(x.b.marke, sizeof x.b.marke, w);
  // Manche zählen die Lautstärke nur bis 30 oder 50
  if (schemaOrt[0] && http_.hole(schemaOrt, "", p_, max_, &m, 4000) == 200) {
    const char* v = strstr(p_, "<name>Volume</name>");
    const char* e = v ? strstr(v, "</stateVariable>") : nullptr;
    const char* h = v ? strstr(v, "<maximum>") : nullptr;
    if (h && e && h < e && atoi(h + 9) > 0) x.voll = atoi(h + 9);
  }
  snprintf(x.b.ip, sizeof x.b.ip, "%.*s", static_cast<int>(strcspn(ort + 7, "/") < sizeof x.b.ip ? strcspn(ort + 7, "/") : sizeof x.b.ip - 1), ort + 7);
  strcpy(x.b.chef, x.b.id), x.b.typ = Box::kDlna;
  int i = finde(x.b.id);
  if (i < 0) { if (n == kGeraete) return false; i = n++; }
  else x.b.laut = g[i].b.laut, x.b.stumm = g[i].b.stumm, strcpy(x.b.sender, g[i].b.sender), strcpy(x.funk, g[i].funk);
  g[i] = x;
  return true;
}

// ---------------------------------------------------------------- Bedienen
int Dlna::seife(const char* wohin, const char* dienst, const char* aktion, const char* innen) {
  static char t[6400];
  char k[240];
  snprintf(k, sizeof k, "Content-Type: text/xml; charset=\"utf-8\"\r\nSOAPACTION: \"urn:schemas-upnp-org:service:%s:1#%s\"\r\n", dienst, aktion);
  const int l = snprintf(t, sizeof t, "<?xml version=\"1.0\" encoding=\"utf-8\"?><s:Envelope xmlns:s=\"http://schemas.xmlsoap.org/soap/envelope/\" s:encodingStyle=\"http://schemas.xmlsoap.org/soap/encoding/\"><s:Body><u:%s xmlns:u=\"urn:schemas-upnp-org:service:%s:1\"><InstanceID>0</InstanceID>%s</u:%s></s:Body></s:Envelope>", aktion, dienst, innen, aktion);
  if (l < 0 || l >= static_cast<int>(sizeof t)) return 1;
  const Http::Teil q{t, static_cast<size_t>(l)};
  size_t m;
  return http_.ruf("POST", wohin, k, &q, 1, p_, max_, &m, 5000);
}
bool Dlna::feld(const char* f, char* z, size_t max) const {
  char a[48], e[48];
  snprintf(a, sizeof a, "<%s>", f), snprintf(e, sizeof e, "</%s>", f);
  const bool da = zwischen(p_, a, e, z, max);
  entxml(z);
  return da;
}
static int sekunden(const char* t) {  // „0:03:21“ oder „0:03:21.500“, „NOT_IMPLEMENTED“ ist 0
  int v = 0, teil = 0;
  if (*t < '0' || *t > '9') return 0;
  for (; (*t >= '0' && *t <= '9') || *t == ':'; ++t) {
    if (*t == ':') v = (v + teil) * 60, teil = 0;
    else if (teil < 100000) teil = teil * 10 + *t - '0';
  }
  return v + teil;
}
bool Dlna::schaue(int i, Box& b, BoxStand& s, bool* fremd) {
  using L = BoxStand::Lage;
  char z[32], u[400];
  static char m[6000], a[400];
  *fremd = false;
  if (spieler(i, "GetTransportInfo") != 200) return s.lage = L::Unbekannt, false;
  feld("CurrentTransportState", z, sizeof z);
  s.lage = !strcmp(z, "PLAYING") ? L::Spielt : !strcmp(z, "TRANSITIONING") ? L::Laedt : !strncmp(z, "PAUSED", 6) ? L::Pause : L::Aus;
  s.titel[0] = s.kuenstler[0] = s.album[0] = s.bild[0] = s.quelle[0] = s.lied[0] = 0;
  s.stelle = s.dauer = s.nr = s.von = 0, s.schlange = s.zufall = s.wieder = false;
  if (regler(i, "GetVolume", "<Channel>Master</Channel>") == 200 && feld("CurrentVolume", z, sizeof z)) g[i].b.laut = b.laut = (atoi(z) * 100 + g[i].voll / 2) / g[i].voll;
  if (regler(i, "GetMute", "<Channel>Master</Channel>") == 200 && feld("CurrentMute", z, sizeof z)) g[i].b.stumm = b.stumm = z[0] == '1' || z[0] == 't';
  if (s.lage == L::Aus || spieler(i, "GetPositionInfo") != 200) return true;
  s.dauer = feld("TrackDuration", z, sizeof z) ? sekunden(z) : 0;
  s.stelle = feld("RelTime", z, sizeof z) ? sekunden(z) : 0;
  feld("TrackURI", u, sizeof u);
  feld("TrackMetaData", m, sizeof m);
  if (!u[0] && spieler(i, "GetMediaInfo") == 200) { feld("CurrentURI", u, sizeof u); if (!m[0]) feld("CurrentURIMetaData", m, sizeof m); }
  lied(s.lied, u);
  *fremd = u[0] && !s.lied[0];
  auto hole = [&](const char* von, const char* bis, char* ziel, size_t max) { if (zwischen(m, von, bis, a, sizeof a)) entxml(a), kopiere(ziel, max, a); };
  hole("<dc:title>", "</dc:title>", s.titel, sizeof s.titel), hole("<dc:creator>", "</dc:creator>", s.kuenstler, sizeof s.kuenstler), hole("<upnp:album>", "</upnp:album>", s.album, sizeof s.album);
  if (!s.kuenstler[0]) hole("<upnp:artist>", "</upnp:artist>", s.kuenstler, sizeof s.kuenstler);
  if (u[0] && !strcmp(u, g[i].funk)) *fremd = false, strcpy(s.quelle, g[i].b.sender), s.dauer = 0;
  if (!strcmp(s.titel, s.quelle)) s.titel[0] = 0;
  const char* w = strstr(m, "<upnp:albumArtURI");
  if (w && (w = strchr(w, '>')) && zwischen(w, ">", "</upnp:albumArtURI>", a, sizeof a) && !strncmp(a, "http", 4)) entxml(a), kopiere(s.bild, sizeof s.bild, a);
  return true;
}
bool Dlna::laut(int i, int v) {
  char t[100];
  snprintf(t, sizeof t, "<Channel>Master</Channel><DesiredVolume>%d</DesiredVolume>", (v * g[i].voll + 50) / 100);
  return regler(i, "SetVolume", t) == 200 && (g[i].b.laut = v, true);
}
bool Dlna::stumm(int i, bool an) {
  char t[100];
  snprintf(t, sizeof t, "<Channel>Master</Channel><DesiredMute>%d</DesiredMute>", an);
  return regler(i, "SetMute", t) == 200 && (g[i].b.stumm = an, true);
}
bool Dlna::tu(int i, const char* was) { return spieler(i, was, strcmp(was, "Play") ? "" : "<Speed>1</Speed>") == 200; }
bool Dlna::springe(int i, int s) {
  char t[100];
  snprintf(t, sizeof t, "<Unit>REL_TIME</Unit><Target>%d:%02d:%02d</Target>", s / 3600, s / 60 % 60, s % 60);
  return spieler(i, "Seek", t) == 200;
}
bool Dlna::los(int i, const char* url, const char* beschreibung) {  // beide schon für XML verpackt
  static char innen[6000];
  if (snprintf(innen, sizeof innen, "<CurrentURI>%s</CurrentURI><CurrentURIMetaData>%s</CurrentURIMetaData>", url, beschreibung) >= static_cast<int>(sizeof innen)) return false;
  int s = spieler(i, "SetAVTransportURI", innen);
  if (s && s != 200) spieler(i, "Stop"), plattform::warte(300), s = spieler(i, "SetAVTransportURI", innen);  // manche wechseln nur, wenn nichts spielt
  if (s != 200) return false;
  for (int v = 0; v < 6; ++v) {  // und manche brauchen einen Moment, bis sie loslegen können
    s = spieler(i, "Play", "<Speed>1</Speed>");
    if (s == 200) return true;
    if (!s) return false;
    plattform::warte(400);
  }
  return false;
}
static const char kDidl[] = "<DIDL-Lite xmlns=\"urn:schemas-upnp-org:metadata-1-0/DIDL-Lite/\" xmlns:dc=\"http://purl.org/dc/elements/1.1/\" xmlns:upnp=\"urn:schemas-upnp-org:metadata-1-0/upnp/\"><item id=\"1\" parentID=\"0\" restricted=\"1\"><dc:title>%s</dc:title>%s%s%s%s%s%s<upnp:class>object.item.audioItem.%s</upnp:class><res protocolInfo=\"http-get:*:%s:*\"%s>%s</res></item></DIDL-Lite>";
bool Dlna::lade(int i, const BoxTitel& t) {
  static char didl[3400], dx[5000], ti[500], ku[400], al[400], bi[300], ad[300];
  char dauer[40] = "";
  if (!xml(ti, sizeof ti, t.titel[0] ? t.titel : "TafflynOS") || (t.kuenstler[0] && !xml(ku, sizeof ku, t.kuenstler)) || (t.album[0] && !xml(al, sizeof al, t.album)) || (t.bild[0] && !xml(bi, sizeof bi, t.bild)) || !xml(ad, sizeof ad, t.url)) return false;
  char k2[440] = "", a2[440] = "", b2[360] = "";
  if (t.kuenstler[0]) snprintf(k2, sizeof k2, "<dc:creator>%s</dc:creator>", ku);
  if (t.album[0]) snprintf(a2, sizeof a2, "<upnp:album>%s</upnp:album>", al);
  if (t.bild[0]) snprintf(b2, sizeof b2, "<upnp:albumArtURI>%s</upnp:albumArtURI>", bi);
  if (t.dauer) snprintf(dauer, sizeof dauer, " duration=\"%d:%02d:%02d\"", t.dauer / 3600, t.dauer / 60 % 60, t.dauer % 60);
  const int l = snprintf(didl, sizeof didl, kDidl, ti, k2, t.kuenstler[0] ? "<upnp:artist>" : "", t.kuenstler[0] ? ku : "", t.kuenstler[0] ? "</upnp:artist>" : "", a2, b2, "musicTrack", t.art, dauer, ad);
  return l > 0 && l < static_cast<int>(sizeof didl) && xml(dx, sizeof dx, didl) && los(i, ad, dx);
}
bool Dlna::sender(int i, const char* name, const char* url, const char* logo) {
  static char didl[2600], dx[4000], ad[1300], n2[400], lo[900], u[sizeof Geraet::funk];
  if (!xml(n2, sizeof n2, name) || (*logo && !xml(lo, sizeof lo, logo))) return false;
  char b2[960] = "";
  if (*logo) snprintf(b2, sizeof b2, "<upnp:albumArtURI>%s</upnp:albumArtURI>", lo);
  kopiere(u, sizeof u, url);
  for (int v = 0; v < 2; ++v) {
    if (!xml(ad, sizeof ad, u)) return false;
    const int l = snprintf(didl, sizeof didl, kDidl, n2, "", "", "", "", "", b2, "audioBroadcast", strstr(url, "aac") ? "audio/aac" : "audio/mpeg", "", ad);
    if (l > 0 && l < static_cast<int>(sizeof didl) && xml(dx, sizeof dx, didl) && los(i, ad, dx)) return strcpy(g[i].funk, u), kopiere(g[i].b.sender, sizeof g[i].b.sender, name), true;
    if (strncmp(url, "https://", 8)) return false;
    snprintf(u, sizeof u, "http://%s", url + 8);  // ältere Geräte können kein https, viele Sender gibt es auch ohne
  }
  return false;
}
bool Dlna::ansage(int i, const char* url, unsigned dauer, int laut_) {
  // Merken, was gerade läuft. Die Texte bleiben so verpackt, wie sie kommen, und gehen genauso zurück
  static char alt[1200], beschreibung[4000];
  char z[24] = "", stelle[24] = "", war[8] = "";
  alt[0] = beschreibung[0] = 0;
  if (spieler(i, "GetTransportInfo") != 200) return false;
  feld("CurrentTransportState", z, sizeof z);
  const bool lief = !strcmp(z, "PLAYING") || !strcmp(z, "TRANSITIONING"), pause = !strncmp(z, "PAUSED", 6);
  if ((lief || pause) && spieler(i, "GetMediaInfo") == 200) zwischen(p_, "<CurrentURI>", "</CurrentURI>", alt, sizeof alt), zwischen(p_, "<CurrentURIMetaData>", "</CurrentURIMetaData>", beschreibung, sizeof beschreibung);
  if (alt[0] && spieler(i, "GetPositionInfo") == 200) feld("RelTime", stelle, sizeof stelle);
  if (laut_ && regler(i, "GetVolume", "<Channel>Master</Channel>") == 200) feld("CurrentVolume", war, sizeof war);
  BoxTitel t{};
  kopiere(t.url, sizeof t.url, url), strcpy(t.titel, "Ansage"), t.art = "audio/wav";
  if (war[0]) laut(i, laut_);
  const bool gut = lade(i, t);
  if (gut) {
    const unsigned long ab = plattform::ms();
    bool an = false;
    while (plattform::ms() - ab < dauer + 8000) {
      plattform::warte(400);
      if (spieler(i, "GetTransportInfo") != 200 || !feld("CurrentTransportState", z, sizeof z)) continue;
      if (!strcmp(z, "PLAYING")) an = true;
      else if (strcmp(z, "TRANSITIONING") && (an || plattform::ms() - ab > 4000)) break;
    }
  }
  if (war[0]) { char r[100]; snprintf(r, sizeof r, "<Channel>Master</Channel><DesiredVolume>%s</DesiredVolume>", war), regler(i, "SetVolume", r), g[i].b.laut = (atoi(war) * 100 + g[i].voll / 2) / g[i].voll; }
  if (alt[0] && los(i, alt, beschreibung)) {
    const int s = sekunden(stelle);
    if (s > 1) plattform::warte(600), springe(i, s);
    if (pause) spieler(i, "Pause");
  }
  return gut;
}
