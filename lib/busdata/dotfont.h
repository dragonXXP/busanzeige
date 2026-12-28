#pragma once
#include <cstdint>

// Letters made of dots, as on the LED boards at the stops: seven dots high, two more below the line. Drawn in tools/dotfont.txt.
constexpr int DOT_CAP = 7, DOT_ROWS = 9;
struct DotGlyph {
  uint16_t code;
  uint8_t width;
  uint8_t rows[DOT_ROWS];  // the lowest bit is on the right
};
DotGlyph dotGlyph(uint32_t code, bool bold);  // bold = every dot has a second one to its right; é becomes e, unknown ones a blank
uint32_t nextLetter(const char*& utf8);       // 0 = the end
int dotWidth(const char* utf8, bool bold);    // in dots, with one blank between the letters
