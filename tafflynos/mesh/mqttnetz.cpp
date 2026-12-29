// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
#include "mqttnetz.h"

#include <stdio.h>
#include <string.h>

#include <SHA256.h>
#include <Utils.h>

#include "tafflynmesh.h"

static bool um(uint32_t jetzt, uint32_t wann) { return static_cast<int32_t>(jetzt - wann) >= 0; }

bool MqttZugang::scheitere(uint32_t ms, Lage l) {
  netz_.trenne();
  schritt_ = 0;
  lage_ = l;
  warte_ = warte_ ? (warte_ > 150000 ? 300000 : warte_ * 2) : 5000;  // immer seltener, höchstens alle fünf Minuten
  wieder_ = ms + warte_;
  return false;
}

bool MqttZugang::takt(uint32_t ms, const char* kennung, const char* willeThema, const char* wille, bool bleibt) {
  if (schritt_ == 5) {
    mqtt.takt(ms);
    if (mqtt.da()) return false;
    warte_ = 0;
    return scheitere(ms, Lage::Sucht);
  }
  if (!schritt_) {
    if (!ziel_.host[0]) return lage_ = Lage::Aus, false;
    if (wieder_ && !um(ms, wieder_)) return false;
    if ((ziel_.tls || ziel_.unterschrift) && !plattform::uhrzeit()) return lage_ = Lage::Uhr, wieder_ = ms + 2000, false;
    if (lage_ == Lage::Aus || lage_ == Lage::Uhr) lage_ = Lage::Sucht;
    if (!netz_.verbinde(ziel_.host, ziel_.port)) return scheitere(ms, Lage::Name);
    ab_ = ms = static_cast<uint32_t>(tafflynmesh::ms());  // verbinde() hat vielleicht gewartet
    schritt_ = 1;
    if (ziel_.tls && !tls_.beginne(ziel_.host, plattform::uhrzeit())) return scheitere(ms, Lage::Sucht);
  }
  if (schritt_ == 1 && (!ziel_.tls || tls_.bereit())) {
    schritt_ = 2;
    if (ziel_.ws && !ws().beginne(ziel_.host, "/mqtt")) return scheitere(ms, Lage::Sucht);
  }
  if (schritt_ == 2 && (!ziel_.ws || ws().bereit())) {
    char nutzer[72], token[900];
    Mqtt::Anmeldung a{kennung, ziel_.nutzer, ziel_.passwort, willeThema, wille, bleibt};
    if (ziel_.unterschrift) {
      snprintf(nutzer, sizeof nutzer, "v1_%s", tafflynmesh::kennung());
      if (!tafflynmesh::unterschrift(ziel_.host, token, sizeof token)) return scheitere(ms, Lage::Sucht);
      a.nutzer = nutzer, a.passwort = token;
    }
    schritt_ = 3;
    mqtt.beginne(oben(), a, ms);
  }
  if (schritt_ == 3) {
    mqtt.takt(ms);
    if (mqtt.da()) return schritt_ = 5, warte_ = 0, lage_ = Lage::Da, true;
    if (mqtt.stand() == Mqtt::Stand::Abgelehnt) return scheitere(ms, Lage::Passwort);
    if (mqtt.stand() == Mqtt::Stand::Aus) return scheitere(ms, Lage::Sucht);
  }
  Leitung& l = schritt_ > 1 ? oben() : ziel_.tls ? static_cast<Leitung&>(tls_) : netz_;
  if (schritt_ < 3 && (um(ms, ab_ + 20000) || !l.verbunden())) return scheitere(ms, ziel_.tls && tls_.fehler() >= 32 ? Lage::Zertifikat : Lage::Sucht);
  return false;
}

// ---------------------------------------------------------------- Observer
void Observer::thema(const char* was) { snprintf(thema_, sizeof thema_, "meshcore/%s/%s/%s", wahl_.ort, tafflynmesh::kennung(), was); }

void Observer::zustand(bool da) {
  const size_t n = tafflynmesh::zustandMelden(text_, sizeof text_, da);
  thema("status");
  if (n) z_.mqtt.sende(thema_, text_, n, wahl_.bleibt);
}

void Observer::takt(uint32_t ms) {
  if (!z_.mqtt.da()) {
    // Mit dem Ziel im Namen: Zwei Zugänge zum selben Server werfen sich sonst gegenseitig hinaus
    char kennung[128];
    snprintf(kennung, sizeof kennung, "tafflyn_%.32s_%s_%u", tafflynmesh::kennung(), wahl_.ziel.host, wahl_.ziel.port);
    thema("status");
    if (!tafflynmesh::zustandMelden(text_, sizeof text_, false)) return;
    if (!z_.takt(ms, kennung, thema_, text_, wahl_.bleibt)) return;
    ms = static_cast<uint32_t>(tafflynmesh::ms());
    angemeldet_ = zustandAb_ = ms;
    nr_ = tafflynmesh::pakete();  // nur was ab jetzt kommt
    return zustand(true);
  }
  z_.takt(ms, "");
  // Die Anmeldung gilt eine Stunde. Rechtzeitig neu, bevor der Server die Verbindung kappt
  if (wahl_.ziel.unterschrift && um(ms, angemeldet_ + 2880000)) return z_.trenne();
  if (um(ms, zustandAb_ + 300000)) zustandAb_ = ms, zustand(true);
  while (z_.mqtt.da() && nr_ != tafflynmesh::pakete()) {
    if (const size_t n = tafflynmesh::paketMelden(nr_++, text_, sizeof text_)) {
      thema("packets");
      if (z_.mqtt.sende(thema_, text_, n)) ++gemeldet_;
    }
  }
}

// ---------------------------------------------------------------- MQTT-Modul
void MqttModul::siegel(const uint8_t* d, size_t n, uint8_t* z) {
  SHA256 s;
  uint8_t k[32];
  s.reset(), s.update("TafflynMesh-Bruecke", 19), s.update(wahl_.geheim, strlen(wahl_.geheim)), s.finalize(k, sizeof k);
  s.resetHMAC(k, sizeof k), s.update(d, n), s.finalizeHMAC(k, sizeof k, z, 8);
}

void MqttModul::takt(uint32_t ms) {
  ms_ = ms;
  uint8_t id[4];
  mesh::Utils::fromHex(id, 4, tafflynmesh::kurz());
  f_.ich(id);
  char kennung[128];
  snprintf(kennung, sizeof kennung, "tafflynmesh_%.32s_%s", tafflynmesh::kennung(), wahl_.bruecke);
  snprintf(da_, sizeof da_, "tafflyn/mesh/%s/da/%.8s", wahl_.bruecke, tafflynmesh::kennung());
  if (z_.takt(ms, kennung, da_, "", true)) {
    n_ = m_ = 0, f_.alleWeg();
    char t[64];
    snprintf(t, sizeof t, "tafflyn/mesh/%s/funk", wahl_.bruecke);
    z_.mqtt.abonniere(t);
    snprintf(t, sizeof t, "tafflyn/mesh/%s/da/+", wahl_.bruecke);
    z_.mqtt.abonniere(t);
    static const char* const kMini[] = {"her", "da"};
    for (const char* was : kMini) snprintf(t, sizeof t, "tafflyn/mesh/%s/mini/+/%s", wahl_.bruecke, was), z_.mqtt.abonniere(t);
    const char* name = tafflynmesh::name();
    z_.mqtt.sende(da_, name, strlen(name), true);
  }
  if (!z_.mqtt.da()) n_ = m_ = 0;
}

void MqttModul::ende() {
  if (z_.mqtt.da()) z_.mqtt.sende(da_, "", 0, true);
  z_.trenne();
}

void MqttModul::sende(const uint8_t* d, int n, uint32_t dauer) {
  if (n < 1 || n > 255 || !da() || !f_.hinueber(d, n, dauer, ms_)) return;
  uint8_t b[273] = {'T', '1'};
  const uint32_t t = plattform::uhrzeit();
  mesh::Utils::fromHex(b + 2, 4, tafflynmesh::kurz());
  memcpy(b + 6, &t, 4);
  memcpy(b + 10, d, static_cast<size_t>(n));
  siegel(b, static_cast<size_t>(10 + n), b + 10 + n);
  char th[64];
  snprintf(th, sizeof th, "tafflyn/mesh/%s/funk", wahl_.bruecke);
  z_.mqtt.sende(th, b, static_cast<size_t>(18 + n));
}

bool MqttModul::istMini(int i) const {
  for (int k = 0; k < m_; ++k) if (!strcmp(minis_[k], a_[i].kennung)) return true;
  return false;
}
bool MqttModul::zurMini(const char* mini, const uint8_t* d, size_t n) {
  char t[64];
  snprintf(t, sizeof t, "tafflyn/mesh/%s/mini/%.8s/hin", wahl_.bruecke, mini);
  return da() && z_.mqtt.sende(t, d, n);
}

void MqttModul::post(const char* thema, const uint8_t* d, size_t n) {
  const char* s = nullptr;
  for (const char* q = thema; *q; ++q) if (*q == '/') s = q;
  if (!s) return;
  if (!strcmp(s, "/funk")) {
    if (n < 19 || n > 18 + 255 || d[0] != 'T' || d[1] != '1') return;
    uint8_t ich[4], m[8];
    mesh::Utils::fromHex(ich, 4, tafflynmesh::kurz());
    if (!memcmp(ich, d + 2, 4)) return;  // der Server schickt uns auch das Eigene
    siegel(d, n - 8, m);
    uint8_t falsch = 0;
    for (int i = 0; i < 8; ++i) falsch |= static_cast<uint8_t>(m[i] ^ d[n - 8 + static_cast<size_t>(i)]);
    uint32_t t;
    memcpy(&t, d + 6, 4);
    const int32_t alter = static_cast<int32_t>(plattform::uhrzeit() - t);
    if (falsch || alter > 120 || alter < -120) return;
    uint32_t z;
    plattform::zufall(reinterpret_cast<uint8_t*>(&z), sizeof z);
    const int l = static_cast<int>(n) - 18;
    return f_.herueber(d + 10, l, d + 2, tafflynmesh::sendedauer(l), z, ms_);
  }
  if (!strcmp(s, "/her") || !strcmp(s, "/da")) {
    char mini[9];
    if (s - thema < 14 || memcmp(s - 14, "/mini/", 6)) return;
    memcpy(mini, s - 8, 8), mini[8] = 0;
    if (s[1] == 'h') { if (mini_) mini_(miniWer_, mini, d, n); return; }
    int i = 0;
    while (i < m_ && strcmp(minis_[i], mini)) ++i;
    if (!n) { if (i < m_) memmove(minis_[i], minis_[--m_], 9); }
    else if (i == m_ && m_ < 16) memcpy(minis_[m_++], mini, 9);
    return;
  }
  if (strlen(s + 1) != 8 || !strncmp(s + 1, tafflynmesh::kennung(), 8)) return;
  int i = 0;
  while (i < n_ && strcmp(a_[i].kennung, s + 1)) ++i;
  uint8_t id[4];
  if (!mesh::Utils::fromHex(id, 4, s + 1)) return;
  f_.mitglied(id, n);
  if (!n) { if (i < n_) a_[i] = a_[--n_]; return; }
  if (i == static_cast<int>(sizeof a_ / sizeof a_[0])) return;
  if (i == n_) ++n_;
  strcpy(a_[i].kennung, s + 1);
  const size_t l = n < sizeof a_[i].name ? n : sizeof a_[i].name - 1;
  memcpy(a_[i].name, d, l), a_[i].name[l] = 0;
}
