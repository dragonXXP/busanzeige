#pragma once
#include "md.h"
inline int mbedtls_pkcs5_pbkdf2_hmac(mbedtls_md_context_t*, const uint8_t* pw, size_t n, const uint8_t* salt, size_t saltLen, unsigned, uint32_t len, uint8_t* out) {
  uint64_t h = 1469598103934665603ull;
  for (size_t i = 0; i < saltLen + n; i++) h = (h ^ (i < saltLen ? salt[i] : pw[i - saltLen])) * 1099511628211ull;
  for (uint32_t i = 0; i < len; i++) h = (h ^ i) * 1099511628211ull, out[i] = uint8_t(h >> 32);
  return 0;
}
