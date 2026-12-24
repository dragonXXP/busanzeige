#pragma once
#include <cstddef>
#include <cstdint>
// Simulator only: NOT a secure hash, just something that differs per password and salt.
struct mbedtls_md_context_t {};
enum { MBEDTLS_MD_SHA256 };
inline void mbedtls_md_init(mbedtls_md_context_t*) {}
inline void mbedtls_md_free(mbedtls_md_context_t*) {}
inline const void* mbedtls_md_info_from_type(int) { return nullptr; }
inline int mbedtls_md_setup(mbedtls_md_context_t*, const void*, int) { return 0; }
