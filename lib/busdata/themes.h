#pragma once
#include <cstdint>
#include "settings.h"

// Colors 0xRRGGBB
struct Palette {
  uint32_t head, headText, stripe;  // title bar; the stripe below it
  uint32_t cols, colsText;          // column headings
  uint32_t row1, row2;              // every other row; row2 is the color of the LEDs that are off, or of the gaps between LCD rows
  uint32_t text, muted;             // muted = timetable only, no live data
  uint32_t late, go;                // delay; "leave now"
};
enum class Shape : uint8_t { RECT, ROUND, PILL, MIXED };  // MIXED = S-Bahn round, trams with corners
enum class Letters : uint8_t { PRINT, DOTS, TALL_DOTS };
enum class Weight : uint8_t { LIGHT, STRONG, HEAVY };  // bold: nothing, line and minutes, everything
enum : uint16_t {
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
};

struct Theme {
  const char* id;      // provider id, or a design of its own
  const char* name;
  Shape shape;
  uint32_t badge;      // lines without an official color; also buttons if the title bar has no color
  const char* lines;   // "1:ed1c24,2:0071bc", see tools/gen_line_colors.py; only for the designs of a network
  Letters letters;
  Weight weight;
  uint16_t traits;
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
bool hasBadge(const Settings& s, const char* line);
uint32_t accentOf(const Theme& t);  // for buttons: a color even if the title bar is black or white
