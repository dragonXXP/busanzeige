#include "themes.h"
#include <algorithm>
#include <cstdlib>
#include <cstring>
#include "departures.h"
#include "providers.h"

#include "line_colors.inc"

// The designs follow photos of the displays at the stops (December 2026, sources in docs/anzeigen.md).
// Order: head, headText, stripe | cols, colsText | row1, row2 | text, muted | late, go
constexpr Palette night(uint32_t head, uint32_t headText, uint32_t stripe) {
  return {head, headText, stripe, 0x1E2226, 0x8C959D, 0x101214, 0x181B1E, 0xF1F3F4, 0x8C959D, 0xFF6B5E, 0x35C46A};
}
constexpr Palette day(uint32_t head, uint32_t headText, uint32_t stripe, uint32_t cols, uint32_t row2) {
  return {head, headText, stripe, cols, 0x5C646B, 0xFFFFFF, row2, 0x1C1F22, 0x7E868C, 0xC81E1E, 0x178A45};
}
// an LED board: printed letters on the panel, below them the LEDs; low = darker, for times without live data
constexpr Palette leds(uint32_t panel, uint32_t print, uint32_t led, uint32_t low, uint32_t late = 0xFF5A1E, uint32_t off = 0x1C1610) {
  return {panel, print, panel, panel, print, 0x000000, off, led, low, late, led};
}
constexpr uint32_t WHITE = 0xECEAE4, GREY = 0xA3A19C;  // printed letters by day and at night

// First what a network gets by itself: a real screen if there is one, else the LED board. Then its other displays.
static const Theme THEMES[] = {
    {"kvg-kiel", "kvg-kiel", "LED-Tafel", "orange Schrift", Shape::ROUND, 0xA0302C, LINES_KVG, Letters::DOTS, Weight::LIGHT, PLAIN | LINE_RIGHT | TICKS,
     {"Linie", "Ziel", "Abfahrt"}, {"", " Min.", "sofort"},
     leds(0x26282B, WHITE, 0xFF8C1A, 0x9E5712), leds(0x18191B, GREY, 0xFF8C1A, 0x9E5712)},
    // no photo of a real one found: the colors of the operator's website
    {"svg-sylt", "svg-sylt", "Freier Entwurf", "kein Foto vom Original gefunden", Shape::ROUND, 0x0053A0, "", Letters::PRINT, Weight::STRONG, 0,
     {"Linie", "Ziel", "Min"}, {"", "", "jetzt"},
     day(0x0053A0, 0xFFFFFF, 0xCC4790, 0xDCE8F3, 0xF0F6FB), night(0x003B73, 0xFFFFFF, 0xCC4790)},
    // new since 2025, at bus stops and at the entrances of the U-Bahn
    {"hvv", "hvv", "Bildschirm", "neu seit 2025", Shape::SYMBOL, 0xE2001A, LINES_HVV, Letters::PRINT, Weight::STRONG, RULES | SYMBOL_HEAD | LIGHT_CLOCK,
     {nullptr, nullptr, nullptr}, {"", " Min.", "sofort"},
     {0x034883, 0xFFFFFF, 0xFFFFFF, 0x034883, 0xC5D8E8, 0x034883, 0x6E9AC0, 0xFFFFFF, 0x9FBCD5, 0xFFC46B, 0x2FA85E},
     {0x02284B, 0xE2E9EF, 0x9DB2C4, 0x02284B, 0x8FA8BD, 0x02284B, 0x3E607D, 0xE2E9EF, 0x7F9AB1, 0xFFC46B, 0x258A4C}},
    {"hvv-led", "hvv", "LED-Tafel", "ältere Bushaltestellen", Shape::ROUND, 0xE2001A, "", Letters::DOTS, Weight::STRONG, PLAIN | TICKS | SMALL_UNIT | STRIPE_TOP,
     {"Linie", "Ziel", "Abfahrt"}, {"", " min", "sofort"},
     {0x0C0C0D, WHITE, 0xE2001A, 0x0C0C0D, WHITE, 0x000000, 0x1C1610, 0xFF8A00, 0x9E5600, 0xFF4A1E, 0xFF8A00},
     {0x0C0C0D, GREY, 0x8E0010, 0x0C0C0D, GREY, 0x000000, 0x1C1610, 0xFF8A00, 0x9E5600, 0xFF4A1E, 0xFF8A00}},
    // it shows neither name nor clock; the title bar has the color of its frame
    {"cvag-chemnitz", "cvag-chemnitz", "Bildschirm", "Hauptbahnhof", Shape::RECT, 0x00578B, LINES_CVAG, Letters::PRINT, Weight::LIGHT, INVERSE | LINE_RIGHT | THIN_TITLE | LIGHT_CLOCK,
     {nullptr, nullptr, nullptr}, {"", " min", "sofort"},
     {0x0C2A5E, 0xFFFFFF, 0x0C2A5E, 0x0F4A92, 0xC9DAEA, 0x0F4A92, 0x0F4A92, 0xF2FAFB, 0xA3BEDB, 0xFFC46B, 0x2FA85E},
     {0x081A3A, 0xDFE6EE, 0x081A3A, 0x0A2C58, 0x93A9C2, 0x0A2C58, 0x0A2C58, 0xDCE6EC, 0x7E98B8, 0xFFC46B, 0x258A4C}},
    {"cvag-led", "cvag-chemnitz", "LED-Tafel", "die übrigen Haltestellen", Shape::ROUND, 0x00578B, "", Letters::TALL_DOTS, Weight::LIGHT, PLAIN | THIN_TITLE | DOT_CLOCK,
     {nullptr, nullptr, nullptr}, {"", " min", "sofort"},
     leds(0x0C0C0D, WHITE, 0xFFA800, 0xA06A00), leds(0x0C0C0D, GREY, 0xFFA800, 0xA06A00)},
    // the yellow sign of the stop with a small e-paper in it
    {"dvb-dresden", "dvb-dresden", "E-Paper", "kleine Haltestellen", Shape::RECT, 0x005E79, LINES_DVB, Letters::PRINT, Weight::STRONG, INVERSE | RULES | THIN_TITLE | LIGHT_CLOCK,
     {"Linie", "", "in Min"}, {"", "", "jetzt"},
     {0xFDC400, 0x141414, 0xFDC400, 0xFDC400, 0x141414, 0xDFE4E6, 0xA3ACB2, 0x1D2530, 0x6F7A83, 0xB3141E, 0x178A45},
     {0xA88200, 0x101010, 0xA88200, 0xA88200, 0x101010, 0x15191C, 0x3A4247, 0xD8DEE0, 0x7D888F, 0xFF7A6B, 0x2B8A57}},
    {"dvb-led", "dvb-dresden", "LED-Tafel", "große Haltestellen", Shape::ROUND, 0x005E79, "", Letters::DOTS, Weight::HEAVY, PLAIN,
     {"Linie", "Ziel", "in Min"}, {"", "", "jetzt"},
     {0xFDC400, 0x101010, 0x0C0C0D, 0x0C0C0D, WHITE, 0x000000, 0x1C1610, 0xFF9400, 0xA05C00, 0xFF4A1E, 0xFF9400},
     {0xA88200, 0x101010, 0x0C0C0D, 0x0C0C0D, GREY, 0x000000, 0x1C1610, 0xFF9400, 0xA05C00, 0xFF4A1E, 0xFF9400}},
    {"vvo", "vvo", "Bildschirm", "Busbahnhof Meißen", Shape::ROUND, 0x005D79, LINES_DVB, Letters::PRINT, Weight::LIGHT, PLAIN | THIN_TITLE,
     {nullptr, nullptr, nullptr}, {"", "", "jetzt"},
     {0x1B5E8C, 0xFFFFFF, 0xCFE3DA, 0x122B3D, 0xB8C7D0, 0x122B3D, 0x122B3D, 0xF4F7F8, 0x93A7B3, 0xFFB38A, 0x35A56A},
     {0x123F5E, 0xE4EAED, 0x7D8C86, 0x0B1B27, 0x9AA9B2, 0x0B1B27, 0x0B1B27, 0xE4EAED, 0x7F919C, 0xFFB38A, 0x2B8A57}},
    // the cities of the VRR each have their own displays
    {"vrr", "vrr", "LCD-Säule", "Bochum", Shape::RECT, 0xD2002E, LINES_RUHR, Letters::DOTS, Weight::STRONG, PLAIN | SMALL_UNIT | GAPS,
     {nullptr, nullptr, nullptr}, {"", " min", "sofort"},
     {0xF1F1EE, 0x1B1C1A, 0xD2002E, 0xBAC5A0, 0x3C4234, 0xBAC5A0, 0x2A2C28, 0x161A12, 0x5F6852, 0x8E1420, 0x161A12},
     {0x3A3B39, 0xE4E4E0, 0x8E001E, 0x7E8968, 0x20241A, 0x7E8968, 0x141513, 0x0B0E08, 0x434A38, 0x5E0A14, 0x0B0E08}},
    {"vrr-led", "vrr", "LED-Tafel", "Düsseldorf", Shape::RECT, 0x008339, "", Letters::DOTS, Weight::LIGHT, PLAIN | DOT_HEAD,
     {"LINIE", "ZIEL", "IN"}, {"", " Min", "sofort"},
     leds(0x000000, 0xFF9A1E, 0xFF9A1E, 0xA06010), leds(0x000000, 0xFF9A1E, 0xFF9A1E, 0xA06010)},
    {"ruhrbahn", "ruhrbahn", "LED-Tafel", "blaue Tafel", Shape::RECT, 0x003366, LINES_RUHR, Letters::DOTS, Weight::LIGHT, PLAIN,
     {nullptr, nullptr, nullptr}, {"", " min", "sofort"},
     leds(0x2B3A7B, 0xFFFFFF, 0xFFA800, 0xA06A00), leds(0x1B2550, 0xC4C8D6, 0xFFA800, 0xA06A00)},
    {"rsvg", "rsvg", "Bildschirm", "Bushaltestellen", Shape::RECT, 0x161F57, LINES_VRS, Letters::PRINT, Weight::HEAVY, PLAIN | TICKS,
     {"Linie", "Ziel", "Abfahrt"}, {"", " min", "sofort"},
     {0x2B3A78, 0xFFFFFF, 0x2B3A78, 0x2B3A78, 0xB9BFE6, 0x2B3A78, 0x2B3A78, 0xC8E000, 0x8FA05C, 0xFFA07A, 0x3E9A4E},
     {0x19224A, 0xD9DCEE, 0x19224A, 0x19224A, 0x9096BD, 0x19224A, 0x19224A, 0xC8E000, 0x7C8B4E, 0xFFA07A, 0x32803F}},
    {"kvv", "kvv", "Bildschirm", "U-Bahnhöfe", Shape::MIXED, 0xC30A37, LINES_KVV, Letters::PRINT, Weight::STRONG, H_SIGN,
     {nullptr, nullptr, nullptr}, {"in ", " min", "sofort"},
     {0xB00D30, 0xFFFFFF, 0xB00D30, 0xC8F0FA, 0x35545E, 0xC8F0FA, 0xB9E6F2, 0x14282F, 0x5F7F89, 0xC01030, 0x178A45},
     {0x780820, 0xF0DDE1, 0x780820, 0x10313B, 0x8FB4BF, 0x10313B, 0x163D49, 0xDDF3F8, 0x86A9B3, 0xFF8A80, 0x2FA85E}},
    {"kvv-led", "kvv", "LED-Tafel", "Haltestellen an der Straße", Shape::MIXED, 0xC30A37, "", Letters::DOTS, Weight::LIGHT, PLAIN | THIN_TITLE | DOT_CLOCK,
     {nullptr, nullptr, nullptr}, {"in ", " min", "sofort"},
     leds(0x0C0C0D, WHITE, 0xFFA000, 0xA06400), leds(0x0C0C0D, GREY, 0xFFA000, 0xA06400)},
    {"evag-erfurt", "evag-erfurt", "LED-Tafel", "rote Schrift", Shape::RECT, 0xE37222, LINES_EVAG, Letters::DOTS, Weight::HEAVY, PLAIN | THIN_TITLE | LINE_RIGHT | TICKS,
     {"Linie", "Ziel", "Abfahrt"}, {"", "min", "sofort"},
     leds(0x0C0C0D, WHITE, 0xFF281C, 0xA01C14, 0xFFA088, 0x1C1210), leds(0x0C0C0D, GREY, 0xFF281C, 0xA01C14, 0xFFA088, 0x1C1210)},
    {"jnv-jena", "jnv-jena", "LED-Tafel", "weiße Schrift", Shape::PILL, 0x002C77, LINES_JENA, Letters::DOTS, Weight::LIGHT, PLAIN | THIN_TITLE | DOT_CLOCK | BOLD_CLOCK,
     {"Linie", "Ziel", "Abfahrt"}, {"", " min", "sofort"},
     leds(0x0C0C0D, WHITE, 0xF4F6F8, 0x969A9E, 0xFF7A5C, 0x181818), leds(0x0C0C0D, GREY, 0xF4F6F8, 0x969A9E, 0xFF7A5C, 0x181818)},
    // the screens at bus and tram stops; the title bar is the sign with the name that hangs next to them
    {"bvg", "bvg", "Bildschirm", "Bus und Tram", Shape::LOGO, 0x95276E, LINES_BVG, Letters::PRINT, Weight::STRONG, RULES | LARGE_NUMBERS | STRIPE_TOP | THIN_TITLE | LIGHT_CLOCK,
     {nullptr, nullptr, nullptr}, {"", "'", "sofort"},
     {0xF4F7F7, 0x1F262B, 0x95276E, 0xF4F7F7, 0x4A555C, 0xF4F7F7, 0xB4BDC1, 0x1F262B, 0x7A868D, 0xC01030, 0x178A45},
     {0x0E1113, 0xEDF0F1, 0x95276E, 0x0E1113, 0x9AA5AB, 0x0E1113, 0x3A4349, 0xEDF0F1, 0x8A959C, 0xFF7A6B, 0x2B8A57}},
    // there the name stands below the departures; here it stays on top, where the clock is
    {"bvg-led", "bvg", "LED-Tafel", "DAISY in den U-Bahnhöfen", Shape::RECT, 0xA5027D, "", Letters::TALL_DOTS, Weight::LIGHT, PLAIN | BOLD_HEADS,
     {"Linie", "Ziel", "Abfahrt in"}, {"", " min", "sofort"},
     {0xF4F4F2, 0x141414, 0xF0D722, 0xF4F4F2, 0x141414, 0x000000, 0x1C1610, 0xFFB000, 0xA87400, 0xFF5A1E, 0xFFB000},
     {0x3A3B3C, 0xE4E4E2, 0x8C7D0F, 0x3A3B3C, 0xE4E4E2, 0x000000, 0x1C1610, 0xFFB000, 0xA87400, 0xFF5A1E, 0xFFB000}},
    // how this display looked at first
    {"classic", "", "Klassisch", "Rot und Creme, ohne Vorbild", Shape::ROUND, 0xA0302C, "", Letters::PRINT, Weight::STRONG, 0,
     {"Linie", "Ziel", "Min"}, {"", "", "jetzt"},
     {0xA0302C, 0xFFFFFF, 0xA0302C, 0xD9D1BF, 0x6E685D, 0xF3EEE3, 0xE6DFD0, 0x222222, 0x8A8478, 0xC81E1E, 0x178A45},
     night(0x7E2522, 0xFFFFFF, 0xC10A27)},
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
  if (network && !strcmp(network->id, "hvv")) {  // Hamburg marks its buses by kind: express, night, all others
    if (*line == 'X') return 0x1E962A;
    if (*line == '6' && strlen(line) == 3) return 0x000000;
  }
  const bool digit = line[0] && (line[1] == ' ' || (line[1] >= '0' && line[1] <= '9'));
  if (*line == 'S' && digit) return 0x408335;  // the usual green and blue of S-Bahn and U-Bahn
  if (*line == 'U' && digit) return 0x1455C0;
  if (!strncmp(line, "RE", 2) || !strncmp(line, "RB", 2) || !strncmp(line, "IC", 2)) return 0x64717B;
  return (network ? *network : THEMES[0]).badge;
}

static const LineColor* ownColor(const Settings& s, const char* line) {
  for (int i = 0; i < s.look.colorCount; i++)
    if (sameLine(line, s.look.colors[i].line, strlen(s.look.colors[i].line))) return &s.look.colors[i];
  return nullptr;
}

uint32_t lineColor(const Settings& s, const char* line) {
  if (const LineColor* own = ownColor(s, line)) return own->color & 0xFFFFFF;
  return officialColor(s.provider, line);  // the lines belong to the network, not to the design
}

bool hasBadge(const Settings& s, const char* line) {
  const uint32_t traits = themeFor(s).traits;
  return traits & INVERSE || (s.look.badges && (!(traits & PLAIN) || ownColor(s, line)));
}
bool ownBadge(const Settings& s, const char* line) { return s.look.badges && ownColor(s, line); }

Kind kindByName(Kind kind, const char* line) {
  if (kind != Kind::OTHER) return kind;
  const bool digit = *line && (line[1] == ' ' || (line[1] >= '0' && line[1] <= '9'));
  if (*line == 'U' && digit) return Kind::METRO;
  if (*line == 'S' && digit) return Kind::SBAHN;
  if (!strncmp(line, "RE", 2) || !strncmp(line, "RB", 2)) return Kind::TRAIN;
  return kind;
}
bool hasLogo(const Settings& s, const char* line, Kind kind) {
  if (themeFor(s).shape != Shape::LOGO || !s.look.badges || ownColor(s, line)) return false;
  kind = kindByName(kind, line);
  return kind == Kind::BUS || kind == Kind::LONG_BUS || kind == Kind::TRAM || kind == Kind::TAXI || kind == Kind::OTHER;
}

uint32_t accentOf(const Theme& t) {
  const int r = t.light.head >> 16 & 255, g = t.light.head >> 8 & 255, b = t.light.head & 255;
  return std::max(r, std::max(g, b)) - std::min(r, std::min(g, b)) < 40 ? t.badge : t.light.head;
}
