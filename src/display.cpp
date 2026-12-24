#include "display.h"
#include <cstring>
#include "ota.h"  // FW_VERSION
#include "qrcodegen.h"
#include "themes.h"

TFT_eSPI tft;
U8g2_for_TFT_eSPI u8f;
UiColors ui;
static TFT_eSprite band(&tft);

static const uint8_t* const BOLD[] = {u8g2_font_helvB08_tf, u8g2_font_helvB10_tf, u8g2_font_helvB12_tf,
                                      u8g2_font_helvB14_tf, u8g2_font_helvB18_tf, u8g2_font_helvB24_tf};
static const uint8_t* const REGULAR[] = {u8g2_font_helvR08_tf, u8g2_font_helvR10_tf, u8g2_font_helvR12_tf,
                                         u8g2_font_helvR14_tf, u8g2_font_helvR18_tf, u8g2_font_helvR24_tf};
static const int LINE_HEIGHT[] = {11, 14, 16, 19, 24, 32};  // capitals plus descenders
constexpr int SIZES = 6;
static const uint8_t *F_TITLE = BOLD[4], *F_BOLD = BOLD[3], *F_REG = REGULAR[3], *F_SMALL = REGULAR[1];

constexpr int W = 320, H = 240, HEAD_H = 35, COLS_H = 22, X_LINE = 8, X_MIN_R = 312;

void setInverted(bool on) {
  tft.invertDisplay(on);
  if (!on) return;
  // the inverted panel variant (CYD with 2 USB ports) looks washed out until the gamma curve is re-selected
  tft.writecommand(0x26);  // GAMMASET
  tft.writedata(2);
  delay(120);
  tft.writecommand(0x26);
  tft.writedata(1);
}

void displayTheme(const Settings& s, bool dark) {
  const Theme& t = themeFor(s);
  const Palette& p = dark ? t.dark : t.light;
  const uint32_t luma = textOn(p.row1) ? 0 : 1;  // light background?
  ui = {rgb565(p.head), rgb565(p.headText), rgb565(p.row1), rgb565(p.row2), rgb565(luma ? p.cols : 0x2A2F34), rgb565(p.text), rgb565(p.muted),
        rgb565(luma ? 0xFFFFFF : 0x2A2F34)};
}

void displayBegin() {
  displayTheme(Settings{}, false);
  tft.init();
  tft.setRotation(UPSIDE_DOWN ? 3 : 1);
  tft.fillScreen(ui.bg);
  u8f.begin(tft);
  u8f.setFontMode(1);  // transparent background
  ledcSetup(0, 5000, 8);  // backlight PWM on TFT_BL
  ledcAttachPin(TFT_BL, 0);
  band.setColorDepth(16);
  band.createSprite(W, BAND_H);
}

void textAt(TFT_eSPI& g, int x, int y, const uint8_t* font, uint16_t fg, const char* s, bool right) {
  u8f.begin(g);
  u8f.setFont(font);
  u8f.setFontMode(1);  // setFont() resets to solid mode (black glyph boxes), so set it after
  u8f.setForegroundColor(fg);
  if (right) x -= u8f.getUTF8Width(s);
  u8f.setCursor(x, y);
  u8f.print(s);
}

static int widthOf(const uint8_t* font, const char* s) {
  u8f.setFont(font);
  return u8f.getUTF8Width(s);
}

// cut UTF-8 text until it fits maxW pixels; dots show that something is missing
static void fitText(const uint8_t* font, char* s, int maxW, bool dots = false) {
  const size_t size = strlen(s) + 1;
  u8f.setFont(font);
  if (u8f.getUTF8Width(s) <= maxW) return;
  const int room = maxW - (dots ? u8f.getUTF8Width("...") : 0);
  size_t n = strlen(s);
  do {
    if (!n) return;
    do n--; while (n > 0 && (static_cast<unsigned char>(s[n]) & 0xC0) == 0x80);
    while (n > 0 && (s[n - 1] == ' ' || s[n - 1] == ',')) n--;
    s[n] = 0;  // at least one byte shorter than before
  } while (u8f.getUTF8Width(s) > room || (dots && n + 4 > size));
  if (dots && n) strcat(s, "...");
}

// --- board: everything below draws in screen coordinates into the current band ---
static int bandY;
static bool outside(int y, int h) { return y + h <= bandY || y >= bandY + BAND_H; }
static void box(int x, int y, int w, int h, uint32_t c) {
  if (!outside(y, h)) band.fillRect(x, y - bandY, w, h, rgb565(c));
}
static void roundBox(int x, int y, int w, int h, int r, uint32_t c) {
  if (!outside(y, h)) band.fillRoundRect(x, y - bandY, w, h, r, rgb565(c));
}
static void write(int x, int y, const uint8_t* font, uint32_t c, const char* s, bool right = false) {
  if (!outside(y - 28, 38)) textAt(band, x, y - bandY, font, rgb565(c), s, right);
}
static int capital(const uint8_t* font) {
  u8f.setFont(font);
  return u8f.getFontAscent();
}

struct Metrics {
  int headH, colsH, rowY, rowH, size, minSize, badgeH, xDest, xMin;
};

int headerHeight(const Look& l) { return l.head ? HEAD_H : 0; }

static int badgeWidth(const char* line, const Metrics& m, bool badges) {
  const int w = widthOf(BOLD[m.size], line);
  return badges ? max(w + m.badgeH / 2 + 2, m.badgeH * 5 / 4) : w;
}

static int rightBlock(const BoardRow& r, const Metrics& m) {  // width of minutes, delay and "Los!"
  int w = widthOf(BOLD[r.flags & ROW_CANCELLED ? min(m.minSize, 3) : m.minSize], r.mins);
  if (r.flags & ROW_GO) w += 12 + widthOf(BOLD[1], "Los!") + 6;
  if (*r.mark) w += widthOf(REGULAR[1], r.mark) + 6;
  return w;
}

static Metrics measure(const Board& b, const Look& l) {
  Metrics m;
  m.headH = headerHeight(l);
  m.colsH = l.cols ? COLS_H : 0;
  m.rowY = m.headH + m.colsH;
  const int rows = min<int>(l.rows, MAX_ROWS);
  m.rowH = (H - m.rowY) / rows;
  m.size = l.text ? l.text - 1 : m.rowH >= 56 ? 5 : m.rowH >= 42 ? 4 : m.rowH >= 29 ? 3 : 2;
  while (m.size > 0 && LINE_HEIGHT[m.size] > m.rowH - 2) m.size--;
  m.minSize = l.text || m.size + 1 >= SIZES || LINE_HEIGHT[m.size + 1] > m.rowH - 8 ? m.size : m.size + 1;  // minutes a bit larger
  m.badgeH = min(capital(BOLD[m.size]) + 12, m.rowH - 4);
  int w = l.lineW;
  if (!w) {
    w = l.cols ? 36 : 24;
    for (int i = 0; i < b.n; i++) w = max(w, badgeWidth(b.rows[i].line, m, l.badges));
    w = min(w, 110);
  }
  m.xDest = X_LINE + w + 8;
  int right = l.minW;
  if (!right) {
    right = 28;
    for (int i = 0; i < b.n; i++) right = max(right, widthOf(BOLD[m.minSize], b.rows[i].mins));
  }
  m.xMin = X_MIN_R - right;
  return m;
}

static bool similar(uint32_t a, uint32_t b) {
  int d = 0;
  for (int sh = 0; sh < 24; sh += 8) d += abs(int(a >> sh & 255) - int(b >> sh & 255));
  return d < 60;
}

static void paintRow(const Board& b, const Settings& s, const Theme& t, const Palette& p, const Metrics& m, int i) {
  const int y = m.rowY + i * m.rowH, h = i == s.look.rows - 1 ? H - y : m.rowH;  // the last row takes the rounding rest
  if (outside(y, h)) return;
  const uint32_t bg = i % 2 ? p.row2 : p.row1;
  box(0, y, W, h, bg);
  if (i >= b.n) return;
  const BoardRow& r = b.rows[i];
  const bool missed = r.flags & ROW_MISSED, go = r.flags & ROW_GO, cancelled = r.flags & ROW_CANCELLED;
  const int mid = y + m.rowH / 2;
  auto base = [&](const uint8_t* font) { return mid + (capital(font) + 1) / 2; };

  if (r.stop < s.count && s.stops[r.stop].color) box(0, y, 5, h, s.stops[r.stop].color);

  // right block first, so the destination can stop before it
  const uint8_t* fMin = BOLD[cancelled ? min(m.minSize, 3) : m.minSize];
  const int minW = widthOf(fMin, r.mins);
  int left = X_MIN_R - minW;
  if (go) {
    const int ph = min(capital(fMin) + 12, m.rowH - 4);
    roundBox(left - 7, mid - ph / 2, minW + 13, ph, 5, p.go);
    write(X_MIN_R, base(fMin), fMin, 0xFFFFFF, r.mins, true);
    left -= 13;
    write(left, base(BOLD[1]), BOLD[1], p.go, "Los!", true);
    left -= widthOf(BOLD[1], "Los!");
  } else {
    write(X_MIN_R, base(fMin), fMin, cancelled ? p.late : missed || !(r.flags & ROW_LIVE) || b.status != BoardStatus::OK ? p.muted : p.text, r.mins, true);
  }
  if (*r.mark) {
    write(left - 6, base(REGULAR[1]), REGULAR[1], missed ? p.muted : p.late, r.mark, true);
    left -= 6 + widthOf(REGULAR[1], r.mark);
  }
  if (s.look.minW) left = min(left, m.xMin);

  char line[sizeof r.line];
  strcpy(line, r.line);
  const int room = m.xDest - 8 - X_LINE;
  const uint8_t* fLine = BOLD[m.size];
  if (s.look.badges) {
    uint32_t color = missed ? p.cols : lineColor(s, r.line), fg = missed ? p.muted : textOn(color);
    if (!t.lines && color == t.badge) fg = p.text;  // the LED design has no white
    const int bw = min(max(badgeWidth(line, m, true), s.look.lineW ? room : 0), room);
    const int radius = t.shape == Shape::RECT ? 2 : t.shape == Shape::ROUND ? 5 : m.badgeH / 2, by = mid - m.badgeH / 2;
    if (similar(color, bg)) {  // a white line on white needs an outline
      roundBox(X_LINE, by, bw, m.badgeH, radius, p.muted);
      roundBox(X_LINE + 1, by + 1, bw - 2, m.badgeH - 2, max(radius - 1, 1), color);
    } else {
      roundBox(X_LINE, by, bw, m.badgeH, radius, color);
    }
    int size = m.size;
    while (size > 0 && widthOf(BOLD[size], line) > bw - 4) size--;  // rather smaller than cut
    fLine = BOLD[size];
    fitText(fLine, line, bw - 2);
    write(X_LINE + (bw - widthOf(fLine, line)) / 2, base(fLine), fLine, fg, line);
  } else {
    fitText(fLine, line, room);
    write(X_LINE, base(fLine), fLine, missed ? p.muted : p.text, line);
  }

  char dest[sizeof r.dest];
  strcpy(dest, r.dest);
  const int destRoom = left - 10 - m.xDest;
  int size = m.size;
  for (int i = 0; i < 2 && size > 2 && widthOf(REGULAR[size], dest) > destRoom; i++) size--;  // rather smaller than cut
  fitText(REGULAR[size], dest, destRoom, true);
  write(m.xDest, base(REGULAR[size]), REGULAR[size], missed || cancelled ? p.muted : p.text, dest);
}

static void paintSnow(uint32_t color, int from, int to) {  // flakes only between title and clock: above a letter they look like accents
  static const uint8_t FLAKES[][3] = {{14, 5, 2}, {47, 24, 1}, {71, 9, 1}, {98, 3, 2}, {123, 27, 2}, {149, 7, 1}, {166, 19, 2}, {188, 4, 1},
                                      {203, 25, 1}, {219, 11, 2}, {236, 28, 1}, {250, 6, 2}};
  for (const auto& f : FLAKES) {
    const int x = f[0] * W / 256, y = f[1], r = f[2];
    if (x - r < from || x + r > to) continue;
    box(x - r, y, 2 * r + 1, 1, color);
    box(x, y - r, 1, 2 * r + 1, color);
    if (r > 1) box(x - 1, y - 1, 3, 3, color);
  }
  for (int x = 0; x < W; x += 16) roundBox(x - 4, 28 + (x / 16 * 7) % 4, 24, 14, 6, color);  // lies on the edge
}

static void paintHead(const Board& b, const Palette& p) {
  if (outside(0, HEAD_H)) return;
  box(0, 0, W, HEAD_H - 3, p.head);
  int room = 310 - widthOf(F_BOLD, b.clock) - 10;
  const char* note = b.status == BoardStatus::OFFLINE ? "offline" : b.status == BoardStatus::STALE ? "veraltet" : "";
  const int noteX = room;
  if (*note) room -= widthOf(F_SMALL, note) + 8;
  char title[sizeof b.title];
  strcpy(title, b.title);
  const uint8_t* font = widthOf(F_TITLE, title) <= room - 10 ? F_TITLE : F_BOLD;
  fitText(font, title, room - 10, true);
  if (b.festive) paintSnow(similar(p.head, 0xFFFFFF) ? 0xBFD9EE : 0xFFFFFF, 10 + widthOf(font, title) + 5, room);
  box(0, HEAD_H - 3, W, 3, p.stripe);
  write(10, 25, font, p.headText, title);
  if (*note) write(noteX, 23, F_SMALL, p.headText, note, true);
  write(310, 24, F_BOLD, p.headText, b.clock, true);
}

Layout boardLayout(const Board& b, const Settings& s) {
  const Metrics m = measure(b, s.look);
  return {m.rowY, m.rowH, m.xDest, m.xMin};
}

void paintBoard(const Board& b, const Settings& s, BandSink sink) {
  const Theme& t = themeFor(s);
  const Palette& p = b.dark ? t.dark : t.light;
  const Metrics m = measure(b, s.look);
  for (bandY = 0; bandY < H; bandY += BAND_H) {
    band.fillSprite(rgb565(p.row1));
    if (m.headH) paintHead(b, p);
    for (int i = 0; i < s.look.rows; i++) paintRow(b, s, t, p, m, i);
    if (m.colsH) {
      box(0, m.headH, W, m.colsH, p.cols);
      write(X_LINE, m.headH + 16, F_SMALL, p.colsText, "Linie");
      write(m.xDest, m.headH + 16, F_SMALL, p.colsText, "Ziel");
      write(X_MIN_R, m.headH + 16, F_SMALL, p.colsText, "Min", true);
    }
    if (!b.n) {
      const char* msg = b.status == BoardStatus::NO_DATA ? "Daten werden geladen ..." : "Keine Abfahrten";
      write(W / 2 - widthOf(F_REG, msg) / 2, (H + m.rowY) / 2 + 6, F_REG, p.muted, msg);
    }
    sink(band, bandY);
  }
  u8f.begin(tft);
}

void drawBoard(const Board& b, const Settings& s) {
  paintBoard(b, s, [](TFT_eSprite& g, int y) { g.pushSprite(0, y); });
}

// --- info screen ---
constexpr int BTN_Y = 198, BTN_H = 36;
constexpr int BR_Y = 152, BR_H = 38, BR_MINUS_X = 130, BR_PLUS_X = 262, BR_W = 50;

void setBacklight(int level) {
  static const uint8_t duty[BRIGHT_LEVELS + 1] = {0, 12, 40, 90, 160, 255};
  ledcWrite(0, duty[constrain(level, 0, BRIGHT_LEVELS)]);
}

void button(int x, int y, int w, int h, const char* label, bool primary) {
  tft.fillRoundRect(x, y, w, h, 8, primary ? ui.head : ui.panel);
  const int tw = widthOf(F_BOLD, label);
  textAt(tft, x + (w - tw) / 2, y + h / 2 + 7, F_BOLD, primary ? ui.headText : ui.text, label);
}

void drawBrightness(int level) {
  int x0 = BR_MINUS_X + BR_W + 8, w = BR_PLUS_X - 8 - x0, seg = w / BRIGHT_LEVELS;
  tft.fillRect(x0, BR_Y, w, BR_H, ui.bg);
  for (int i = 0; i < BRIGHT_LEVELS; i++)
    tft.fillRoundRect(x0 + i * seg + 1, BR_Y + 13, seg - 2, 12, 3, i < level ? ui.head : ui.panel);
}

static void screenHead(const char* title) {
  tft.fillScreen(ui.bg);
  tft.fillRect(0, 0, W, HEAD_H, ui.head);
  textAt(tft, 10, 26, F_TITLE, ui.headText, title);
}

static void drawQr(const char* text, int x, int y, int size) {  // always dark on white, or phones won't read it
  constexpr int VERSION = 4;
  static uint8_t code[qrcodegen_BUFFER_LEN_FOR_VERSION(VERSION)], tmp[qrcodegen_BUFFER_LEN_FOR_VERSION(VERSION)];
  if (!qrcodegen_encodeText(text, tmp, code, qrcodegen_Ecc_LOW, 1, VERSION, qrcodegen_Mask_AUTO, true)) return;
  const int n = qrcodegen_getSize(code), px = size / (n + 4), edge = (size - n * px) / 2;
  tft.fillRect(x, y, size, size, 0xFFFF);
  for (int r = 0; r < n; r++)
    for (int c = 0; c < n; c++)
      if (qrcodegen_getModule(code, c, r)) tft.fillRect(x + edge + c * px, y + edge + r * px, px, px, 0x0000);
}

void drawInfo(const char* ip, const char* host, const char* ssid, int level, bool hasPassword) {
  screenHead("Info");
  textAt(tft, 310, 24, F_SMALL, ui.headText, "Version " FW_VERSION, true);
  char url[48];
  snprintf(url, sizeof url, "http://%s/", ip);
  drawQr(url, 12, 42, 104);
  textAt(tft, 128, 58, F_SMALL, ui.muted, "Scannen oder eintippen:");
  char line[48];
  copyStr(line, ip, sizeof line);
  textAt(tft, 128, 82, widthOf(F_TITLE, line) <= 184 ? F_TITLE : F_BOLD, ui.text, line);
  snprintf(line, sizeof line, "%s.local", host);
  textAt(tft, 128, 102, F_SMALL, ui.text, line);
  textAt(tft, 128, 122, F_SMALL, ui.muted, "WLAN:");
  copyStr(line, ssid, 33);
  fitText(F_BOLD, line, 184);
  textAt(tft, 128, 141, F_BOLD, ui.text, line);
  textAt(tft, 16, BR_Y + 25, F_REG, ui.text, "Helligkeit");
  button(BR_MINUS_X, BR_Y, BR_W, BR_H, "-", false);
  button(BR_PLUS_X, BR_Y, BR_W, BR_H, "+", false);
  drawBrightness(level);
  if (hasPassword) {
    button(8, BTN_Y, 148, BTN_H, "WLAN ändern", false);
    button(164, BTN_Y, 148, BTN_H, "Passwort weg", false);
  } else {
    button(80, BTN_Y, 160, BTN_H, "WLAN ändern", false);
  }
}

InfoHit infoHit(int x, int y, bool hasPassword) {
  if (y >= BTN_Y - 4) {
    if (hasPassword) return x < 160 ? InfoHit::WIFI : InfoHit::PASSWORD;
    return x >= 80 && x < 240 ? InfoHit::WIFI : InfoHit::NONE;
  }
  if (y >= BR_Y - 6 && y < BR_Y + BR_H + 4) {  // a little slack: resistive touch is imprecise
    if (x >= BR_MINUS_X - 10 && x < BR_MINUS_X + BR_W + 6) return InfoHit::DIMMER;
    if (x >= BR_PLUS_X - 6) return InfoHit::BRIGHTER;
  }
  return InfoHit::NONE;
}

void drawMessage(const char* title, const char* text) {
  screenHead(title);
  textAt(tft, 16, 110, widthOf(F_REG, text) <= 296 ? F_REG : F_SMALL, ui.text, text);
}

void drawSetupHint(const char* title, const char* url) {
  screenHead(title);
  textAt(tft, 16, 60, F_REG, ui.text, "Scannen und einstellen:");
  drawQr(url, 96, 70, 128);
  textAt(tft, (W - widthOf(F_BOLD, url)) / 2, 224, F_BOLD, ui.text, url);
}

void drawUpdateProgress(int pct, const char* version) {
  if (pct == 0) {
    char t[40];
    snprintf(t, sizeof t, "Version %s wird geladen", version);
    drawMessage("Update", t);
    textAt(tft, 16, 200, F_SMALL, ui.muted, "Bitte nicht ausschalten.");
    tft.drawRoundRect(16, 130, 288, 24, 6, ui.muted);
  }
  tft.fillRoundRect(19, 133, max(282 * pct / 100, 8), 18, 4, ui.head);
}
