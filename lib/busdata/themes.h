#pragma once
#include <cstdint>
#include "departures.h"
#include "settings.h"

// Colors 0xRRGGBB
struct Palette {
  uint32_t head, headText, stripe;  // title bar; the stripe below it
  uint32_t cols, colsText;          // column headings
  uint32_t row1, row2;              // every other row; row2 is also the color of the LEDs that are off, of the gaps between LCD rows, of the RULES
  uint32_t text, muted;             // muted = timetable only, no live data
  uint32_t late, go;                // delay; "leave now"
};
// MIXED = S-Bahn round, trams with corners
// SYMBOL = as in Hamburg: U-Bahn with corners, S-Bahn a pill, buses a hexagon, all of them equally wide
// LOGO = as in Berlin: buses and trams have a small sign, next to it the plain number
enum class Shape : uint8_t { RECT, ROUND, PILL, MIXED, SYMBOL, LOGO };
enum class Letters : uint8_t { PRINT, DOTS, TALL_DOTS };
enum class Weight : uint8_t { LIGHT, STRONG, HEAVY };  // bold: nothing, line and minutes, everything
enum : uint32_t {
  PLAIN = 1,         // line numbers without a badge, except in a color of one's own
  LINE_RIGHT = 2,    // they stand next to the destination
  TICKS = 4,         // little lines in front of the headings
  BOLD_HEADS = 8,
  SMALL_UNIT = 16,   // the "min" is smaller than its number
  GAPS = 32,         // every row is a display of its own
  STRIPE_TOP = 64,
  THIN_TITLE = 128,
  DOT_CLOCK = 256,   // the clock is made of LEDs, the title is printed
  DOT_HEAD = 512,    // ... or everything is
  H_SIGN = 1024,     // the sign of a stop in front of its name
  BOLD_CLOCK = 2048,
  LIGHT_CLOCK = 4096,
  RULES = 8192,          // thin lines between the rows
  INVERSE = 16384,       // every line number in a box of the text's color; with LINE_RIGHT the box is as high as the row
  LARGE_NUMBERS = 32768,  // line and minutes one size larger than the destination
  SYMBOL_HEAD = 65536,   // the symbol of U-Bahn, S-Bahn or bus in front of the title
};

struct Theme {
  const char* id;      // the provider's id: what this network gets by itself; its other designs have ids of their own
  const char* net;     // the network it belongs to, "" = none
  const char* type;    // shown in the web page: "Bildschirm", "LED-Tafel"
  const char* where;   // ... and where the real one can be found
  Shape shape;
  uint32_t badge;      // lines without an official color; also buttons if the title bar has no color
  const char* lines;   // "1:ed1c24,2:0071bc", see tools/gen_line_colors.py; only for the designs of a network
  Letters letters;
  Weight weight;
  uint32_t traits;
  const char* heads[3];  // column headings; nullptr = the real displays have none
  const char* when[3];   // before and after the minutes, instead of "jetzt"
  Palette light, dark;
};

int themeCount();
const Theme& themeAt(int i);
bool themeExists(const char* id);
const Theme& themeFor(const Settings& s);  // chosen design, else the network's
uint32_t textOn(uint32_t bg);              // black or white, whichever is readable
uint32_t officialColor(const char* provider, const char* line);
// own color > official color of the network > S/U/RE convention > badge color of the design
uint32_t lineColor(const Settings& s, const char* line);
bool hasBadge(const Settings& s, const char* line);  // the number stands in a field of some color
bool ownBadge(const Settings& s, const char* line);  // ... of one the user has chosen
bool hasLogo(const Settings& s, const char* line, Kind kind);  // see Shape::LOGO
Kind kindByName(Kind kind, const char* line);  // U2 is a U-Bahn, even if the feed doesn't tell
uint32_t accentOf(const Theme& t);  // for buttons: a color even if the title bar is black or white
