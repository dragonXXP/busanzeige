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
  void fillRect(int x, int y, int rw, int rh, uint16_t c) {
    for (int j = max(y, 0); j < min(y + rh, h); j++)
      for (int i = max(x, 0); i < min(x + rw, w); i++) px[j * w + i] = c;
  }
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
  uint16_t readPixel(int x, int y) { return px[y * w + x]; }
  void createSprite(int sw, int sh) { w = sw, h = sh, px.assign(sw * sh, 0); }
  void fillSprite(uint16_t c) { fillScreen(c); }
  void pushSprite(int x, int y) {
    for (int j = 0; j < h; j++)
      for (int i = 0; i < w; i++) out->fillRect(x + i, y + j, 1, 1, px[j * w + i]);
  }
};
