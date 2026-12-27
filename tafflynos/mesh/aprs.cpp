// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
#include "aprs.h"

#include <stdarg.h>
#include <stdio.h>
#include <string.h>

#include "tafflynmesh.h"

namespace {
// Kennung des Programms im Zielfeld. APZ… ist für Versuche frei
constexpr const char* kZiel = "APZTFL,TCPIP*";
constexpr uint32_t kMinute = 60000;
bool um(uint32_t jetzt, uint32_t wann) { return static_cast<int32_t>(jetzt - wann) >= 0; }

// Grad und Minuten mit zwei Stellen, wie APRS sie will: 5039.60N/00647.40E, dazwischen die Tafel des Symbols
void ortText(char* z, size_t max, int32_t lat, int32_t lon, char tafel) {
  const uint32_t a = (static_cast<uint32_t>(lat < 0 ? -lat : lat) * 6u + 500) / 1000;
  const uint32_t o = static_cast<uint32_t>((static_cast<uint64_t>(lon < 0 ? -static_cast<int64_t>(lon) : lon) * 6 + 500) / 1000);
  snprintf(z, max, "%02u%02u.%02u%c%c%03u%02u.%02u%c", static_cast<unsigned>(a / 6000), static_cast<unsigned>(a % 6000 / 100), static_cast<unsigned>(a % 100), lat < 0 ? 'S' : 'N', tafel,
           static_cast<unsigned>(o / 6000), static_cast<unsigned>(o % 6000 / 100), static_cast<unsigned>(o % 100), lon < 0 ? 'W' : 'E');
}
// Namen kommen von Fremden über Funk: nur druckbares ASCII, Umlaute ausgeschrieben
void schlicht(char* z, size_t max, const char* s, bool nurKennung) {
  size_t n = 0;
  auto dazu = [&](char c) { if (n + 1 < max) z[n++] = c; };
  for (const uint8_t* q = reinterpret_cast<const uint8_t*>(s); *q; ++q) {
    if (*q == 0xC3 && q[1]) {
      ++q;
      const char* u = *q == 0xA4 ? "ae" : *q == 0xB6 ? "oe" : *q == 0xBC ? "ue" : *q == 0x84 ? "Ae" : *q == 0x96 ? "Oe" : *q == 0x9C ? "Ue" : *q == 0x9F ? "ss" : "";
      for (; *u; ++u) dazu(*u);
      continue;
    }
    const bool wort = (*q >= '0' && *q <= '9') || (*q >= 'A' && *q <= 'Z') || (*q >= 'a' && *q <= 'z') || *q == '-';
    if (wort || (!nurKennung && *q >= 32 && *q < 127 && *q != '|' && *q != '~')) dazu(static_cast<char>(*q));
  }
  z[n] = 0;
}
void nimm(char* z, size_t max, const char* s) { snprintf(z, max, "%s", s); }
}  // namespace

bool Aprs::rufzeichen(const char* s) {
  int n = 0, ziffern = 0, buchstaben = 0;
  for (; *s && *s != '-'; ++s, ++n) {
    if (*s >= '0' && *s <= '9') ++ziffern; else if (*s >= 'A' && *s <= 'Z') ++buchstaben; else return false;
  }
  if (n < 3 || n > 6 || !ziffern || !buchstaben) return false;
  if (!*s) return true;
  int k = 0;
  for (++s; *s; ++s, ++k) if (!((*s >= '0' && *s <= '9') || (*s >= 'A' && *s <= 'Z'))) return false;
  return k == 1 || k == 2;
}

void Aprs::scheitere(uint32_t ms, Lage l) {
  netz_.trenne();
  da_ = darf_ = false;
  schritt_ = 0;
  lage_ = l;
  warte_ = warte_ ? (warte_ > 300000 ? 600000 : warte_ * 2) : 10000;
  wieder_ = ms + warte_;
}

bool Aprs::sende(const char* fmt, ...) {
  char t[400];
  va_list a;
  va_start(a, fmt);
  const int n = vsnprintf(t, sizeof t - 2, fmt, a);
  va_end(a);
  if (n <= 0 || n >= static_cast<int>(sizeof t) - 2) return false;
  t[n] = '\r', t[n + 1] = '\n';
  return netz_.schreibe(reinterpret_cast<const uint8_t*>(t), n + 2);
}

void Aprs::takt(uint32_t ms, const Werte& w) {
  if (!schritt_) {
    if (!wahl_.host[0] || !wahl_.ruf[0]) { lage_ = Lage::Aus; return; }
    if (wieder_ && !um(ms, wieder_)) return;
    if (lage_ == Lage::Aus) lage_ = Lage::Sucht;
    if (!netz_.verbinde(wahl_.host, wahl_.port)) return scheitere(ms, Lage::Server);
    ms = static_cast<uint32_t>(tafflynmesh::ms());  // verbinde() hat vielleicht gewartet
    schritt_ = 1, p_ = 0, zuLang_ = false, zuletzt_ = ms;
    return;
  }
  lies(ms);
  if (!schritt_) return;
  // Der Server meldet sich alle 20 s. Bleibt es still, ist die Leitung tot
  if (!netz_.verbunden() || um(ms, zuletzt_ + (da_ ? 2 * kMinute : 20000))) return scheitere(ms, da_ ? Lage::Sucht : Lage::Server);
  if (da_ && darf_ && um(ms, sendeAb_)) {
    sendeAb_ = ms + 3000;  // nie mehr als alle drei Sekunden etwas
    if (naechstes(ms, w)) ++gesendet_;
  }
}

void Aprs::lies(uint32_t ms) {
  uint8_t b[512];
  for (int runde = 0; runde < 8 && schritt_; ++runde) {
    const int n = netz_.lies(b, sizeof b);
    if (n <= 0) return;
    zuletzt_ = ms;
    for (int i = 0; i < n && schritt_; ++i) {
      if (b[i] == '\n' || b[i] == '\r') {
        puffer_[p_] = 0;
        if (p_ && !zuLang_) zeile(puffer_, ms);
        p_ = 0, zuLang_ = false;
      } else if (!b[i]) {
        zuLang_ = true;
      } else if (p_ + 1 < sizeof puffer_) {
        puffer_[p_++] = static_cast<char>(b[i]);
      } else {
        zuLang_ = true;
      }
    }
  }
}

Aprs::Fund* Aprs::fund(const char* name, size_t l, uint32_t ms) {
  while (l && name[l - 1] == ' ') --l;
  if (!l || l > 9) return nullptr;
  if (!f_) f_ = new Fund[kFunde];
  if (!f_) return nullptr;
  int i = 0;
  while (i < n_ && (strlen(f_[i].name) != l || memcmp(f_[i].name, name, l))) ++i;
  if (i == n_) {
    if (n_ < kFunde) ++n_;
    else { i = 0; for (int k = 1; k < n_; ++k) if (ms - f_[k].wann > ms - f_[i].wann) i = k; }
    f_[i] = {};
    memcpy(f_[i].name, name, l);
  }
  f_[i].wann = ms;
  return &f_[i];
}

void Aprs::zeile(char* z, uint32_t ms) {
  if (*z == '#') {
    if (schritt_ == 1) {
      char filter[60] = "";
      if (wahl_.umkreis && wahl_.ort) {
        const int32_t a = grob(wahl_.lat) / 10000, o = grob(wahl_.lon) / 10000;
        snprintf(filter, sizeof filter, " filter r/%s%d.%02d/%s%d.%02d/%u", a < 0 ? "-" : "", static_cast<int>((a < 0 ? -a : a) / 100), static_cast<int>((a < 0 ? -a : a) % 100), o < 0 ? "-" : "",
                 static_cast<int>((o < 0 ? -o : o) / 100), static_cast<int>((o < 0 ? -o : o) % 100), wahl_.umkreis);
      }
      if (!sende("user %s pass %s vers TafflynMesh 1%s", wahl_.ruf, wahl_.code[0] ? wahl_.code : "-1", filter)) return scheitere(ms, Lage::Server);
      schritt_ = 2;
    } else if (!strncmp(z, "# logresp ", 10)) {
      da_ = true, warte_ = 0, lage_ = Lage::Da;
      darf_ = wahl_.code[0] && strstr(z, " verified");  // „unverified“ hat davor kein Leerzeichen
      sendeAb_ = ortAb_ = messAb_ = namenAb_ = ms;
    }
    return;
  }
  if (!da_) return;
  // ABSENDER>ZIEL,WEG:INHALT
  char* gr = strchr(z, '>');
  char* dp = gr ? strchr(gr, ':') : nullptr;
  if (!dp || gr == z || gr - z > 9 || !dp[1]) return;
  *gr = *dp = 0;
  char* ziel = gr + 1;
  if (char* k = strchr(ziel, ',')) *k = 0;
  const char* d = dp + 1;
  const size_t l = strlen(d);
  Fund* f = nullptr;
  if (*d == ':') {  // Nachricht. Nur die Beschreibung der eigenen Messwerte ist für uns, Privates bleibt liegen
    if (l < 16 || d[10] != ':') return;
    const int teil = !strncmp(d + 11, "PARM.", 5) ? 0 : !strncmp(d + 11, "UNIT.", 5) ? 1 : !strncmp(d + 11, "EQNS.", 5) ? 2 : -1;
    if (teil >= 0 && (f = fund(d + 1, 9, ms))) nimm(f->teile[teil], sizeof f->teile[teil], d + 16);
  } else if (*d == ';') {  // Objekt: neun Zeichen Name, * lebt, _ weg
    if (l < 27 || !(f = fund(d + 1, 9, ms))) return;
    if (d[10] == '_') { *f = f_[--n_]; return; }
    nimm(f->ort, sizeof f->ort, d);
  } else if (*d == ')') {
    const size_t e = strcspn(d + 1, "!_");
    if (e < 3 || e > 9 || !d[1 + e] || !(f = fund(d + 1, e, ms))) return;
    if (d[1 + e] == '_') { *f = f_[--n_]; return; }
    nimm(f->ort, sizeof f->ort, d);
  } else if (strchr("!=/@`'", *d) && l > 8) {
    if ((f = fund(z, strlen(z), ms))) nimm(f->ort, sizeof f->ort, d);
  } else if (*d == '_') {
    if ((f = fund(z, strlen(z), ms))) nimm(f->wetter, sizeof f->wetter, d);
  } else if (*d == '>') {
    if ((f = fund(z, strlen(z), ms))) nimm(f->status, sizeof f->status, d + 1);
  } else if (!strncmp(d, "T#", 2)) {
    if ((f = fund(z, strlen(z), ms))) nimm(f->mess, sizeof f->mess, d);
  }
  if (f) nimm(f->von, sizeof f->von, z), nimm(f->ziel, sizeof f->ziel, ziel);
}

bool Aprs::naechstes(uint32_t ms, const Werte& w) {
  if (wahl_.eigene && wahl_.ort) {
    const tafflynmesh::Ich ich = tafflynmesh::ich();
    if (um(ms, ortAb_)) {
      ortAb_ = ms + 30 * kMinute;
      char o[24], n[25];
      ortText(o, sizeof o, grob(wahl_.lat), grob(wahl_.lon), '/');
      schlicht(n, sizeof n, tafflynmesh::name(), false);
      return sende("%s>%s:!%sr%s MeshCore-Repeater %d Stationen", wahl_.ruf, kZiel, o, n, ich.frisch);
    }
    if (um(ms, namenAb_)) {  // Namen, Einheiten und Umrechnung der Messwerte, alle sechs Stunden
      static const char* const t[] = {"PARM.CPU,Temp,RAM,Akku,Luft", "UNIT.%,C,%,V,%", "EQNS.0,1,0,0,1,0,0,1,0,0,0.02,0,0,0.1,0"};
      const char* q = t[nr_ % 3];
      if (++nr_ % 3 == 0) namenAb_ = ms + 360 * kMinute;
      return sende("%s>%s::%-9s:%s", wahl_.ruf, kZiel, wahl_.ruf, q);
    }
    if (um(ms, messAb_)) {
      messAb_ = ms + 10 * kMinute;
      static uint32_t folge = 0;
      auto byte = [](uint32_t v) { return static_cast<unsigned>(v > 255 ? 255 : v); };
      return sende("%s>%s:T#%03u,%03u,%03u,%03u,%03u,%03u,00000000", wahl_.ruf, kZiel, static_cast<unsigned>(folge++ % 1000), byte(w.last), byte(w.grad), byte(w.speicher), byte(ich.akkuMv / 20), byte(ich.promille));
    }
  }
  return wahl_.mesh && station(ms);
}

// Eine Station, die seit der letzten Meldung wieder zu hören war, jede höchstens alle halbe Stunde
bool Aprs::station(uint32_t ms) {
  const uint32_t jetzt = plattform::uhrzeit();
  if (!jetzt) return false;
  const int n = tafflynmesh::stationen();
  for (int i = 0; i < n; ++i) {
    const tafflynmesh::Station q = tafflynmesh::station(i);
    if (!q.ort || q.her > 86400 || (q.art == 1 && !wahl_.teilnehmer) || !q.name[0]) continue;
    int k = 0;
    while (k < gN_ && memcmp(g_[k].id, q.id, 6)) ++k;
    if (k < gN_ && (ms - g_[k].wann < 30 * kMinute || ms - g_[k].wann <= q.her * 1000)) continue;
    if (k == gN_) {
      if (gN_ < kGemeldet) ++gN_;
      else { k = 0; for (int j = 1; j < gN_; ++j) if (ms - g_[j].wann > ms - g_[k].wann) k = j; }
    }
    memcpy(g_[k].id, q.id, 6), g_[k].wann = ms;
    // Der Name auf der Karte hat neun Zeichen. Heißen zwei gleich, entscheidet die Kennung
    char name[10], lang[33], o[24], wie[24];
    schlicht(name, sizeof name, q.name, true);
    bool doppelt = strlen(name) < 3;
    for (int j = 0; j < n && !doppelt; ++j) {
      if (j == i) continue;
      char x[10];
      schlicht(x, sizeof x, tafflynmesh::station(j).name, true);
      doppelt = !strcmp(x, name);
    }
    if (doppelt) name[4] = 0, snprintf(name + strlen(name), 6, "-%02X%02X", q.id[0], q.id[1]);
    ortText(o, sizeof o, q.lat, q.lon, '/');
    if (q.nah) snprintf(wie, sizeof wie, "direkt %ddBm SNR%d", q.rssi, q.snr); else if (q.mqtt) strcpy(wie, "MQTT"); else snprintf(wie, sizeof wie, "%u Hops", q.stationen);
    schlicht(lang, sizeof lang, q.name, false);
    const uint32_t t = jetzt - q.her;
    // Bemerkung bei Objekten: höchstens 43 Zeichen
    char text[44];
    snprintf(text, sizeof text, "MC %s %s %s", q.art == 2 ? "Repeater" : q.art == 3 ? "Raum" : q.art == 4 ? "Sensor" : "Teilnehmer", wie, lang);
    tafflynmesh::Tag d = tafflynmesh::tag(t);
    return sende("%s>%s:;%-9s*%02u%02u%02uz%s%c%s", wahl_.ruf, kZiel, name, d.tag, d.stunde, d.minute, o, q.art == 2 ? 'r' : q.art == 1 ? '[' : q.art == 3 ? '-' : 'I', text);
  }
  return false;
}

size_t Aprs::json(char* ziel, size_t max) const {
  size_t n = 0;
  auto z = [&](char c) { if (n + 1 < max) ziel[n++] = c; };
  auto roh = [&](const char* s) { for (; *s; ++s) z(*s); };
  auto wort = [&](const char* s) {  // Bytes, wie sie kamen. Die Seite macht daraus UTF-8
    z('"');
    for (; *s; ++s) {
      const uint8_t c = static_cast<uint8_t>(*s);
      if (c >= 32 && c < 127 && c != '"' && c != '\\' && c != '<') { z(*s); continue; }
      char t[8];
      snprintf(t, sizeof t, "\\u%04x", c);
      roh(t);
    }
    z('"');
  };
  roh("{\"liste\":[");
  const uint32_t ms = static_cast<uint32_t>(tafflynmesh::ms());
  for (int i = 0; i < n_ && n + 6100 < max; ++i) {  // so lang kann ein Eintrag schlimmstenfalls werden
    const Fund& f = f_[i];
    if (i) z(',');
    z('['), wort(f.name), z(','), wort(f.von), z(','), wort(f.ziel);
    char t[16];
    snprintf(t, sizeof t, ",%lu", static_cast<unsigned long>((ms - f.wann) / 1000));
    roh(t);
    const char* const s7[] = {f.ort, f.wetter, f.status, f.mess, f.teile[0], f.teile[1], f.teile[2]};
    for (const char* s : s7) z(','), wort(s);
    z(']');
  }
  roh("]}");
  ziel[n] = 0;
  return n;
}
