#pragma once
#include <cstdint>
#include "settings.h"

// Colors 0xRRGGBB
struct Palette {
  uint32_t head, headText, stripe;  // title bar; the stripe below it
  uint32_t cols, colsText;          // column headings
  uint32_t row1, row2;
  uint32_t text, muted;             // muted = timetable only, no live data
  uint32_t late, go;                // delay; "leave now"
};
enum class Shape : uint8_t { RECT, ROUND, PILL };

struct Theme {
  const char* id;      // provider id, or a design of its own
  const char* name;
  Shape shape;
  uint32_t badge;      // lines without an official color
  const char* lines;   // "1:ed1c24,2:0071bc", see tools/gen_line_colors.py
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
