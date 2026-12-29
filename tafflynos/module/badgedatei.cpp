// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
#include "badgedatei.h"

#include <bearssl.h>
#include <string.h>

namespace badgedatei {
static const br_rsa_private_key* lies(br_skey_decoder_context& c, const uint8_t* k, unsigned n) {
  br_skey_decoder_init(&c);
  br_skey_decoder_push(&c, k, n);
  const br_rsa_private_key* s = br_skey_decoder_get_rsa(&c);
  return s && s->n_bitlen == 2048 ? s : nullptr;
}
bool schluesselGut(const uint8_t* k, unsigned n) {
  br_skey_decoder_context c;
  const bool gut = n && n <= kSchluesselMax && lies(c, k, n);
  memset(&c, 0, sizeof c);
  return gut;
}

// MGF1 mit SHA-1, während der Rest von OAEP SHA-256 nimmt: So wollen es Java und Python, br_rsa_oaep_decrypt kennt nur einen Hash für beides
static void maske(uint8_t* z, unsigned n, const uint8_t* saat, unsigned m) {
  for (uint32_t i = 0; n; ++i) {
    const uint8_t nr[4] = {uint8_t(i >> 24), uint8_t(i >> 16), uint8_t(i >> 8), uint8_t(i)};
    uint8_t h[20];
    br_sha1_context s;
    br_sha1_init(&s), br_sha1_update(&s, saat, m), br_sha1_update(&s, nr, 4), br_sha1_out(&s, h);
    for (unsigned j = 0; j < sizeof h && n; ++j, --n) *z++ ^= h[j];
  }
}
static bool aesSchluessel(uint8_t aes[32], const uint8_t* rsa, const uint8_t* k, unsigned kn) {
  uint8_t x[256], leer[32];
  br_skey_decoder_context c;
  const br_rsa_private_key* s = lies(c, k, kn);
  memcpy(x, rsa, sizeof x);
  bool gut = s && br_rsa_i31_private(x, s);
  memset(&c, 0, sizeof c);
  if (!gut) return false;
  maske(x + 1, 32, x + 33, 223);
  maske(x + 33, 223, x + 1, 32);
  br_sha256_context h;
  br_sha256_init(&h), br_sha256_out(&h, leer);
  // 0, Saat (32), Prüfsumme (32), Nullen, 1, Schlüssel (32)
  gut = !x[0] && !memcmp(x + 33, leer, 32) && x[223] == 1;
  for (unsigned i = 65; i < 223; ++i) gut = gut && !x[i];
  if (gut) memcpy(aes, x + 224, 32);
  memset(x, 0, sizeof x);
  return gut;
}

unsigned oeffne(uint8_t* d, unsigned n, const uint8_t* k, unsigned kn) {
  uint8_t aes[32];
  if (n <= kKopf + kSiegel || memcmp(d, "TBF1", 4) || !aesSchluessel(aes, d + 4, k, kn)) return 0;
  const unsigned l = n - kKopf - kSiegel;
  br_aes_ct_ctr_keys a;
  br_gcm_context g;
  br_aes_ct_ctr_init(&a, aes, sizeof aes);
  memset(aes, 0, sizeof aes);
  br_gcm_init(&g, &a.vtable, br_ghash_ctmul32);
  br_gcm_reset(&g, d + 260, 12);
  br_gcm_flip(&g);
  br_gcm_run(&g, 0, d + kKopf, l);
  const bool gut = br_gcm_check_tag(&g, d + kKopf + l);
  memset(&a, 0, sizeof a);
  return gut ? l : 0;
}
}
