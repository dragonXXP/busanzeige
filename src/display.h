#pragma once
#include <TFT_eSPI.h>
#include <U8g2_for_TFT_eSPI.h>
#include "board.h"
#include "settings.h"

// true = mounted with the USB port on the other side; flips display and touch together
constexpr bool UPSIDE_DOWN = true;

extern TFT_eSPI tft;
extern U8g2_for_TFT_eSPI u8f;

constexpr uint16_t rgb565(uint32_t c) { return ((c >> 8) & 0xF800) | ((c >> 5) & 0x07E0) | ((c >> 3) & 0x001F); }

struct UiColors {  // RGB565, follow the design; for the screens besides the board
  uint16_t head, headText, bg, alt, panel, text, muted, key;
};
extern UiColors ui;

void displayBegin();
void displayTheme(const Settings& s, bool dark);
void setInverted(bool on);  // per-device: panel variants differ

struct Layout {  // where things ended up; the web page puts its handles there
  int rowY, rowH, xDest, xMin;
};
// Paints the board in horizontal bands and hands each one to sink. Screen and web preview use the same painter.
constexpr int BAND_H = 40;
using BandSink = void (*)(TFT_eSprite& band, int y);
void paintBoard(const Board& b, const Settings& s, BandSink sink);
void drawBoard(const Board& b, const Settings& s);
Layout boardLayout(const Board& b, const Settings& s);
int headerHeight(const Look& look);

void setBacklight(int level);  // 0 = off, 1..BRIGHT_LEVELS
void drawInfo(const char* ip, const char* host, const char* ssid, int level, bool hasPassword);
void drawBrightness(int level);  // redraws only the level indicator
enum class InfoHit { NONE, WIFI, DIMMER, BRIGHTER, PASSWORD };
InfoHit infoHit(int x, int y, bool hasPassword);
void drawMessage(const char* title, const char* text);
void drawSetupHint(const char* title, const char* url);  // QR code: go on in the browser
void drawUpdateProgress(int pct, const char* version);
// small helpers shared with the wifi setup screens
void textAt(TFT_eSPI& g, int x, int y, const uint8_t* font, uint16_t fg, const char* s, bool right = false);
void button(int x, int y, int w, int h, const char* label, bool primary);
