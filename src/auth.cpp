#include "auth.h"
#include <Arduino.h>
#include <Preferences.h>
#include <esp_system.h>
#include <mbedtls/md.h>
#include <mbedtls/pkcs5.h>
#include "departures.h"  // copyStr
#include "session.h"

constexpr int ROUNDS = 3000, BYTES = 16;
static char salt[2 * BYTES + 1], hash[2 * BYTES + 1], token[TOKEN_LEN + 1];

static void toHex(const uint8_t* in, char* out) {
  for (int i = 0; i < BYTES; i++) snprintf(out + 2 * i, 3, "%02x", in[i]);
}

static void randomHex(char* out) {
  uint8_t b[BYTES];
  for (uint8_t& x : b) x = uint8_t(esp_random() >> 8);  // true random numbers while WLAN is on
  toHex(b, out);
}

static bool derive(const char* password, const char* salt, char* out) {
  uint8_t key[BYTES];
  mbedtls_md_context_t ctx;
  mbedtls_md_init(&ctx);
  const bool ok = !mbedtls_md_setup(&ctx, mbedtls_md_info_from_type(MBEDTLS_MD_SHA256), 1) &&
                  !mbedtls_pkcs5_pbkdf2_hmac(&ctx, reinterpret_cast<const uint8_t*>(password), strlen(password),
                                             reinterpret_cast<const uint8_t*>(salt), strlen(salt), ROUNDS, BYTES, key);
  mbedtls_md_free(&ctx);
  if (ok) toHex(key, out);
  return ok;
}

void authBegin() {
  Preferences p;
  p.begin("auth", true);
  const String all = p.isKey("login") ? p.getString("login", "") : String();
  p.end();
  if (all.length() != sizeof salt + sizeof hash + sizeof token - 3) return;
  const char* s = all.c_str();
  copyStr(salt, s, sizeof salt);
  copyStr(hash, s + 2 * BYTES, sizeof hash);
  copyStr(token, s + 4 * BYTES, sizeof token);
}

bool authEnabled() { return *hash; }

bool authPasswordOk(const char* password) {
  char h[sizeof hash];
  return *hash && derive(password, salt, h) && sameSecret(h, hash);
}

bool authTokenOk(const char* t) { return *token && sameSecret(t, token); }
const char* authToken() { return token; }

bool authSetPassword(const char* password) {
  Preferences p;
  if (!*password) {
    p.begin("auth", false);
    p.clear();
    p.end();
    *salt = *hash = *token = 0;
    return true;
  }
  char newSalt[sizeof salt], newHash[sizeof hash], newToken[sizeof token], all[sizeof salt + sizeof hash + sizeof token];
  randomHex(newSalt);
  randomHex(newToken);
  if (!derive(password, newSalt, newHash)) return false;
  snprintf(all, sizeof all, "%s%s%s", newSalt, newHash, newToken);
  p.begin("auth", false);
  const bool ok = p.putString("login", all) > 0;  // a single write: losing power can't leave half a password
  p.end();
  if (!ok) return false;  // the old one stays valid
  strcpy(salt, newSalt);
  strcpy(hash, newHash);
  strcpy(token, newToken);
  return true;
}
