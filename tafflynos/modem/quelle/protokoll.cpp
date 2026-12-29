// SPDX-License-Identifier: MIT. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
#include "protokoll.h"

#include <string.h>
#include <initializer_list>

namespace modem {

enum : uint8_t {
  TX = 0x01, TX_DONE = 0x02, RX = 0x04, SET_CONFIG = 0x10, GET_CONFIG = 0x11, CONFIG = 0x12, GET_CAPS = 0x14, CAPS = 0x15,
  SET_AGC = 0x16, GET_AGC = 0x17, SET_FEM = 0x19, GET_FEM = 0x1A, FEM = 0x1B, SET_BOOST = 0x1C, GET_BOOST = 0x1D, BOOST = 0x1E,
  STATUS_REQ = 0x20, STATUS = 0x21, NOISE_REQ = 0x22, NOISE = 0x23, CAD_REQ = 0x30, RX_START = 0x31, CAD = 0x32, RX_STARTED = 0x33,
  SET_CAD = 0x34, CAD_PARAMS = 0x35, STANDBY = 0x40, SET_WIFI = 0x41, RESUME = 0x42, RESUMED = 0x46, SET_NAME = 0x48, NAME_OK = 0x49,
  SET_AUTO_CAD = 0x4A, AUTO_CAD_OK = 0x4B, AUTH = 0x50, AUTH_OK = 0x51, WIFI_RESET = 0x60, GET_WIFI = 0x61, WIFI = 0x62,
  GET_VERSION = 0x70, VERSION = 0x71, GET_DEBUG = 0x72, DEBUG = 0x73, PING = 0xFF,
};
enum : uint8_t {
  F_CRC = 0x01, F_BEFEHL = 0x02, F_BELEGT = 0x03, F_ZEIT = 0x04, F_LANG = 0x05, F_WERT = 0x06, F_FUNK = 0x08, F_TOKEN = 0x09,
  F_WLAN = 0x0A, F_KANAL = 0x0E, F_KANN_NICHT = 0x0F,
};

uint16_t pruefsumme(uint16_t c, const uint8_t* d, size_t n) {
  static const uint16_t t[16] = {0x0000, 0x1021, 0x2042, 0x3063, 0x4084, 0x50A5, 0x60C6, 0x70E7, 0x8108, 0x9129, 0xA14A, 0xB16B, 0xC18C, 0xD1AD, 0xE1CE, 0xF1EF};
  for (; n; --n, ++d) {  // je vier Bit, viermal so schnell wie bitweise
    c = static_cast<uint16_t>(c << 4 ^ t[c >> 12 ^ *d >> 4]);
    c = static_cast<uint16_t>(c << 4 ^ t[c >> 12 ^ (*d & 15)]);
  }
  return c;
}

static uint8_t* lege(uint8_t* z, uint32_t v, int n) { while (n--) *z++ = static_cast<uint8_t>(v), v >>= 8; return z; }
static uint32_t hole(const uint8_t* p, int n) { uint32_t v = 0; while (n--) v = v << 8 | p[n]; return v; }

// Name in ein festes Feld: Steuerzeichen fallen weg, ein halber Umlaut am Ende auch
static uint16_t name(char* z, size_t max, const uint8_t* p, uint16_t i, uint16_t n) {
  size_t l = 0;
  bool voll = false;
  for (; i < n && p[i]; ++i) {
    if (p[i] < 32 || voll) continue;
    if (l + 1 < max) { z[l++] = static_cast<char>(p[i]); continue; }
    voll = true;
    if ((p[i] & 0xC0) == 0x80) while (l && (z[--l] & 0xC0) == 0x80) {}
  }
  z[l] = 0;
  return i < n ? static_cast<uint16_t>(i + 1) : i;
}

bool Modem::antworte(Sitzung& s, uint8_t c, const void* p, uint16_t n) {
  if (!s.an_ || n > 261) return false;
  uint8_t b[268] = {0xAA, c, static_cast<uint8_t>(n), static_cast<uint8_t>(n >> 8)};
  if (n) memcpy(b + 4, p, n);
  lege(b + 4 + n, pruefsumme(0xFFFF, b + 1, n + 3u), 2);
  return s.schreibe(b, n + 6u);
}

void Modem::nimm(Sitzung& s, const uint8_t* d, size_t n, uint32_t ms) {
  for (; n && s.an_ && !s.weg_; --n) {
    const uint8_t b = *d++;
    switch (s.stand_) {
      case 0: if (b == 0xAA) s.stand_ = 1; break;
      case 1: s.befehl_ = b; s.stand_ = 2; break;
      case 2: s.len_ = b; s.stand_ = 3; break;
      case 3:
        s.len_ |= static_cast<uint16_t>(b << 8);
        s.da_ = 0;
        s.stand_ = s.len_ ? 4 : 5;
        if (s.len_ > sizeof s.inhalt_) { s.stand_ = 0; if (s.darf_) fehler(s, F_LANG); }
        break;
      case 4: s.inhalt_[s.da_++] = b; if (s.da_ == s.len_) s.stand_ = 5; break;
      case 5: s.crc_ = b; s.stand_ = 6; break;
      default: {
        s.stand_ = 0;
        const uint8_t kopf[3] = {s.befehl_, static_cast<uint8_t>(s.len_), static_cast<uint8_t>(s.len_ >> 8)};
        if (pruefsumme(pruefsumme(0xFFFF, kopf, 3), s.inhalt_, s.len_) == (s.crc_ | b << 8)) befehl(s, s.befehl_, s.inhalt_, s.len_, ms);
        else if (s.darf_) fehler(s, F_CRC);
      }
    }
  }
}

void Modem::befehl(Sitzung& s, uint8_t c, const uint8_t* p, uint16_t n, uint32_t ms) {
  uint8_t b[262], *z = b;
  if (c == AUTH && s.token_ && s.token_[0]) {
    const size_t l = strlen(s.token_);
    uint8_t anders = l != n;  // ohne Abkürzung vergleichen, sonst verrät die Dauer etwas
    for (size_t i = 0; i < l; ++i) anders |= static_cast<uint8_t>(s.token_[i] ^ (n ? p[i % n] : 0));
    if (anders) return fehler(s, F_TOKEN), void(s.weg_ = true);
    s.darf_ = true;
    antworte(s, AUTH_OK);
    return;
  }
  if (!s.darf_) return fehler(s, F_TOKEN), void(s.weg_ = true);
  auto einstellung = [&] {
    z = lege(lege(b, e_.hz, 4), e_.breite, 4);
    *z++ = e_.sf, *z++ = e_.cr, *z++ = static_cast<uint8_t>(e_.dbm);
    z = lege(z, e_.wort, 2);
    *z++ = e_.vorlauf;
    antworte(s, CONFIG, b, 14);
  };
  switch (c) {
    case AUTH: antworte(s, AUTH_OK); return;  // kein Token nötig
    case PING: antworte(s, PING); return;
    case GET_VERSION: antworte(s, VERSION, g_.version(), static_cast<uint16_t>(strlen(g_.version()))); return;
    case GET_CONFIG: einstellung(); return;
    case SET_CONFIG: {
      if (n != 14) return fehler(s, F_WERT);
      if (warteN_) return fehler(s, F_BELEGT);
      Einstellung e;
      e.hz = hole(p, 4), e.breite = hole(p + 4, 4), e.sf = p[8], e.cr = p[9], e.dbm = static_cast<int8_t>(p[10]), e.wort = static_cast<uint16_t>(hole(p + 11, 2)), e.vorlauf = p[13];
      // MeshCore funkt überall mit dem Synchronwort 0x12, etwas anderes kann der gemeinsame Funktreiber nicht
      if (e.hz < 137000000 || e.hz > 2500000000u || e.breite < 7800 || e.breite > 1625000 || e.sf < 5 || e.sf > 12 || e.cr < 5 || e.cr > 8 ||
          e.dbm < -9 || e.dbm > 22 || e.wort != 0x12 || !f_.setze(e)) return fehler(s, F_WERT);
      e_ = e;
      gesetzt_ = true;
      einstellung();
      return;
    }
    case TX:
      if (!n || n > 255) return fehler(s, F_LANG);
      if (!gesetzt_) return fehler(s, F_WERT);  // erst mit ausdrücklich gesetzter Frequenz und Leistung
      if (warteN_) return fehler(s, F_BELEGT);
      memcpy(warte_, p, warteN_ = n);
      sender_ = &s;
      seit_ = naechster_ = ms;
      versuche_ = 0;
      return;
    case STATUS_REQ:
      z = lege(lege(lege(lege(b, sek_, 4), rx_, 4), tx_, 4), f_.fehler(), 4);
      z = lege(lege(lege(z, static_cast<uint16_t>(rssi_), 2), static_cast<uint16_t>(snr_), 2), static_cast<uint16_t>(f_.rauschen10()), 2);
      *z++ = static_cast<uint8_t>(g_.grad()), *z++ = funkt_;
      lege(z, g_.akkuMv(), 2);
      antworte(s, STATUS, b, 26);
      return;
    case NOISE_REQ: lege(b, static_cast<uint16_t>(f_.rauschen10()), 2); antworte(s, NOISE, b, 2); return;
    case CAD_REQ: b[0] = funkt_ || f_.belegt(); antworte(s, CAD, b, 1); return;
    case RX_START: antworte(s, RX_STARTED); return;  // wir hören immer
    case RESUME: b[0] = 0; antworte(s, RESUMED, b, 1); return;
    case SET_CAD: if (n != 4) return fehler(s, F_WERT); antworte(s, CAD_PARAMS, p, 4); return;  // die Schwellen setzt der Funktreiber selbst
    case SET_AUTO_CAD: if (n != 1) return fehler(s, F_WERT); horchen_ = p[0]; b[0] = 0; antworte(s, AUTO_CAD_OK, b, 1); return;
    case GET_CAPS: lege(b, f_.kannVerstaerken() ? 8 : 0, 4); antworte(s, CAPS, b, 4); return;
    case GET_FEM: b[0] = b[1] = 0; antworte(s, FEM, b, 2); return;
    case SET_BOOST:
      if (n != 1 || p[0] > 1) return fehler(s, F_WERT);
      if (!f_.kannVerstaerken()) return fehler(s, F_KANN_NICHT);
      if (warteN_) return fehler(s, F_BELEGT);
      if (!f_.verstaerke(p[0])) return fehler(s, F_FUNK);
      b[0] = f_.verstaerkt(); antworte(s, BOOST, b, 1);
      return;
    case GET_BOOST: b[0] = f_.verstaerkt(); antworte(s, BOOST, b, 1); return;
    case SET_AGC: case GET_AGC: case SET_FEM: case STANDBY: fehler(s, F_KANN_NICHT); return;
    case SET_NAME: {
      name(lage_.name, sizeof lage_.name, p, 0, n);
      b[0] = 0; antworte(s, NAME_OK, b, 1);
      return;
    }
    case GET_DEBUG:
      b[0] = 0;
      lege(lege(lege(lege(b + 1, ms, 4), g_.speicher(false), 4), g_.speicher(true), 4), 0, 4);
      antworte(s, DEBUG, b, 17);
      return;
    case GET_WIFI: {
      const size_t l = g_.wlanStand(b, sizeof b - 1);
      if (!l) return fehler(s, F_KANN_NICHT);
      antworte(s, WIFI, b, static_cast<uint16_t>(l));
      return;
    }
    case SET_WIFI: {
      WlanWunsch w = {};
      size_t i = 0;
      auto text = [&](char* ziel, size_t max) {
        if (i >= n) return false;
        const size_t l = p[i++];
        if (l >= max || i + l > n) return false;
        memcpy(ziel, p + i, l);
        i += l;
        return true;
      };
      bool gut = text(w.ssid, sizeof w.ssid) && w.ssid[0] && text(w.passwort, sizeof w.passwort) && i + 2 <= n;
      if (gut) w.port = static_cast<uint16_t>(hole(p + i, 2)), i += 2, gut = w.port && text(w.token, sizeof w.token);
      if (gut && i < n) gut = text(w.name, sizeof w.name);
      if (!gut || !g_.wlanSetze(w)) return fehler(s, F_WLAN);
      const size_t l = g_.wlanStand(b, sizeof b - 1);
      antworte(s, WIFI, b, static_cast<uint16_t>(l));
      neustart_ = (ms + 300) | 1;
      return;
    }
    case WIFI_RESET: g_.wlanVergiss(); antworte(s, PING); neustart_ = (ms + 300) | 1; return;
    case kWer: {
      size_t l = 0;
      for (const char* t : {g_.boardName(), "|", g_.version(), g_.erneuerbar() ? "|1" : "|0"}) for (; *t && l < 100; ++t) b[l++] = static_cast<uint8_t>(*t);
      antworte(s, kWerDa, b, static_cast<uint16_t>(l));
      return;
    }
    case kErneuern: {
      uint32_t weiter = 0;
      b[0] = static_cast<uint8_t>(n ? g_.erneuere(p, n, weiter) : Neu::KannNicht);
      lege(b + 1, weiter, 4);
      antworte(s, kErneuernDa, b, 5);
      if (!b[0] && p[0] == 3 && weiter == 0xFFFFFFFF) neustart_ = (ms + 800) | 1;
      return;
    }
    case kAnzeige: anzeige(s, p, n); return;
    case kDrehen: if (n != 1 || p[0] > 3 || !g_.drehe(p[0])) return fehler(s, F_WERT); antworte(s, kAnzeigeDa); return;
    case kBild: {
      if (n != 2) return fehler(s, F_WERT);
      Geraet::Schirm q = {};
      const size_t l = g_.schirm(q, static_cast<uint16_t>(hole(p, 2)), b + 8, 240);
      if (!q.w) return fehler(s, F_KANN_NICHT);
      z = lege(lege(lege(b, hole(p, 2), 2), q.w, 2), q.h, 2);
      *z++ = q.nr, *z = q.art;
      antworte(s, kBildDa, b, static_cast<uint16_t>(8 + l));
      return;
    }
    default: fehler(s, F_BEFEHL);
  }
}

// 1 | Nachbarn (2) | heute weitergegeben (4) | Sendezeit in Promille (2) | Name
// 2 | was (1) | Stationen (1) | Empfang in dBm (2) | von | 0 | an
void Modem::anzeige(Sitzung& s, const uint8_t* p, uint16_t n) {
  if (n >= 9 && p[0] == 1) {
    lage_.nachbarn = static_cast<uint16_t>(hole(p + 1, 2)), lage_.heute = hole(p + 3, 4), lage_.promille = static_cast<uint16_t>(hole(p + 7, 2));
    lage_.da = true;
    if (n > 9) name(lage_.name, sizeof lage_.name, p, 9, n);
  } else if (n >= 5 && p[0] == 2 && p[1] >= 1 && p[1] <= 3) {
    ereignis_.was = static_cast<Was>(p[1]), ereignis_.stationen = p[2], ereignis_.rssi = static_cast<int16_t>(hole(p + 3, 2));
    name(ereignis_.an, sizeof ereignis_.an, p, name(ereignis_.von, sizeof ereignis_.von, p, 5, n), n);
    ++ereignis_.nr;
  } else {
    return fehler(s, F_WERT);
  }
  antworte(s, kAnzeigeDa);
}

void Modem::takt(Sitzung* const* s, int n, uint32_t ms) {
  restMs_ += ms - altMs_;
  altMs_ = ms;
  sek_ += restMs_ / 1000, restMs_ %= 1000;
  if (neustart_ && static_cast<int32_t>(ms - neustart_) >= 0) neustart_ = 0, g_.neustart();

  if (funkt_) {
    const bool gut = f_.fertig();
    if (gut || static_cast<int32_t>(ms - frist_) > 0) {
      if (!gut) f_.abbruch();
      else if (++tx_, hoert_) hoert_->paket(warte_, warteN_, 0, 0, f_.dauerUs(warteN_), true, ms);
      uint8_t b[4];
      lege(b, f_.dauerUs(warteN_), 4);
      if (sender_) { if (gut) antworte(*sender_, TX_DONE, b, 4); else fehler(*sender_, F_ZEIT); }
      funkt_ = false, warteN_ = 0, sender_ = nullptr;
    }
    return;  // während des Sendens hört der Funk nichts
  }

  uint8_t b[261];
  int16_t rssi = 0, snr = 0;
  const int l = f_.empfange(b + 6, 255, rssi, snr);
  if (l > 0) {
    ++rx_, rssi_ = rssi, snr_ = snr;
    if (hoert_) hoert_->paket(b + 6, l, rssi, snr, f_.dauerUs(l), false, ms);
    lege(lege(lege(b, static_cast<uint16_t>(rssi), 2), static_cast<uint16_t>(snr), 2), static_cast<uint16_t>(rssi), 2);
    for (int i = 0; i < n; ++i) if (s[i]->an_ && s[i]->darf_) antworte(*s[i], RX, b, static_cast<uint16_t>(l + 6));
  }

  if (!warteN_ || static_cast<int32_t>(ms - naechster_) < 0) return;
  if (horchen_ && f_.belegt()) {  // bis zu fünfmal, mit wachsender, etwas verschiedener Pause
    if (++versuche_ > 5) {
      if (sender_) fehler(*sender_, F_KANAL);
      warteN_ = 0, sender_ = nullptr;
    } else {
      naechster_ = ms + 40u * versuche_ + (ms * 2654435761u >> 26);
    }
    return;
  }
  if (!f_.sende(warte_, warteN_)) {
    if (sender_) fehler(*sender_, F_FUNK);
    warteN_ = 0, sender_ = nullptr;
    return;
  }
  funkt_ = true;
  frist_ = ms + f_.dauerUs(warteN_) / 1000 * 3 / 2 + 500;
}

}  // namespace modem
