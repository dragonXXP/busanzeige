#include "session.h"
#include <initializer_list>
#include <cctype>
#include <cstring>
#include <strings.h>

uint32_t LoginGuard::waitMs(uint32_t now) const {
  if (fails < 5) return 0;
  const uint32_t pause = 30000u << (fails - 5 < 5 ? fails - 5 : 5), gone = now - since;
  return gone >= pause ? 0 : pause - gone;
}

void LoginGuard::failed(uint32_t now) {
  if (fails < 100) fails++;
  since = now;
}

bool cookieValue(const char* h, const char* name, char* out, size_t size) {
  const size_t n = strlen(name);
  for (const char* p = h; p && *p;) {
    while (*p == ' ' || *p == ';') p++;
    const char* end = strchr(p, ';');
    const size_t len = end ? size_t(end - p) : strlen(p);
    if (len > n && !strncmp(p, name, n) && p[n] == '=') {
      if (len - n - 1 >= size) return false;
      memcpy(out, p + n + 1, len - n - 1);
      out[len - n - 1] = 0;
      return true;
    }
    p = end;
  }
  return false;
}

bool sameSecret(const char* a, const char* b) {
  const size_t la = strlen(a), lb = strlen(b);
  unsigned diff = la != lb;
  for (size_t i = 0; i < la; i++) diff |= unsigned(a[i] ^ b[lb ? i % lb : 0]);
  return !diff && la;
}

bool hostAllowed(const char* host) {
  char h[64];
  size_t n = 0;
  for (; host && host[n] && host[n] != ':' && n < sizeof h - 1; n++) h[n] = char(tolower(static_cast<unsigned char>(host[n])));
  h[n] = 0;
  if (!n || n == sizeof h - 1) return false;
  if (h[n - 1] == '.') h[--n] = 0;
  if (!strchr(h, '.')) return true;  // "busanzeige"
  if (strspn(h, "0123456789.") == n) return true;
  for (const char* end : {".local", ".fritz.box", ".lan", ".home", ".home.arpa", ".internal", ".localdomain", ".speedport.ip"}) {
    const size_t e = strlen(end);
    if (n > e && !strcmp(h + n - e, end)) return true;
  }
  return false;
}
