// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
#include "tafflyn/siegel.hpp"

#include <cstring>

#include "tafflyn/crypto.hpp"

#ifdef TAFFLYN_BEARSSL
#include <bearssl_aead.h>
#elif defined(ESP_PLATFORM)
#include "mbedtls/gcm.h"
#else
#include <openssl/evp.h>
#endif

namespace tafflyn {

#ifdef TAFFLYN_BEARSSL
namespace {
struct Gcm {
  br_aes_ct_ctr_keys k;
  br_gcm_context g;
  Gcm(const Siegelschluessel& s, const Siegelnonce& nonce, const std::vector<uint8_t>& dazu) {
    br_aes_ct_ctr_init(&k, s.data(), s.size());
    br_gcm_init(&g, &k.vtable, br_ghash_ctmul32);
    br_gcm_reset(&g, nonce.data(), nonce.size());
    br_gcm_aad_inject(&g, dazu.data(), dazu.size());
    br_gcm_flip(&g);
  }
};
}  // namespace

std::vector<uint8_t> versiegle(const Siegelschluessel& k, const Siegelnonce& nonce, const std::vector<uint8_t>& dazu, const uint8_t* klar, size_t n) {
  std::vector<uint8_t> d(n + kSiegel);
  if (n) std::memcpy(d.data(), klar, n);
  Gcm g(k, nonce, dazu);
  br_gcm_run(&g.g, 1, d.data(), n);
  br_gcm_get_tag(&g.g, d.data() + n);
  return d;
}

bool oeffne(const Siegelschluessel& k, const Siegelnonce& nonce, const std::vector<uint8_t>& dazu, const uint8_t* d, size_t n, std::vector<uint8_t>& klar) {
  klar.clear();
  if (n < kSiegel) return false;
  n -= kSiegel;
  klar.assign(d, d + n);
  Gcm g(k, nonce, dazu);
  br_gcm_run(&g.g, 0, klar.data(), n);
  const bool ok = br_gcm_check_tag(&g.g, d + n) == 1;
  if (!ok) klar.clear();
  return ok;
}
#elif defined(ESP_PLATFORM)
std::vector<uint8_t> versiegle(const Siegelschluessel& k, const Siegelnonce& nonce, const std::vector<uint8_t>& dazu, const uint8_t* klar, size_t n) {
  std::vector<uint8_t> d(n + kSiegel);
  mbedtls_gcm_context g;
  mbedtls_gcm_init(&g);
  const bool ok = mbedtls_gcm_setkey(&g, MBEDTLS_CIPHER_ID_AES, k.data(), 256) == 0 &&
                  mbedtls_gcm_crypt_and_tag(&g, MBEDTLS_GCM_ENCRYPT, n, nonce.data(), nonce.size(), dazu.data(), dazu.size(), klar, d.data(), kSiegel, d.data() + n) == 0;
  mbedtls_gcm_free(&g);
  if (!ok) d.clear();
  return d;
}

bool oeffne(const Siegelschluessel& k, const Siegelnonce& nonce, const std::vector<uint8_t>& dazu, const uint8_t* d, size_t n, std::vector<uint8_t>& klar) {
  klar.clear();
  if (n < kSiegel) return false;
  n -= kSiegel;
  klar.resize(n);
  uint8_t leer = 0;
  mbedtls_gcm_context g;
  mbedtls_gcm_init(&g);
  const bool ok = mbedtls_gcm_setkey(&g, MBEDTLS_CIPHER_ID_AES, k.data(), 256) == 0 &&
                  mbedtls_gcm_auth_decrypt(&g, n, nonce.data(), nonce.size(), dazu.data(), dazu.size(), d + n, kSiegel, d, n ? klar.data() : &leer) == 0;
  mbedtls_gcm_free(&g);
  if (!ok) klar.clear();
  return ok;
}
#else
namespace {
struct Evp {
  EVP_CIPHER_CTX* c = EVP_CIPHER_CTX_new();
  ~Evp() { EVP_CIPHER_CTX_free(c); }
};
}  // namespace

std::vector<uint8_t> versiegle(const Siegelschluessel& k, const Siegelnonce& nonce, const std::vector<uint8_t>& dazu, const uint8_t* klar, size_t n) {
  std::vector<uint8_t> d(n + kSiegel);
  Evp e;
  int l = 0;
  const bool ok = EVP_EncryptInit_ex(e.c, EVP_aes_256_gcm(), nullptr, k.data(), nonce.data()) == 1 &&
                  EVP_EncryptUpdate(e.c, nullptr, &l, dazu.data(), static_cast<int>(dazu.size())) == 1 &&
                  EVP_EncryptUpdate(e.c, d.data(), &l, klar, static_cast<int>(n)) == 1 && EVP_EncryptFinal_ex(e.c, d.data() + n, &l) == 1 &&
                  EVP_CIPHER_CTX_ctrl(e.c, EVP_CTRL_GCM_GET_TAG, kSiegel, d.data() + n) == 1;
  if (!ok) d.clear();
  return d;
}

bool oeffne(const Siegelschluessel& k, const Siegelnonce& nonce, const std::vector<uint8_t>& dazu, const uint8_t* d, size_t n, std::vector<uint8_t>& klar) {
  klar.clear();
  if (n < kSiegel) return false;
  n -= kSiegel;
  klar.resize(n + 1);
  Evp e;
  int l = 0;
  const bool ok = EVP_DecryptInit_ex(e.c, EVP_aes_256_gcm(), nullptr, k.data(), nonce.data()) == 1 &&
                  EVP_DecryptUpdate(e.c, nullptr, &l, dazu.data(), static_cast<int>(dazu.size())) == 1 &&
                  EVP_DecryptUpdate(e.c, klar.data(), &l, d, static_cast<int>(n)) == 1 &&
                  EVP_CIPHER_CTX_ctrl(e.c, EVP_CTRL_GCM_SET_TAG, kSiegel, const_cast<uint8_t*>(d + n)) == 1 &&
                  EVP_DecryptFinal_ex(e.c, klar.data() + n, &l) == 1;
  klar.resize(ok ? n : 0);
  return ok;
}
#endif

namespace {
const char kZeichen[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZ234567";
void pruefe(const char* art, const std::vector<uint8_t>& d, uint8_t p[32]) {
  Sha256 h;
  h.update(art, std::strlen(art));
  h.update(d.data(), d.size());
  h.final(p);
}
}  // namespace

std::string codeText(const char* art, const std::vector<uint8_t>& d) {
  std::string s = art;
  uint32_t puffer = 0;
  int bits = 0, n = 0;
  auto zeichen = [&](uint32_t w) {
    if (n++ % 4 == 0) s += '-';
    s += kZeichen[w & 31];
  };
  for (uint8_t b : d) {
    puffer = puffer << 8 | b;
    for (bits += 8; bits >= 5; bits -= 5) zeichen(puffer >> (bits - 5));
  }
  if (bits) zeichen(puffer << (5 - bits));
  return s;
}

std::string codeAus(const char* art, const std::vector<uint8_t>& daten) {
  uint8_t p[32];
  pruefe(art, daten, p);
  std::vector<uint8_t> d = daten;
  d.insert(d.end(), p, p + 4);
  return codeText(art, d);
}

bool codeLesen(const char* art, const std::string& code, std::vector<uint8_t>& d) {
  d.clear();
  std::string s;
  for (char c : code) {
    if (c == '-' || c == ' ' || c == '\t' || c == '\r' || c == '\n') continue;
    s += c >= 'a' && c <= 'z' ? static_cast<char>(c - 32) : c;
  }
  const size_t a = std::strlen(art);
  if (s.compare(0, a, art) != 0) return false;
  uint32_t puffer = 0;
  int bits = 0;
  for (size_t i = a; i < s.size(); ++i) {
    const char* z = std::strchr(kZeichen, s[i]);
    if (!z || !*z) return false;
    puffer = puffer << 5 | static_cast<uint32_t>(z - kZeichen);
    if ((bits += 5) >= 8) d.push_back(static_cast<uint8_t>(puffer >> (bits -= 8)));
  }
  if (d.size() < 4) return d.clear(), false;
  uint8_t p[32];
  const std::vector<uint8_t> soll(d.end() - 4, d.end());
  d.resize(d.size() - 4);
  pruefe(art, d, p);
  if (std::memcmp(p, soll.data(), 4) == 0) return true;
  d.clear();
  return false;
}

}  // namespace tafflyn
