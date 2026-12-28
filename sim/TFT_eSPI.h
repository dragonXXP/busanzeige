#pragma once
#include <Arduino.h>
#include <vector>

// Draws into a RGB565 buffer instead of the panel.
class TFT_eSPI {
 public:
  int w = 320, h = 240;
  std::vector<uint16_t> px = std::vector<uint16_t>(320 * 240);
  bool inverted = false;

  void init() {}
  void setRotation(int) {}
  void invertDisplay(bool on) { inverted = on; }
  void writecommand(int) {}
  void writedata(int) {}
  int left = 0, right = 1 << 20;  // of the viewport; its height is always the full one here
  void setViewport(int x, int, int vw, int, bool) { left = x, right = x + vw; }
  void resetViewport() { left = 0, right = 1 << 20; }
  void fillRect(int x, int y, int rw, int rh, uint16_t c) {
    for (int j = max(y, 0); j < min(y + rh, h); j++)
      for (int i = max(x, left); i < min(min(x + rw, w), right); i++) px[j * w + i] = c;
  }
  void startWrite() {}
  void endWrite() {}
  void setAddrWindow(int x, int y, int ww, int) { winX = atX = x, winW = ww, atY = y; }
  void pushPixels(const void* data, uint32_t len) {
    for (const uint16_t* p = static_cast<const uint16_t*>(data); len--; p++) {
      if (atX >= 0 && atX < w && atY >= 0 && atY < h) px[atY * w + atX] = *p;
      if (++atX == winX + winW) atX = winX, atY++;
    }
  }
  void drawPixel(int x, int y, uint16_t c) { fillRect(x, y, 1, 1, c); }
  void fillScreen(uint16_t c) { fillRect(0, 0, w, h, c); }
  void drawFastHLine(int x, int y, int len, uint16_t c) { fillRect(x, y, len, 1, c); }
  void drawFastVLine(int x, int y, int len, uint16_t c) { fillRect(x, y, 1, len, c); }
  void fillRoundRect(int x, int y, int rw, int rh, int r, uint16_t c) {
    for (int j = 0; j < rh; j++) {
      int in = inset(j, rh, r);
      fillRect(x + in, y + j, rw - 2 * in, 1, c);
    }
  }
  void drawRoundRect(int x, int y, int rw, int rh, int r, uint16_t c) {
    for (int j = 0; j < rh; j++) {
      int in = inset(j, rh, r), next = j == 0 || j == rh - 1 ? rw / 2 : max(inset(j < rh / 2 ? j - 1 : j + 1, rh, r), in + 1);
      fillRect(x + in, y + j, next - in, 1, c);
      fillRect(x + rw - next, y + j, next - in, 1, c);
    }
  }

 private:
  int winX = 0, winW = 320, atX = 0, atY = 0;
  static int inset(int row, int rh, int r) {  // how far a rounded corner cuts into this row
    int d = r - min(row, rh - 1 - row);
    if (d <= 0) return 0;
    int in = 0;
    while (in < r && (r - in) * (r - in) + d * d > r * r + r) in++;
    return in;
  }
};

class TFT_eSprite : public TFT_eSPI {
  TFT_eSPI* out;

 public:
  explicit TFT_eSprite(TFT_eSPI* t) : out(t) {}
  void setColorDepth(int) {}
  void* getPointer() { return px.data(); }
  uint16_t readPixel(int x, int y) { return px[y * w + x]; }
  void createSprite(int sw, int sh) { w = sw, h = sh, px.assign(sw * sh, 0); }
  void fillSprite(uint16_t c) { fillScreen(c); }
  void pushSprite(int x, int y) { pushSprite(x, y, 0, 0, w, h); }
  bool pushSprite(int x, int y, int sx, int sy, int sw, int sh) {
    for (int j = 0; j < sh; j++)
      for (int i = 0; i < sw; i++) out->fillRect(x + i, y + j, 1, 1, px[(sy + j) * w + sx + i]);
    return true;
  }
};
