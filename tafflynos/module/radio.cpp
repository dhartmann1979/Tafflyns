// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
#include "radio.h"
#include "xmltext.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static const char* ohneArt(const char* u) { const char* p = strstr(u, "://"); return p ? p + 3 : u; }

bool Radio::taugt(const char* name, const char* url) {
  if (!name[0] || strlen(name) >= sizeof Sender::name || strlen(url) >= sizeof Sender::url || (strncmp(url, "http://", 7) && strncmp(url, "https://", 8))) return false;
  if (!*ohneArt(url) || *ohneArt(url) == '/') return false;
  for (const char* p = url; *p; ++p) if (*p <= ' ' || *p > 126 || strchr("<>\"'\\", *p)) return false;
  for (const char* p = name; *p; ++p) if ((*p >= 0 && *p < ' ') || *p == 127) return false;
  return true;
}

int Radio::seife(const char* dienst, const char* aktion, const char* innen) {
  char* const b = senden_;
  char url[100], k[240];
  snprintf(url, sizeof url, "http://%s%s/MediaRenderer/%s/Control", sonos, strchr(sonos, ':') ? "" : ":1400", dienst);
  snprintf(k, sizeof k, "Content-Type: text/xml; charset=\"utf-8\"\r\nSOAPACTION: \"urn:schemas-upnp-org:service:%s:1#%s\"\r\n", dienst, aktion);
  const int l = snprintf(b, sizeof senden_, "<?xml version=\"1.0\"?><s:Envelope xmlns:s=\"http://schemas.xmlsoap.org/soap/envelope/\" s:encodingStyle=\"http://schemas.xmlsoap.org/soap/encoding/\"><s:Body><u:%s xmlns:u=\"urn:schemas-upnp-org:service:%s:1\"><InstanceID>0</InstanceID>%s</u:%s></s:Body></s:Envelope>", aktion, dienst, innen, aktion);
  if (l < 0 || l >= static_cast<int>(sizeof senden_)) return 1;
  const Http::Teil t{b, static_cast<size_t>(l)};
  size_t m;
  return http_.ruf("POST", url, k, &t, 1, p_, max_, &m, 5000);
}
bool Radio::feld(const char* f, char* z, size_t max) const {
  char a[48], e[48];
  snprintf(a, sizeof a, "<%s>", f), snprintf(e, sizeof e, "</%s>", f);
  const bool gut = zwischen(p_, a, e, z, max);
  entxml(z);
  return gut;
}
bool Radio::scheitere(int s) {
  snprintf(fehler_, sizeof fehler_, "%s", s ? "Der Lautsprecher lehnt ab. In der Sonos-App muss UPnP erlaubt sein." : "Der Lautsprecher ist nicht erreichbar.");
  if (!s) lage_ = Lage::Unbekannt;
  return false;
}
int Radio::lage(char* z, size_t max) {
  *z = 0;
  const int s = seife("AVTransport", "GetTransportInfo", "");
  if (s == 200) feld("CurrentTransportState", z, max);
  lage_ = s != 200 ? Lage::Unbekannt : !strcmp(z, "PLAYING") ? Lage::Spielt : !strcmp(z, "TRANSITIONING") ? Lage::Laedt : !strcmp(z, "PAUSED_PLAYBACK") ? Lage::Pause : Lage::Aus;
  return s;
}

bool Radio::spiele(int nr) {
  if (nr < 0 || nr >= n) return false;
  if (!sonos[0]) return snprintf(fehler_, sizeof fehler_, "Wähle zuerst unter „Sprache“ einen Lautsprecher aus."), false;
  const Sender s = sender[nr];
  char name[400], adr[1300], didl[1200], innen[2 * sizeof didl], b[4200], z[24];
  if (!xml(name, sizeof name, s.name) || !xml(adr, sizeof adr, ohneArt(s.url))) return scheitere(1);
  // Die Beschreibung sorgt dafür, dass die Sonos-App den Sendernamen zeigt
  snprintf(didl, sizeof didl, "<DIDL-Lite xmlns:dc=\"http://purl.org/dc/elements/1.1/\" xmlns:upnp=\"urn:schemas-upnp-org:metadata-1-0/upnp/\" xmlns:r=\"urn:schemas-rinconnetworks-com:metadata-1-0/\" xmlns=\"urn:schemas-upnp-org:metadata-1-0/DIDL-Lite/\">"
    "<item id=\"R:0/0/0\" parentID=\"R:0/0\" restricted=\"true\"><dc:title>%s</dc:title><upnp:class>object.item.audioItem.audioBroadcast</upnp:class><desc id=\"cdudn\" nameSpace=\"urn:schemas-rinconnetworks-com:metadata-1-0/\">SA_RINCON65031_</desc></item></DIDL-Lite>", name);
  if (!xml(innen, sizeof innen, didl)) return scheitere(1);
  int r = 0;
  // Erst als Radio, das zeigt Titel und Sender. Was so nicht anläuft, bekommt er mit der unveränderten Adresse
  for (int v = 0; v < 2; ++v) {
    const size_t art = static_cast<size_t>(ohneArt(s.url) - s.url);
    snprintf(b, sizeof b, "<CurrentURI>%.*s%s</CurrentURI><CurrentURIMetaData>%s</CurrentURIMetaData>", v ? static_cast<int>(art) : 20, v ? s.url : "x-rincon-mp3radio://", adr, innen);
    r = seife("AVTransport", "SetAVTransportURI", b);
    if (!r) return scheitere(0);
    if (r == 200) r = seife("AVTransport", "Play", "<Speed>1</Speed>");
    if (!r) return scheitere(0);
    if (r != 200) continue;
    nr_ = nr, titel_[0] = 0, lage_ = Lage::Laedt;
    for (const unsigned long ab = plattform::ms(); plattform::ms() - ab < 9000;) {
      plattform::warte(400);
      if (neuer && plattform::ms() - ab > 700 && neuer(wer)) return fehler_[0] = 0, true;  // höchstens ein Wechsel je Sekunde, sonst verschluckt sich der Lautsprecher
      if (lage(z, sizeof z) == 200 && lage_ == Lage::Spielt) return fehler_[0] = 0, true;
      if (lage_ == Lage::Aus && plattform::ms() - ab > 2000) break;
    }
  }
  if (r != 200) return scheitere(r);
  snprintf(fehler_, sizeof fehler_, "Dieser Sender läuft auf dem Lautsprecher nicht an.");
  return false;
}
bool Radio::pause() {
  char z[24];
  const int s = lage(z, sizeof z);
  if (s != 200) return scheitere(s);
  int r;
  if (lage_ == Lage::Spielt || lage_ == Lage::Laedt) { r = seife("AVTransport", "Pause", ""); if (r && r != 200) r = seife("AVTransport", "Stop", ""); }  // manche Sender lassen sich nur anhalten
  else r = seife("AVTransport", "Play", "<Speed>1</Speed>");
  if (r != 200) return scheitere(r);
  plattform::warte(300);
  return schaue();
}
bool Radio::naechster(int schritt) {
  if (!n) return snprintf(fehler_, sizeof fehler_, "Es ist noch kein Sender da."), false;
  return spiele(nr_ < 0 || nr_ >= n ? 0 : ((nr_ + schritt) % n + n) % n);
}
bool Radio::laut(int v) {
  char b[100];
  snprintf(b, sizeof b, "<Channel>Master</Channel><DesiredVolume>%d</DesiredVolume>", v);
  const int s = seife("RenderingControl", "SetVolume", b);
  if (s != 200) return scheitere(s);
  laut_ = v;
  return true;
}
bool Radio::schaue() {
  if (!sonos[0]) return lage_ = Lage::Unbekannt, false;
  char z[24], u[sizeof Sender::url + 40];
  const int s = lage(z, sizeof z);
  if (s != 200) return scheitere(s);
  if (strcmp(nameVon_, sonos)) {
    char url[80];
    size_t m;
    snprintf(url, sizeof url, "http://%s%s/xml/device_description.xml", sonos, strchr(sonos, ':') ? "" : ":1400");
    if (http_.hole(url, "", p_, max_, &m, 5000) == 200 && feld("roomName", name_, sizeof name_)) strcpy(nameVon_, sonos);
  }
  if (seife("AVTransport", "GetMediaInfo", "") == 200) {
    feld("CurrentURI", u, sizeof u);
    nr_ = -1;
    for (int i = 0; i < n && nr_ < 0; ++i) if (u[0] && !strcmp(ohneArt(u), ohneArt(sender[i].url))) nr_ = i;
  }
  titel_[0] = 0;
  char* const m = lesen_;
  if ((lage_ == Lage::Spielt || lage_ == Lage::Pause) && seife("AVTransport", "GetPositionInfo", "") == 200 && feld("TrackMetaData", m, sizeof lesen_)) {
    char a[200], k[200];
    if (zwischen(m, "<r:streamContent>", "</r:streamContent>", a, sizeof a) && a[0]) {
      entxml(a);
      if (!strncmp(a, "ZPSTR_", 6)) a[0] = 0;  // „verbindet noch“
      char* t = strstr(a, "|TITLE ");
      if (t && !strncmp(a, "TYPE=", 5)) {      // „TYPE=SNG|TITLE …|ARTIST …|ALBUM …“
        zwischen(a, "|ARTIST ", "|", k, sizeof k);
        t += 7;
        if (char* e = strchr(t, '|')) *e = 0;
        if (k[0] && t[0]) snprintf(m, sizeof lesen_, "%s - %s", k, t); else snprintf(m, sizeof lesen_, "%s", t);
        kopiere(titel_, sizeof titel_, m);
      } else kopiere(titel_, sizeof titel_, a);
    } else if (nr_ < 0) {                       // keine Sendung von uns, sondern Musik
      zwischen(m, "<dc:creator>", "</dc:creator>", k, sizeof k), zwischen(m, "<dc:title>", "</dc:title>", a, sizeof a);
      entxml(k), entxml(a);
      snprintf(m, sizeof lesen_, "%s%s%s", k, k[0] && a[0] ? " - " : "", a);
      kopiere(titel_, sizeof titel_, m);
    }
  }
  if (seife("RenderingControl", "GetVolume", "<Channel>Master</Channel>") == 200 && feld("CurrentVolume", z, sizeof z)) laut_ = atoi(z);
  fehler_[0] = 0;
  return true;
}

bool Radio::suche(Http& h, const char* name, char* p, size_t max, Fund* funde, int* n, int hoechstens, char* fehler, size_t fmax) {
  *n = 0;
  *fehler = 0;
  char q[260], url[480];
  if (name[0] && !urlText(q, sizeof q, name)) return snprintf(fehler, fmax, "Der Name ist zu lang."), false;
  int s = 0;
  static const char* const kWo[] = {"all", "de1", "fi1"};
  for (const char* wo : kWo) {
    snprintf(url, sizeof url, "https://%s.api.radio-browser.info/json/stations/search?%s%s&order=clickcount&reverse=true&hidebroken=true&limit=30", wo, name[0] ? "name=" : "countrycode=DE", name[0] ? q : "");
    size_t l;
    if ((s = h.hole(url, "", p, max, &l, 12000)) == 200) break;
  }
  if (s != 200) return snprintf(fehler, fmax, "Das Senderverzeichnis ist gerade nicht erreichbar."), false;
  for (Json j = Json(p)[0]; j && *n < hoechstens; j = j.weiter()) {
    Fund f;
    char t[200], c[16];
    if (j["hls"].zahl() || !j["codec"].text(c, sizeof c) || (strcmp(c, "MP3") && strncmp(c, "AAC", 3))) continue;  // das spielt der Sonos sicher
    if (!j["url_resolved"].text(f.s.url, sizeof f.s.url) && !j["url"].text(f.s.url, sizeof f.s.url)) continue;
    if (!j["name"].text(t, sizeof t) && !t[0]) continue;
    const char* a = t;
    while (*a && (*a == ' ' || (*a > 0 && *a < 32))) ++a;
    for (char* k = t; *k; ++k) if (*k > 0 && *k < 32) *k = ' ';
    kopiere(f.s.name, sizeof f.s.name, a);
    for (size_t k = strlen(f.s.name); k && f.s.name[k - 1] == ' ';) f.s.name[--k] = 0;
    if (!taugt(f.s.name, f.s.url)) continue;
    bool doppelt = false;
    for (int i = 0; i < *n; ++i) doppelt |= !strcmp(ohneArt(funde[i].s.url), ohneArt(f.s.url));
    if (doppelt) continue;
    if (!j["favicon"].text(f.s.logo, sizeof f.s.logo) || !senderbild::taugt(f.s.logo)) f.s.logo[0] = 0;
    if (!j["homepage"].text(f.s.seite, sizeof f.s.seite) || !senderbild::taugt(f.s.seite)) f.s.seite[0] = 0;
    if (!j["country"].text(t, sizeof t)) t[0] = 0;
    kopiere(f.land, sizeof f.land, !strcmp(t, "Germany") ? "Deutschland" : !strcmp(t, "Austria") ? "Österreich" : !strcmp(t, "Switzerland") ? "Schweiz" : t);
    const int b = j["bitrate"].zahl();
    if (b > 0) snprintf(f.art, sizeof f.art, "%s %d", c, b); else snprintf(f.art, sizeof f.art, "%s", c);
    funde[(*n)++] = f;
  }
  return true;
}

void Radio::zeige(Lage lage, const char* quelle, const char* titel, const char* name, int laut, const char* fehler) {
  lage_ = lage, laut_ = laut, nr_ = -1;
  for (int i = 0; *quelle && i < n; ++i) if (!strcmp(sender[i].name, quelle)) nr_ = i;
  snprintf(titel_, sizeof titel_, "%s", titel), snprintf(name_, sizeof name_, "%s", name), snprintf(nameVon_, sizeof nameVon_, "%s", sonos), snprintf(fehler_, sizeof fehler_, "%s", fehler);
}
void Radio::json(Schreiber& s) const {
  static const char* const kLage[] = {"unbekannt", "aus", "pause", "laedt", "spielt"};
  s.f("{\"lautsprecher\":"), s.text(!sonos[0] ? "" : !strcmp(nameVon_, sonos) ? name_ : sonos[1] == '-' ? "Lautsprecher" : "Sonos");
  s.f(",\"lage\":\"%s\",\"nr\":%d,\"laut\":%d,\"titel\":", kLage[static_cast<int>(lage_)], nr_, laut_), s.text(titel_);
  s.f(",\"fehler\":"), s.text(fehler_), s.f(",\"sender\":[");
  for (int i = 0; i < n; ++i) s.f("%s{\"name\":", i ? "," : ""), s.text(sender[i].name), s.f(",\"url\":"), s.text(sender[i].url), s.f(","), bild(s, i), s.f("}");
  s.f("]}");
}
void Radio::bild(Schreiber& s, int i) const {
  s.f("\"logo\":"), s.text(sender[i].logo), s.f(",\"kam\":"), s.text(sender[i].kam), s.f(",\"kamart\":%d", static_cast<int>(senderbild::art(sender[i].kam)));
}
