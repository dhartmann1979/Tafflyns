// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
#include "tls.h"

#include <stdio.h>
#include <string.h>

#ifndef WURZELN
#define WURZELN "wurzeln.h"
#endif
#include WURZELN

// Liest nur den Schlüssel aus dem ersten Zertifikat und glaubt ihm
const br_x509_class Tls::kEgal = {
    sizeof(Egal),
    [](const br_x509_class** c, const char*) { reinterpret_cast<Egal*>(c)->erstes = true; },
    [](const br_x509_class** c, uint32_t) { Egal* e = reinterpret_cast<Egal*>(c); if (e->erstes) br_x509_decoder_init(&e->d, nullptr, nullptr, nullptr, nullptr); },
    [](const br_x509_class** c, const unsigned char* p, size_t n) { Egal* e = reinterpret_cast<Egal*>(c); if (e->erstes) br_x509_decoder_push(&e->d, p, n); },
    [](const br_x509_class** c) { reinterpret_cast<Egal*>(c)->erstes = false; },
    [](const br_x509_class** c) -> unsigned { return br_x509_decoder_get_pkey(&reinterpret_cast<Egal*>(c)->d) ? 0 : BR_ERR_X509_EMPTY_CHAIN; },
    [](const br_x509_class* const* c, unsigned* wozu) -> const br_x509_pkey* {
      if (wozu) *wozu = BR_KEYTYPE_KEYX | BR_KEYTYPE_SIGN;
      return br_x509_decoder_get_pkey(const_cast<br_x509_decoder_context*>(&reinterpret_cast<const Egal*>(c)->d));
    }};

bool Tls::beginne(const char* host, uint32_t t, const char* sprache) {
  if (!t && !jeder_) return false;  // ohne Uhr lässt sich kein Zertifikat prüfen
  br_ssl_client_init_full(&c_, &x_, kWurzeln, sizeof kWurzeln / sizeof kWurzeln[0]);
  if (jeder_) egal_.art = &kEgal, br_ssl_engine_set_x509(&c_.eng, &egal_.art);
  br_ssl_engine_set_buffer(&c_.eng, puffer_, sizeof puffer_, 1);
  br_x509_minimal_set_time(&x_, t / 86400 + 719528, t % 86400);  // BearSSL zählt die Tage ab dem Jahr 0
  uint8_t z[32];
  plattform::zufall(z, sizeof z);
  br_ssl_engine_inject_entropy(&c_.eng, z, sizeof z);
  alpn_ = sprache;  // ALPN, HTTP/2 verlangt es
  if (alpn_) br_ssl_engine_set_protocol_names(&c_.eng, &alpn_, 1);
  return br_ssl_client_reset(&c_, host, 0);
}

void Tls::pumpe() {
  for (;;) {
    const unsigned s = br_ssl_engine_current_state(&c_.eng);
    size_t n;
    if (s == BR_SSL_CLOSED) return;
    if (s & BR_SSL_SENDREC) {
      const uint8_t* p = br_ssl_engine_sendrec_buf(&c_.eng, &n);
      if (n > 1400) n = 1400;
      if (!u_.schreibe(p, static_cast<int>(n))) return u_.trenne();
      br_ssl_engine_sendrec_ack(&c_.eng, n);
      continue;
    }
    if (s & BR_SSL_RECVREC) {
      uint8_t* p = br_ssl_engine_recvrec_buf(&c_.eng, &n);
      const int k = u_.lies(p, n > 1400 ? 1400 : static_cast<int>(n));
      if (k <= 0) return;
      br_ssl_engine_recvrec_ack(&c_.eng, static_cast<size_t>(k));
      continue;
    }
    return;
  }
}

bool Tls::bereit() { pumpe(); return br_ssl_engine_current_state(&c_.eng) & BR_SSL_SENDAPP; }
bool Tls::verbunden() { return u_.verbunden() && br_ssl_engine_current_state(&c_.eng) != BR_SSL_CLOSED; }

int Tls::lies(uint8_t* z, int max) {
  pumpe();
  size_t n;
  const uint8_t* p = br_ssl_engine_recvapp_buf(&c_.eng, &n);
  if (!p) return 0;
  if (n > static_cast<size_t>(max)) n = static_cast<size_t>(max);
  memcpy(z, p, n);
  br_ssl_engine_recvapp_ack(&c_.eng, n);
  return static_cast<int>(n);
}

bool Tls::schreibe(const uint8_t* d, int n) {
  while (n > 0) {
    size_t k;
    uint8_t* p = br_ssl_engine_sendapp_buf(&c_.eng, &k);
    if (!p) return false;
    if (k > static_cast<size_t>(n)) k = static_cast<size_t>(n);
    memcpy(p, d, k);
    br_ssl_engine_sendapp_ack(&c_.eng, k);
    d += k, n -= static_cast<int>(k);
    br_ssl_engine_flush(&c_.eng, 0);
    pumpe();
  }
  return verbunden();
}

// ---------------------------------------------------------------- WebSocket (RFC 6455), Untersprache „mqtt“
bool WebSocket::beginne(const char* host, const char* pfad) {
  static const char z64[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
  uint8_t r[16];
  plattform::zufall(r, sizeof r);
  char s[25];
  for (int i = 0, k = 0; i < 16; i += 3) {
    const uint32_t v = static_cast<uint32_t>(r[i] << 16 | (i < 15 ? r[i + 1] << 8 | r[i + 2] : 0));
    s[k++] = z64[v >> 18], s[k++] = z64[v >> 12 & 63], s[k++] = z64[v >> 6 & 63], s[k++] = z64[v & 63];
  }
  s[22] = s[23] = '=', s[24] = 0;
  char b[400];
  const int n = snprintf(b, sizeof b, "GET %s HTTP/1.1\r\nHost: %s\r\nUpgrade: websocket\r\nConnection: Upgrade\r\nSec-WebSocket-Key: %s\r\nSec-WebSocket-Version: 13\r\nSec-WebSocket-Protocol: mqtt\r\n\r\n", pfad, host, s);
  offen_ = zu_ = false;
  da_ = ab_ = k_ = zn_ = pingN_ = 0;
  rest_ = 0;
  erste_ = true;
  return n < static_cast<int>(sizeof b) && u_.schreibe(reinterpret_cast<const uint8_t*>(b), n);
}

int WebSocket::byte() {
  if (ab_ == da_) {
    ab_ = 0;
    da_ = u_.lies(e_, sizeof e_);
    if (da_ <= 0) return da_ = 0, -1;
  }
  return e_[ab_++];
}

// Die Prüfsumme der Antwort (Sec-WebSocket-Accept) bleibt ungeprüft: Sie schützt vor verwirrten Zwischenspeichern, nicht vor Angreifern
bool WebSocket::bereit() {
  if (offen_) return true;
  for (int c; !zu_ && (c = byte()) >= 0;) {
    if (c != '\n') { if (c != '\r' && zn_ < sizeof zeile_ - 1) zeile_[zn_++] = static_cast<char>(c); continue; }
    zeile_[zn_] = 0;
    if (erste_ && strncmp(zeile_, "HTTP/1.1 101", 12)) zu_ = true;
    erste_ = false;
    if (!zn_) return offen_ = !zu_;
    zn_ = 0;
  }
  return false;
}

bool WebSocket::rahmen(uint8_t art, const uint8_t* d, int n) {
  uint8_t b[2048];
  if (n < 0 || n + 8 > static_cast<int>(sizeof b)) return false;
  int k = 0;
  b[k++] = static_cast<uint8_t>(0x80 | art);
  if (n < 126) b[k++] = static_cast<uint8_t>(0x80 | n);
  else b[k++] = 0x80 | 126, b[k++] = static_cast<uint8_t>(n >> 8), b[k++] = static_cast<uint8_t>(n);
  uint8_t* m = b + k;
  plattform::zufall(m, 4);
  k += 4;
  for (int i = 0; i < n; ++i) b[k + i] = static_cast<uint8_t>(d[i] ^ m[i & 3]);
  return u_.schreibe(b, k + n);
}

int WebSocket::lies(uint8_t* z, int max) {
  int n = 0;
  while (n < max && !zu_) {
    if (rest_ && art_ < 8) {  // Daten
      if (ab_ == da_) { const int c = byte(); if (c < 0) break; --ab_; }
      int k = da_ - ab_;
      if (k > max - n) k = max - n;
      if (static_cast<uint32_t>(k) > rest_) k = static_cast<int>(rest_);
      memcpy(z + n, e_ + ab_, static_cast<size_t>(k));
      ab_ += k, n += k, rest_ -= static_cast<uint32_t>(k);
      continue;
    }
    const int c = byte();
    if (c < 0) break;
    if (rest_) {  // Steuerrahmen, höchstens 125 Byte
      ping_[pingN_++] = static_cast<uint8_t>(c);
      if (!--rest_ && art_ == 9 && !rahmen(10, ping_, pingN_)) zu_ = true;
      continue;
    }
    kopf_[k_++] = static_cast<uint8_t>(c);
    const int l = kopf_[1] & 127, soll = k_ < 2 ? 2 : l == 127 ? 10 : l == 126 ? 4 : 2;
    if (k_ < soll) continue;
    k_ = 0, pingN_ = 0;
    art_ = kopf_[0] & 15;
    rest_ = static_cast<uint32_t>(l);
    if (l == 126) rest_ = static_cast<uint32_t>(kopf_[2] << 8 | kopf_[3]);
    if (l == 127) { rest_ = 0; for (int i = 6; i < 10; ++i) rest_ = rest_ << 8 | kopf_[i]; }
    const bool gross = l == 127 && (kopf_[2] | kopf_[3] | kopf_[4] | kopf_[5]);
    if (art_ == 8 || kopf_[1] & 128 || gross || (art_ > 7 && rest_ > sizeof ping_)) { zu_ = true; break; }
    if (!rest_ && art_ == 9 && !rahmen(10, nullptr, 0)) zu_ = true;
  }
  return n;
}
