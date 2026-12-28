#include "themes.h"
#include <cstdlib>
#include <cstring>
#include "departures.h"
#include "providers.h"

#include "line_colors.inc"

// Title colors come from the operators' websites and logos (December 2026).
// Order: head, headText, stripe | cols, colsText | row1, row2 | text, muted | late, go
constexpr Palette night(uint32_t head, uint32_t headText, uint32_t stripe) {
  return {head, headText, stripe, 0x1E2226, 0x8C959D, 0x101214, 0x181B1E, 0xF1F3F4, 0x8C959D, 0xFF6B5E, 0x35C46A};
}
constexpr Palette day(uint32_t head, uint32_t headText, uint32_t stripe, uint32_t cols, uint32_t row2) {
  return {head, headText, stripe, cols, 0x5C646B, 0xFFFFFF, row2, 0x1C1F22, 0x7E868C, 0xC81E1E, 0x178A45};
}

static const Theme THEMES[] = {
    // modelled on a real KVG stop display, see docs/superpowers/specs/referenz-anzeige.png
    {"kvg-kiel", "KVG Kiel (klassisch)", Shape::ROUND, 0xA0302C, LINES_KVG,
     {0xA0302C, 0xFFFFFF, 0xA0302C, 0xD9D1BF, 0x6E685D, 0xF3EEE3, 0xE6DFD0, 0x222222, 0x8A8478, 0xC81E1E, 0x178A45},
     night(0x7E2522, 0xFFFFFF, 0xC10A27)},
    {"svg-sylt", "SVG Sylt", Shape::ROUND, 0x0053A0, "", day(0x0053A0, 0xFFFFFF, 0xCC4790, 0xDCE8F3, 0xF0F6FB), night(0x003B73, 0xFFFFFF, 0xCC4790)},
    {"hvv", "HVV Hamburg", Shape::ROUND, 0xFA1E41, LINES_HVV, day(0xFA1E41, 0xFFFFFF, 0x1455EB, 0xE1E6F0, 0xF3F5FA), night(0x8C0041, 0xFFFFFF, 0xFA1E41)},
    {"cvag-chemnitz", "CVAG Chemnitz", Shape::ROUND, 0x00578B, LINES_CVAG, day(0x00578B, 0xFFFFFF, 0x007BC4, 0xDBE7EF, 0xF0F5F9), night(0x003F66, 0xFFFFFF, 0x007BC4)},
    {"dvb-dresden", "DVB Dresden", Shape::ROUND, 0x005E79, LINES_DVB, day(0xFDC400, 0x1C1F22, 0x1C1F22, 0xF5EBC8, 0xFDF8E8), night(0xFDC400, 0x1C1F22, 0x8A6B00)},
    {"vvo", "VVO Oberelbe", Shape::ROUND, 0x005D79, LINES_DVB, day(0x0075BF, 0xFFFFFF, 0x159A34, 0xDAE9F4, 0xEFF6FB), night(0x00507F, 0xFFFFFF, 0x159A34)},
    {"vrr", "VRR", Shape::RECT, 0x008339, LINES_RUHR, day(0x008339, 0xFFFFFF, 0x52AE32, 0xDCEBDF, 0xF1F8F2), night(0x005A28, 0xFFFFFF, 0x52AE32)},
    {"ruhrbahn", "Ruhrbahn", Shape::RECT, 0x003366, LINES_RUHR, day(0x003366, 0xFFFFFF, 0xFFCC00, 0xDDE3EB, 0xF1F4F8), night(0x00264D, 0xFFFFFF, 0xFFCC00)},
    {"rsvg", "RSVG", Shape::RECT, 0x161F57, LINES_VRS, day(0x161F57, 0xFFFFFF, 0x00BDE3, 0xDDE0EE, 0xF1F3FA), night(0x121944, 0xFFFFFF, 0x00BDE3)},
    {"kvv", "KVV Karlsruhe", Shape::ROUND, 0xC30A37, LINES_KVV, day(0xC30A37, 0xFFFFFF, 0xFFCB04, 0xF1E3E6, 0xFAF5F6), night(0x8E0728, 0xFFFFFF, 0xFFCB04)},
    {"evag-erfurt", "EVAG Erfurt", Shape::RECT, 0xE37222, LINES_EVAG, day(0xE82337, 0xFFFFFF, 0xE37222, 0xF6E4DC, 0xFCF6F2), night(0xA3182A, 0xFFFFFF, 0xE37222)},
    {"jnv-jena", "JNV Jena", Shape::PILL, 0x002C77, LINES_JENA, day(0x002C77, 0xFFFFFF, 0xF0BA46, 0xDCE2EE, 0xF1F4F9), night(0x00205A, 0xFFFFFF, 0xF0BA46)},
    {"bvg", "BVG Berlin", Shape::RECT, 0xA5027D, LINES_BVG, day(0xF0D722, 0x252525, 0x252525, 0xF4EFC9, 0xFCFAEA), night(0xF0D722, 0x252525, 0x8C7D0F)},
    // for every network: amber on black like the older LED boards at the stops
    {"led", "LED-Tafel (Bernstein)", Shape::RECT, 0x3A2600, nullptr,
     {0x000000, 0xFFB000, 0x5C3F00, 0x000000, 0xA87400, 0x000000, 0x0B0700, 0xFFB000, 0xA87400, 0xFF6A2B, 0x35C46A},
     {0x000000, 0xFFB000, 0x5C3F00, 0x000000, 0xA87400, 0x000000, 0x0B0700, 0xFFB000, 0xA87400, 0xFF6A2B, 0x35C46A}},
};

int themeCount() { return sizeof THEMES / sizeof THEMES[0]; }
const Theme& themeAt(int i) { return THEMES[i >= 0 && i < themeCount() ? i : 0]; }

static const Theme* find(const char* id) {
  for (const Theme& t : THEMES)
    if (id && !strcmp(t.id, id)) return &t;
  return nullptr;
}
bool themeExists(const char* id) { return find(id); }

const Theme& themeFor(const Settings& s) {
  const Theme* t = find(s.look.design);
  if (!t) t = find(providerById(s.provider).id);
  return t ? *t : THEMES[0];
}

uint32_t textOn(uint32_t c) {
  // the operators set white text on fairly light colors; this limit gives their choice for nearly all lines
  return ((c >> 16 & 255) * 299 + (c >> 8 & 255) * 587 + (c & 255) * 114) / 1000 > 185 ? 0x000000 : 0xFFFFFF;
}

static bool inTable(const char* table, const char* line, uint32_t& color) {
  for (const char* p = table; p && *p;) {
    const char* colon = strchr(p, ':');
    if (!colon) return false;
    if (sameLine(line, p, colon - p)) return color = strtoul(colon + 1, nullptr, 16), true;
    p = strchr(colon, ',');
    if (p) p++;
  }
  return false;
}

uint32_t officialColor(const char* provider, const char* line) {
  const Theme* network = find(providerById(provider).id);
  uint32_t color;
  if (network && inTable(network->lines, line, color)) return color;
  const bool digit = line[0] && (line[1] == ' ' || (line[1] >= '0' && line[1] <= '9'));
  if (*line == 'S' && digit) return 0x408335;  // the usual green and blue of S-Bahn and U-Bahn
  if (*line == 'U' && digit) return 0x1455C0;
  if (!strncmp(line, "RE", 2) || !strncmp(line, "RB", 2) || !strncmp(line, "IC", 2)) return 0x64717B;
  return (network ? *network : THEMES[0]).badge;
}

uint32_t lineColor(const Settings& s, const char* line) {
  for (int i = 0; i < s.look.colorCount; i++)
    if (sameLine(line, s.look.colors[i].line, strlen(s.look.colors[i].line))) return s.look.colors[i].color & 0xFFFFFF;
  const Theme& t = themeFor(s);
  return t.lines ? officialColor(s.provider, line) : t.badge;  // the lines belong to the network, not to the design
}
