#include "dotfont.h"
#include <cstring>

#include "dot_font.inc"

template <int N>
static const DotGlyph* find(const DotGlyph (&table)[N], uint32_t code) {
  int lo = 0, hi = N;
  while (lo < hi) {
    const int mid = (lo + hi) / 2;
    if (table[mid].code < code) lo = mid + 1;
    else hi = mid;
  }
  return lo < N && table[lo].code == code ? &table[lo] : nullptr;
}

static uint32_t plainLetter(uint32_t c) {  // without the accents a German board doesn't have
  if (c >= 0x2010 && c <= 0x2015) return '-';
  if (c == 0x2018 || c == 0x2019 || c == 0xB4 || c == '`') return '\'';
  if (c >= 0x201A && c <= 0x201F) return '"';
  if (c == 0xB7 || c == 0x2022) return '.';
  static const char BASE[] = "AAAAAAACEEEEIIIIDNOOOOOxOUUUUYPsaaaaaaaceeeeiiiidnooooo-ouuuuypy";  // from 0xC0 on
  static_assert(sizeof BASE == 0x100 - 0xC0 + 1, "one for each");
  return c >= 0xC0 && c <= 0xFF ? BASE[c - 0xC0] : ' ';
}

DotGlyph dotGlyph(uint32_t code, bool bold) {
  if (bold)
    if (const DotGlyph* g = find(BOLD_DOTS, code)) return *g;
  const DotGlyph* g = find(PLAIN_DOTS, code);
  if (!g) return dotGlyph(plainLetter(code), bold);
  DotGlyph out = *g;
  if (bold && code != ' ') {
    out.width++;
    for (uint8_t& r : out.rows) r |= r << 1;
  }
  return out;
}

uint32_t nextLetter(const char*& s) {
  uint32_t c = static_cast<unsigned char>(*s);
  if (!c) return 0;
  s++;
  if (c < 0x80) return c;
  int more = c >= 0xF0 ? 3 : c >= 0xE0 ? 2 : c >= 0xC0 ? 1 : 0;
  c &= 0x3F >> more;
  for (; more && (*s & 0xC0) == 0x80; more--) c = c << 6 | (*s++ & 0x3F);
  return c ? c : ' ';
}

int dotWidth(const char* s, bool bold) {
  int w = 0;
  while (const uint32_t c = nextLetter(s)) w += dotGlyph(c, bold).width + 1;
  return w ? w - 1 : 0;
}
