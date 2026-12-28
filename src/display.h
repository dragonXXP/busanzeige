#pragma once
#include <TFT_eSPI.h>
#include <U8g2_for_TFT_eSPI.h>
#include "board.h"
#include "settings.h"
#include "vehicles.h"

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
  int dot;            // LED boards: pixels per LED; the page itself draws the ones that are off
  bool dotHead;       // the title bar and the headings have some, too
  uint32_t dotColor;
};
// Paints the board in horizontal bands and hands each one to sink. Screen and web preview use the same painter.
constexpr int BAND_H = 40;
// Memory is short, so the drawing buffer helps out: ours until something is painted. Only for the main loop.
constexpr size_t WORK_BYTES = 320 * BAND_H * 2;
void* workMemory();
using BandSink = void (*)(TFT_eSprite& band, int y, int h);
void paintBoard(const Board& b, const Settings& s, BandSink sink);
void drawBoard(const Board& b, const Settings& s);
void forgetScreen();         // the next picture is sent as a whole, even where nothing seems to have changed
extern uint32_t pixelsSent;  // since the start

struct Motion {  // a moment on the way from one board to the next
  const Board& from;
  float t;     // 0..1
  bool back;   // the list moves down (leafing back)
  int taken;   // this row was already taken by the vehicle, -1 = none
};
struct Region {  // what differs between two boards
  bool head;
  int first, last;  // rows; first > last = none
};
Region boardChanges(const Board& a, const Board& b, const Settings& s, int taken);
void drawMotion(const Board& b, const Settings& s, const Motion& m, const Region& r);
void drawCarScene(const Board& b, const Settings& s, int row, uint32_t ms, Guest guest);  // the vehicle stops in that row
void snowTime(int step);  // how far the flakes have come, in everything that is painted from now on
void drawSnow(const Board& b, const Settings& s);
// Texts that are too long. Everything painted on the screen shows them where they are at that moment.
bool scrollStep(const Board& b, uint32_t now, bool moving);  // true = some have moved; moving = rows of the last board are still around
void drawScroll(const Board& b, const Settings& s, const Region* painted = nullptr);  // only those, without what is painted anyway
uint8_t scrollBands(const Board& b);  // where they are, for drawBands()
void scrollReset();
// For src/show.cpp: paints the marked bands of the screen (bit 0 = the top one), the board first (nullptr = none), then over it.
void drawBands(const Board* b, const Settings& s, uint8_t bands, void (*over)());
void paintBox(int x, int y, int w, int h, uint32_t c, int alpha = 256);
void paintText(int cx, int y, const char* text, uint32_t c);  // large, centered
extern CarImage carImage;  // work space, only valid until the next vehicle is drawn
Layout boardLayout(const Board& b, const Settings& s);
int headerHeight(const Look& look);

void setBacklight(int level, bool smooth = false);  // 0 = off, 1..BRIGHT_LEVELS
void backlightLoop();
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
