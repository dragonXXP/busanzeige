#include "display.h"
#include <cmath>
#include <cstring>
#include "dotfont.h"
#include "ota.h"  // FW_VERSION
#include "qrcodegen.h"
#include "scroll.h"
#include "themes.h"

TFT_eSPI tft;
U8g2_for_TFT_eSPI u8f;
UiColors ui;
static TFT_eSprite band(&tft);
static bool swapped = false;  // the buffer keeps the two bytes of a pixel the other way round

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
  const bool gray = accentOf(t) != t.light.head;  // a black or white title bar makes no buttons
  ui = {rgb565(gray ? t.badge : p.head), rgb565(!gray ? p.headText : textOn(t.badge)), rgb565(p.row1), rgb565(p.row2), rgb565(luma ? p.cols : 0x2A2F34), rgb565(p.text), rgb565(p.muted),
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
  band.drawPixel(0, 0, 0x00FF);
  swapped = *static_cast<const uint16_t*>(band.getPointer()) != 0x00FF;
}

void* workMemory() { return band.getPointer(); }

void textAt(TFT_eSPI& g, int x, int y, const uint8_t* font, uint16_t fg, const char* s, bool right) {
  u8f.begin(g);
  u8f.setFont(font);
  u8f.setFontMode(1);  // setFont() resets to solid mode (black glyph boxes), so set it after
  u8f.setForegroundColor(fg);
  if (right) x -= u8f.getUTF8Width(s);
  u8f.setCursor(x, y);
  u8f.print(s);
}

// What a text is written with: printed letters, or dots as on the LED boards
struct Face {
  const uint8_t* font;  // nullptr = dots
  uint8_t size;         // which of BOLD or REGULAR; with dots: pixels per dot
  bool bold, tall;
  Face(const uint8_t* f = nullptr) : font(f), size(0), bold(false), tall(false) {}
};
static Face printed(int size, bool bold) {
  Face f((bold ? BOLD : REGULAR)[size]);
  f.size = size, f.bold = bold;
  return f;
}
static Face dots(int size, bool bold = false, bool tall = false) {
  Face f;
  f.size = size, f.bold = bold, f.tall = tall;
  return f;
}
static Face smaller(Face f) {
  if (f.font) return printed(max(f.size - 1, 0), f.bold);
  if (f.bold) f.bold = false;
  else if (f.tall) f.tall = false;
  else f.size = max(f.size - 1, 1);
  return f;
}

static int widthOf(const Face& f, const char* s) {
  if (!f.font) return dotWidth(s, f.bold) * f.size;
  u8f.setFont(f.font);
  return u8f.getUTF8Width(s);
}

// cut UTF-8 text until it fits maxW pixels; dots show that something is missing
static void fitText(const Face& f, char* s, int maxW, bool more = false) {
  const size_t size = strlen(s) + 1;
  if (widthOf(f, s) <= maxW) return;
  const int room = maxW - (more ? widthOf(f, "...") : 0);
  size_t n = strlen(s);
  do {
    if (!n) return;
    do n--; while (n > 0 && (static_cast<unsigned char>(s[n]) & 0xC0) == 0x80);
    while (n > 0 && (s[n - 1] == ' ' || s[n - 1] == ',')) n--;
    s[n] = 0;  // at least one byte shorter than before
  } while (widthOf(f, s) > room || (more && n + 4 > size));
  if (more && n) strcat(s, "...");
}

// --- board: everything below draws in screen coordinates into the current band ---
static int bandY;
static uint32_t fadeTo;    // everything is mixed with this color ...
static int fade = 256;     // ... 256 = not at all, 0 = invisible
static int snowStep = 0;
static bool live = false;  // this goes to the screen, not to the web page
static Scroller scroller;
CarImage carImage;

static uint32_t mix(uint32_t c, uint32_t other, int k) {  // k = share of c, 0..256
  uint32_t out = 0;
  for (int sh = 0; sh < 24; sh += 8) out |= (((c >> sh & 255) * k + (other >> sh & 255) * (256 - k)) >> 8) << sh;
  return out;
}
static uint16_t ink(uint32_t c) { return rgb565(fade == 256 ? c : mix(c, fadeTo, fade)); }
static bool outside(int y, int h) { return y + h <= bandY || y >= bandY + BAND_H; }
static void box(int x, int y, int w, int h, uint32_t c) {
  if (!outside(y, h)) band.fillRect(x, y - bandY, w, h, ink(c));
}
static void roundBox(int x, int y, int w, int h, int r, uint32_t c) {
  if (!outside(y, h)) band.fillRoundRect(x, y - bandY, w, h, r, ink(c));
}
static int capital(const Face& f) {
  if (!f.font) return (f.tall ? DOT_CAP + 2 : DOT_CAP) * f.size;
  u8f.setFont(f.font);
  return u8f.getFontAscent();
}
struct Reach {
  int up, down;  // from the baseline: up to the dots of a capital Ä, down to the tail of a g
};
static Reach reach(const Face& f) {
  const int cap = capital(f);
  if (!f.font) return {cap, (DOT_ROWS - DOT_CAP) * f.size};
  return {cap * 4 / 3 + 1, cap / 3 + 1};
}
static bool hidden(int y, const Reach& r) { return outside(y - r.up, r.up + r.down); }
static uint16_t mix565(uint16_t a, uint16_t b, int k) {  // k = share of a, 0..32
  auto part = [&](int sh, int mask) { return (((a >> sh & mask) * k + (b >> sh & mask) * (32 - k)) >> 5) << sh; };
  return part(11, 31) | part(5, 63) | part(0, 31);
}

static uint16_t* bandRow(int y) { return static_cast<uint16_t*>(band.getPointer()) + (y - bandY) * W; }
static uint16_t stored(uint16_t c) { return swapped ? uint16_t(c >> 8 | c << 8) : c; }
static int clipL = 0, clipR = W;  // dots only between these
static void writeDots(int x, int y, const Face& f, uint16_t c, const char* s) {
  static const uint8_t TALL[] = {0, 1, 1, 2, 3, 4, 5, 5, 6, 7, 8};  // two rows twice
  const int size = f.size, top = y - capital(f), rows = f.tall ? DOT_ROWS + 2 : DOT_ROWS;
  const uint16_t lit = stored(c);
  while (const uint32_t letter = nextLetter(s)) {
    const DotGlyph g = dotGlyph(letter, f.bold);
    for (int row = 0; row < rows && x < clipR && x + g.width * size > clipL; row++) {
      const int bits = g.rows[f.tall ? TALL[row] : row];
      for (int j = 0; bits && j < size; j++) {
        const int at = top + row * size + j;
        if (at < bandY || at >= bandY + BAND_H) continue;
        uint16_t* line = bandRow(at);
        for (int col = 0; col < g.width; col++) {
          if (!(bits >> (g.width - 1 - col) & 1)) continue;
          for (int i = 0; i < size; i++) {
            const int px = x + col * size + i;
            if (px < clipL || px >= clipR) continue;
            const bool corner = size == 2 ? i && j : size == 3 && i != 1 && j != 1;  // they are round
            line[px] = corner ? stored(mix565(c, stored(line[px]), 14)) : lit;
          }
        }
      }
    }
    x += (g.width + 1) * size;
  }
}
static void unlit(int x, int y, int w, int h, uint32_t c, int size) {  // the LEDs that are off
  if (!live || size < 2) return;  // the web page draws them itself, that makes the picture easier to send
  const uint16_t dot = stored(rgb565(c));
  for (int row = max(y, y + (bandY - y + size - 1) / size * size); row < min(y + h, bandY + BAND_H); row += size) {
    uint16_t* line = bandRow(row);
    for (int px = (max(x, 0) + size - 1) / size * size; px < min(x + w, W); px += size) line[px] = dot;
  }
}

static void write(int x, int y, const Face& f, uint32_t c, const char* s, bool right = false) {
  if (hidden(y, reach(f))) return;
  if (f.font) textAt(band, x, y - bandY, f.font, ink(c), s, right);
  else writeDots(right ? x - widthOf(f, s) : x, y, f, ink(c), s);
}
// Text in its full size. What doesn't fit goes on beyond a soft edge and comes into view bit by bit.
static void writeLong(uint32_t key, int x, int room, int y, const Face& font, uint32_t c, const char* s, uint32_t bg, uint32_t bg2) {
  constexpr int SOFT = 10;
  if (!font.font) room -= room % font.size;
  const int width = widthOf(font, s);
  const bool fits = width <= room + 4;  // there is a little air before the next column
  const int shift = live ? scroller.at(key, fits ? 0 : width, room) : 0;
  if (fits) return write(x, y, font, c, s);
  const Reach r = reach(font);
  if (room < 2 * SOFT || hidden(y, r)) return;
  if (!font.font) {  // LEDs know no soft edge
    clipL = x, clipR = x + room;
    write(x - shift, y, font, c, s);
    clipL = 0, clipR = W;
    return;
  }
  band.setViewport(x, 0, room, BAND_H, false);
  write(x - shift, y, font, c, s);
  band.resetViewport();
  const uint16_t back = rgb565(bg), back2 = rgb565(bg2);
  for (int row = max(y - r.up - bandY, 0); row < min(y + r.down - bandY, BAND_H); row++)
    for (int i = 0; i < SOFT; i++)
      for (int side = 0; side < 2; side++) {
        if (side ? shift >= width - room : !shift) continue;
        const int at = side ? x + room - 1 - i : x + i;
        const uint16_t was = band.readPixel(at, row);
        if (was != back && was != back2) band.drawPixel(at, row, mix565(was, back, 32 * (i + 1) / (SOFT + 1)));
      }
}

struct Metrics {
  int headH, colsH, rowY, rowH, badgeH, xLine, xDest, xMin;
  int logoH;  // see Shape::LOGO
  int dot;  // pixels per LED, 0 = printed letters
  int gap;  // between line and destination
  Face line, dest, min, unit, word, small;  // word = "fällt aus", small = "+3"
};
static Metrics onScreen;

int headerHeight(const Look& l) { return l.head ? HEAD_H : 0; }

constexpr int LOGO_GAP = 5;
static int numberWidth(const BoardRow& r, const Settings& s, const Theme& t, const Metrics& m) {  // with everything around it
  const int w = widthOf(m.line, r.line);
  if (hasLogo(s, r.line, r.kind)) return m.logoH + LOGO_GAP + w;
  if (!hasBadge(s, r.line)) return w;
  return max(w + (t.shape == Shape::SYMBOL ? m.badgeH * 3 / 4 : m.badgeH / 2) + 2, m.badgeH * 5 / 4);
}

static Face headingFace(const Theme& t) { return t.traits & DOT_HEAD ? dots(2) : Face(t.traits & BOLD_HEADS ? BOLD[1] : REGULAR[1]); }

struct When {  // "in 8 min", without the "in" where room is short
  char text[24];
  const char* unit;  // if it is written smaller
};
static When whenOf(const BoardRow& r, const Theme& t, const Metrics& m) {
  When w = {"", ""};
  if (!strcmp(r.mins, "jetzt")) {
    copyStr(w.text, t.when[2], sizeof w.text);
  } else if (r.flags & ROW_CANCELLED || strchr(r.mins, ':')) {
    copyStr(w.text, r.mins, sizeof w.text);
  } else {
    const bool apart = t.traits & SMALL_UNIT;
    snprintf(w.text, sizeof w.text, "%s%s%s", r.flags & ROW_GO || m.dot > 2 ? "" : t.when[0], r.mins, apart ? "" : t.when[1]);
    if (apart) w.unit = t.when[1];
  }
  return w;
}
static const Face& whenFace(const BoardRow& r, const Metrics& m) { return r.flags & ROW_CANCELLED ? m.word : m.min; }
static int unitWidth(const When& w, const Metrics& m) { return *w.unit ? widthOf(m.unit, w.unit) + m.dot : 0; }
static int whenWidth(const BoardRow& r, const Theme& t, const Metrics& m) {
  const When w = whenOf(r, t, m);
  return widthOf(whenFace(r, m), w.text) + unitWidth(w, m);
}

static void chooseFaces(Metrics& m, const Look& l, const Theme& t) {
  const bool strong = t.weight != Weight::LIGHT, heavy = t.weight == Weight::HEAVY;
  if (t.letters == Letters::PRINT) {
    int size = l.text ? l.text - 1 : m.rowH >= 56 ? 5 : m.rowH >= 42 ? 4 : m.rowH >= 29 ? 3 : 2;
    while (size > 0 && LINE_HEIGHT[size] > m.rowH - 2) size--;
    const bool words = strlen(t.when[1]) > 1;  // "4 min" is as large as the rest, a lone number may be a bit larger
    const int large = words || l.text || size + 1 >= SIZES || LINE_HEIGHT[size + 1] > m.rowH - 8 ? size : size + 1;
    m.dot = 0, m.gap = t.traits & LARGE_NUMBERS ? 12 : 8, m.line = printed(t.traits & LARGE_NUMBERS ? large : size, strong), m.dest = printed(size, heavy), m.min = m.unit = printed(large, words ? heavy : strong);
    m.word = printed(min(large, 3), strong), m.small = REGULAR[1];
    m.badgeH = min(capital(m.line) + 12, m.rowH - 4);
    m.logoH = min(capital(m.line) * 3 / 2, m.rowH - 4) | 1;
    return;
  }
  static const uint8_t DOT[] = {0, 1, 2, 2, 2, 3, 3};
  int size = l.text ? DOT[min<int>(l.text, 6)] : m.rowH >= 58 ? 3 : 2;  // with 2 the screen has 160 LEDs in a row, about as many as a real board
  const bool tall = t.letters == Letters::TALL_DOTS || l.text == 4 || l.text == 6;
  while (size > 1 && (tall ? DOT_ROWS + 2 : DOT_ROWS) * size > m.rowH) size--;
  m.rowH -= m.rowH % size;  // every row begins with a whole LED
  m.dot = size, m.gap = t.traits & LINE_RIGHT ? 4 * size : 6 * size, m.line = m.min = dots(size, strong, tall), m.dest = dots(size, heavy, tall);
  m.unit = m.word = dots(size, false, tall), m.small = dots(min(size, 2));
  m.badgeH = min(capital(m.line) + 8, m.rowH - 4);
}

static Metrics measure(const Board& b, const Settings& s) {
  const Look& l = s.look;
  const Theme& t = themeFor(s);
  Metrics m;
  m.headH = headerHeight(l);
  m.colsH = l.cols && t.heads[0] ? COLS_H : 0;
  m.rowY = m.headH + m.colsH;
  m.rowH = (H - m.rowY) / min<int>(l.rows, MAX_ROWS);
  chooseFaces(m, l, t);
  auto whole = [&](int x) { return m.dot ? (x + m.dot - 1) / m.dot * m.dot : x; };
  m.xLine = whole(X_LINE);
  int w = l.lineW;
  if (!w) {
    w = m.colsH ? max(widthOf(headingFace(t), t.heads[0]) + 4, 36) : 24;
    for (int i = 0; i < b.n; i++) w = max(w, numberWidth(b.rows[i], s, t, m));
    w = min(w, 110);
  }
  m.xDest = whole(m.xLine + w + m.gap);
  int right = l.minW;
  if (!right) {
    right = 28;
    for (int i = 0; i < b.n; i++) right = max(right, whenWidth(b.rows[i], t, m));
  }
  m.xMin = X_MIN_R - right;
  return m;
}
// Where the letters stand, from the top of the row. With dots they keep to the grid.
static int baseline(const Metrics& m, const Face& f) {
  const int y = m.rowH / 2 + (capital(f) + 1) / 2;
  return m.dot ? y - y % m.dot : y;
}

static bool similar(uint32_t a, uint32_t b) {
  int d = 0;
  for (int sh = 0; sh < 24; sh += 8) d += abs(int(a >> sh & 255) - int(b >> sh & 255));
  return d < 60;
}

static uint32_t stripeColor(const Theme& t, const Palette& p, int i) { return i % 2 && t.letters == Letters::PRINT && !(t.traits & RULES) ? p.row2 : p.row1; }
static void paintStripe(const Settings& s, const Theme& t, const Palette& p, const Metrics& m, int i, int x = 0, int w = W, int from = 0, int to = H) {  // an empty row, or only these lines of it
  const int y = m.rowY + i * m.rowH, h = i == s.look.rows - 1 ? H - y : m.rowH;  // the last row takes the rounding rest
  auto part = [&](int x, int y, int w, int h, uint32_t c) {
    const int top = max(y, from), end = min(y + h, to);
    if (w > 0 && end > top) box(x, top, w, end - top, c);
  };
  if (t.traits & GAPS) {
    const int l = max(x, 5), r = min(x + w, W - 5);
    part(x, y, w, h, p.row2);
    part(l, y + 2, r - l, m.rowH - 3, p.row1);
    return;
  }
  part(x, y, w, h, stripeColor(t, p, i));
  if (t.traits & RULES && i < s.look.rows - 1) part(x, y + h - 1, w, 1, p.row2);
  if (!m.dot) return;
  const int top = max(y, y + (from - y + m.dot - 1) / m.dot * m.dot);
  unlit(x, top, w, min(y + h, to) - top, p.row2, m.dot);
}

static void paintDest(const BoardRow& r, const Settings& s, const Palette& p, const Metrics& m, int y, int room, uint32_t bg) {
  const uint32_t c = r.flags & (ROW_MISSED | ROW_CANCELLED) ? p.muted : p.text;
  if (s.look.scroll) return writeLong(r.key, m.xDest, room, y + baseline(m, m.dest), m.dest, c, r.dest, bg, bg == p.row1 ? p.row2 : p.row1);
  char dest[sizeof r.dest];
  strcpy(dest, r.dest);
  Face f = m.dest;
  for (int i = 0; i < 2 && widthOf(f, dest) > room; i++) {  // rather smaller than cut
    const Face next = smaller(f);
    if (next.size < 2) break;
    f = next;
  }
  fitText(f, dest, room, true);
  write(m.xDest, y + baseline(m, f), f, c, dest);
}

static void paintDisc(int cx, int cy, float radius, uint32_t c, uint32_t back) {  // with a soft edge
  const int n = int(radius + 1);
  for (int dy = -n; dy <= n; dy++) {
    if (outside(cy + dy, 1)) continue;
    int full = -1;
    for (int dx = 0; dx <= n; dx++) {
      const float in = radius + 0.5f - sqrtf(dx * dx + dy * dy);
      if (in >= 1) {
        full = dx;
      } else if (in > 0) {
        const uint32_t edge = mix(c, back, int(in * 256));
        box(cx - dx, cy + dy, 1, 1, edge), box(cx + dx, cy + dy, 1, 1, edge);
      }
    }
    if (full >= 0) box(cx - full, cy + dy, 2 * full + 1, 1, c);
  }
}
static void paintHexagon(int x, int y, int w, int h, uint32_t c) {  // with a tip on the left and one on the right
  for (int i = 0; i < h; i++) {
    const int in = abs(2 * i - (h - 1)) * 2 / 5;
    box(x + in, y + i, w - 2 * in, 1, c);
  }
}
static void paintSymbol(Kind kind, int x, int y, int w, int h, uint32_t c) {  // Hamburg
  if (kind == Kind::SBAHN) roundBox(x, y, w, h, h / 2, c);
  else if (kind == Kind::METRO || kind == Kind::TRAIN || kind == Kind::FAST || kind == Kind::FERRY || kind == Kind::TRAM) box(x, y, w, h, c);
  else paintHexagon(x, y, w, h, c);
}
// The little sign of Berlin in front of a line number: buses a purple disc, trams a red square
static void paintLogo(bool tram, int x, int y, int size, uint32_t back, bool pale, const Palette& p) {
  const uint32_t c = pale ? p.muted : tram ? 0xBE1414 : 0x95276E, fg = pale ? back : 0xFFFFFF;
  if (tram) roundBox(x, y, size, size, 3, c);
  else paintDisc(x + size / 2, y + size / 2, size / 2, c, back);
  const char* word = tram ? "Tram" : "BUS";
  const int room = size - (tram ? 2 : 4), w = widthOf(BOLD[0], word);
  if (w <= room) return write(x + (size - w + 1) / 2, y + (size + capital(BOLD[0])) / 2, BOLD[0], fg, word);
  // too small for a font: three dots wide, five high
  static const char* const B[] = {"##. #.# .##", "#.# #.# #..", "##. #.# .#.", "#.# #.# ..#", "##. .#. ##."};
  static const char* const T[] = {"### ##. .#. #...#", ".#. #.# #.# ##.##", ".#. ##. ### #.#.#", ".#. #.# #.# #...#", ".#. #.# #.# #...#"};
  const char* const* rows = tram ? T : B;
  const int width = strlen(rows[0]);
  if (width + 2 > size) return;
  for (int r = 0; r < 5; r++)
    for (int i = 0; i < width; i++)
      if (rows[r][i] == '#') box(x + (size - width) / 2 + i, y + (size - 5) / 2 + r, 1, 1, fg);
}

static void paintNumber(const BoardRow& r, const Settings& s, const Theme& t, const Palette& p, const Metrics& m, int y, uint32_t bg) {
  char line[sizeof r.line];
  strcpy(line, r.line);
  const bool missed = r.flags & ROW_MISSED;
  const int room = m.xDest - m.gap - m.xLine;
  Face f = m.line;
  auto shrink = [&](int width) {  // rather smaller than cut: "10" would be another line than "100"
    for (int i = 0; i < SIZES && widthOf(f, line) > width; i++) f = smaller(f);
    fitText(f, line, width + 2);
  };
  const bool logo = hasLogo(s, r.line, r.kind);
  if (!hasBadge(s, r.line) || logo) {
    int x = m.xLine;
    if (logo && m.logoH + LOGO_GAP + widthOf(m.line, line) <= room) {  // in a narrow column the number matters more
      paintLogo(r.kind == Kind::TRAM, x, y + (m.rowH - m.logoH) / 2, m.logoH, bg, missed, p);
      x += m.logoH + LOGO_GAP;
    }
    shrink(room - (x - m.xLine));
    const bool right = t.traits & LINE_RIGHT;
    return write(right ? m.xDest - m.gap : x, y + baseline(m, f), f, missed ? p.muted : p.text, line, right);
  }
  const bool own = ownBadge(s, r.line), inverse = t.traits & INVERSE && !own, tall = t.traits & INVERSE && t.traits & LINE_RIGHT, symbol = t.shape == Shape::SYMBOL;
  const uint32_t color = inverse ? missed ? p.muted : p.text : missed ? p.cols : lineColor(s, r.line), fg = inverse ? bg : missed ? p.muted : textOn(color);
  const int bh = tall ? m.rowH - 2 : m.badgeH, by = y + (m.rowH - bh) / 2;
  const int bw = min(max(numberWidth(r, s, t, m), s.look.lineW || tall || symbol ? room : 0), room);
  const Kind kind = kindByName(r.kind, r.line);
  const bool round = t.shape == Shape::ROUND || (t.shape == Shape::MIXED && *line == 'S');
  const int radius = t.shape == Shape::PILL || (t.shape == Shape::LOGO && kind == Kind::SBAHN) ? bh / 2 : tall ? 0 : round ? 5 : 2;
  auto field = [&](int in, uint32_t c) {
    if (symbol) paintSymbol(kind, m.xLine + in, by + in, bw - 2 * in, bh - 2 * in, c);
    else roundBox(m.xLine + in, by + in, bw - 2 * in, bh - 2 * in, max(radius - in, in), c);
  };
  if (similar(color, bg)) field(0, p.muted), field(1, color);  // a white line on white needs an outline
  else field(0, color);
  shrink(bw - (symbol && kind != Kind::METRO ? bh / 2 : 4));
  const int w = widthOf(f, line);
  write(tall ? m.xLine + bw - w - 3 : m.xLine + (bw - w) / 2, y + baseline(m, f), f, fg, line);
}

// was + e: the minutes roll from the old text to the new one, e = 0..1
static void paintRow(const Board& b, const BoardRow& r, const Settings& s, const Theme& t, const Palette& p, const Metrics& m, int y,
                     const BoardRow* was = nullptr, float e = 1) {
  const int h = m.rowH;
  if (outside(y, h)) return;
  const uint32_t bg = stripeColor(t, p, max((y + h / 2 - m.rowY) / h, 0));
  const int solid = fade;
  const bool roll = was && strcmp(was->mins, r.mins);
  auto dim = [&](float k) { fade = int(solid * k), fadeTo = bg; };
  const bool missed = r.flags & ROW_MISSED, go = r.flags & ROW_GO, cancelled = r.flags & ROW_CANCELLED;
  auto base = [&](const Face& f) { return y + baseline(m, f); };
  auto writeWhen = [&](const BoardRow& q, int dy, uint32_t c) {
    const When w = whenOf(q, t, m);
    const Face& f = whenFace(q, m);
    if (*w.unit) write(X_MIN_R, base(f) + dy, m.unit, c, w.unit, true);
    write(X_MIN_R - unitWidth(w, m), base(f) + dy, f, c, w.text, true);
  };

  if (r.stop < s.count && s.stops[r.stop].color) box(0, y, 5, h, s.stops[r.stop].color);

  // right block first, so the destination can stop before it
  const Face goFace = m.dot ? m.small : Face(BOLD[1]);
  const int minW = whenWidth(r, t, m), goW = widthOf(goFace, "Los!");
  auto edge = [&](const BoardRow& q) { return X_MIN_R - whenWidth(q, t, m) - (q.flags & ROW_GO ? 13 + goW : 0); };
  const int air = m.dot ? 12 : 6;  // between "+3" and the minutes
  auto markW = [&](const BoardRow& q) { return *q.mark ? air + widthOf(m.small, q.mark) : 0; };
  // what is old fades in the first half, what is new comes in the second; things make room before and close up afterwards
  const float out = max(1 - 2 * e, 0.f), in = max(2 * e - 1, 0.f);
  auto between = [&](int a, int b) { return a + int((b - a) * (b < a ? 1 - out : in)); };
  const int up = roll ? int((1 - e) * (h / 4)) : 0;  // the new number comes from below
  const bool goes = go && was && !(was->flags & ROW_GO);
  if (goes || (roll && !go)) {
    dim(out);
    if (fade) writeWhen(*was, -int(e * (h / 4)), p.text);
  }
  if (go) {
    const int cap = capital(m.min), ph = min(cap + (m.dot ? 8 : 12), h - 4);
    if (goes) dim(in);
    if (fade) {
      roundBox(X_MIN_R - minW - 7, base(m.min) - (cap + ph) / 2, minW + 13, ph, m.dot ? 3 : 5, p.go);
      writeWhen(r, 0, m.dot ? p.row1 : 0xFFFFFF);
      write(X_MIN_R - minW - 13, base(goFace), goFace, p.go, "Los!", true);
    }
  } else {
    if (roll) dim(in);
    if (fade) writeWhen(r, up, cancelled ? p.late : missed || !(r.flags & ROW_LIVE) || b.status != BoardStatus::OK ? p.muted : p.text);
  }
  fade = solid;
  const bool other = was && strcmp(was->mark, r.mark), slides = roll || other || (was && was->flags != r.flags);
  int left = slides ? between(edge(*was), edge(r)) : edge(r);
  const char* mark = r.mark;
  if (other) {
    dim(max(out, in));
    if (e < 0.5f) mark = was->mark;
  }
  if (*mark && fade) write(left - air, base(m.small), m.small, missed ? p.muted : p.late, mark, true);
  fade = solid;
  left -= slides ? between(markW(*was), markW(r)) : markW(r);
  if (s.look.minW) left = min(left, m.xMin);

  paintNumber(r, s, t, p, m, y, bg);
  paintDest(r, s, p, m, y, left - 10 - m.xDest, bg);
}

// Flakes only between title and clock: above a letter they look like accents. much = 0..1, while it begins or ends.
static void paintSnow(uint32_t color, int from, int to, float much) {
  static const uint8_t FLAKES[][3] = {{14, 5, 2}, {47, 24, 1}, {71, 9, 1}, {98, 3, 2}, {123, 27, 2}, {149, 7, 1}, {166, 19, 2}, {188, 4, 1},
                                      {203, 25, 1}, {219, 11, 2}, {236, 28, 1}, {250, 6, 2}};
  for (const auto& f : FLAKES) {
    const int r = f[2], x = f[0] * W / 256, y = 2 + (f[1] - 2 + (live ? snowStep : 0) * r / 2) % 28;  // the large ones fall faster
    if (x - r < from || x + r > to) continue;
    box(x - r, y, 2 * r + 1, 1, color);
    box(x, y - r, 1, 2 * r + 1, color);
    if (r > 1) box(x - 1, y - 1, 3, 3, color);
  }
  fade = 256;
  // It lies on the lower edge and stays inside the title bar: the rows below belong to the vehicles and to whatever else moves there.
  static const uint8_t ROUND[] = {4, 2, 1, 1};
  auto top = [](int x) {
    int y = HEAD_H;
    for (int i = max((x - 20) / 16, 0); i <= (x + 4) / 16; i++) {  // the heaps overlap
      const int in = min(x - (i * 16 - 4), i * 16 + 19 - x);
      if (in >= 0) y = min(y, 28 + i * 7 % 4 + (in < 4 ? ROUND[in] : 0));
    }
    return y;
  };
  const int sunk = int((1 - much) * 7);
  for (int x = 0, run; x < W; x += run) {
    const int y = top(x);
    for (run = 1; x + run < W && top(x + run) == y;) run++;
    if (y + sunk < HEAD_H) box(x, y + sunk, run, HEAD_H - y - sunk, color);
  }
}

// The H of a stop. Not from the font: its letters have margins of different widths, so the H would sit askew.
static void paintStopSign(int cx, int cy, uint32_t sign, uint32_t back) {
  paintDisc(cx, cy, 11.5f, sign, back);
  box(cx - 5, cy - 6, 3, 13, back), box(cx + 3, cy - 6, 3, 13, back), box(cx - 2, cy - 1, 5, 3, back);
}
// What stops here, for the symbol in front of the name: a U-Bahn station has buses, too
static Kind mainKind(const Board& b) {
  Kind out = Kind::BUS;
  for (int i = 0; i < b.n; i++) {
    const Kind k = kindByName(b.rows[i].kind, b.rows[i].line);
    if (k == Kind::METRO || (k == Kind::SBAHN && out == Kind::BUS)) out = k;
  }
  return out;
}

static void paintHead(const Board& b, const Look& l, const Theme& t, const Palette& p, const Board* was = nullptr, float e = 1) {
  if (outside(0, HEAD_H)) return;
  const bool dotted = t.traits & DOT_HEAD, thin = t.traits & THIN_TITLE;
  box(0, 0, W, HEAD_H, p.head);
  if (dotted) unlit(0, 0, W, HEAD_H, p.row2, 2);
  const Face clockFace = dotted || t.traits & DOT_CLOCK ? dots(2, t.traits & BOLD_CLOCK) : Face(t.traits & LIGHT_CLOCK ? F_REG : F_BOLD);
  const uint32_t clockColor = clockFace.font ? p.headText : p.text;
  int room = 310 - widthOf(clockFace, b.clock) - 10, x = 10;
  const char* note = b.status == BoardStatus::OFFLINE ? "offline" : b.status == BoardStatus::STALE ? "veraltet" : "";
  const int noteX = room;
  if (*note) room -= widthOf(F_SMALL, note) + 8;
  if (t.traits & H_SIGN) {
    paintStopSign(20, 16, p.headText, p.head);
    x = 40;
  }
  if (t.traits & SYMBOL_HEAD) {
    const Kind kind = mainKind(b);
    const char* word = kind == Kind::METRO ? "U" : kind == Kind::SBAHN ? "S" : "BUS";
    paintSymbol(kind, 8, 6, 44, 21, kind == Kind::METRO ? 0x0072BC : kind == Kind::SBAHN ? 0x4DA553 : t.badge);
    write(30 - widthOf(BOLD[3], word) / 2, 16 + capital(BOLD[3]) / 2 + 1, BOLD[3], 0xFFFFFF, word);
    x = 60;
  }
  char title[sizeof b.title];
  strcpy(title, b.title);
  const Face large = dotted ? dots(2, true) : Face(thin ? REGULAR[4] : F_TITLE), small = dotted ? dots(2) : Face(thin ? F_REG : F_BOLD);
  const Face& font = l.scroll || widthOf(large, title) <= room - x ? large : small;
  if (!l.scroll) fitText(font, title, room - x, true);
  const float snow = was && was->festive != b.festive ? (b.festive ? e : 1 - e) : b.festive;
  fadeTo = p.head, fade = int(snow * 256);
  if (fade) paintSnow(similar(p.head, 0xFFFFFF) ? 0xBFD9EE : 0xFFFFFF, x + widthOf(font, title) + 5, room, snow);
  fade = 256;
  if (p.stripe != p.head && !(t.traits & STRIPE_TOP)) box(0, HEAD_H - 3, W, 3, p.stripe);
  const int base = font.font ? 25 : 24;
  if (was && strcmp(was->title, b.title)) fade = int(e * 256);
  if (l.scroll) writeLong(hashText(b.title), x, room - x, base, font, p.headText, title, p.head, p.head);
  else write(x, base, font, p.headText, title);
  fade = 256;
  if (t.traits & STRIPE_TOP) box(0, 0, W, 4, p.stripe);
  if (*note) write(noteX, 23, F_SMALL, p.headText, note, true);
  const bool roll = was && strcmp(was->clock, b.clock);
  if (roll) {
    fade = int(max(1 - 2 * e, 0.f) * 256);
    if (fade) write(310, 24 - int(e * 7), clockFace, clockColor, was->clock, true);
    fade = int(max(2 * e - 1, 0.f) * 256);
  }
  if (fade) write(310, 24 + (roll ? int((1 - e) * 7) : 0), clockFace, clockColor, b.clock, true);
  fade = 256;
}

Layout boardLayout(const Board& b, const Settings& s) {
  const Theme& t = themeFor(s);
  const Metrics m = measure(b, s);
  return {m.rowY, m.rowH, m.xDest, m.xMin, m.dot, bool(t.traits & DOT_HEAD), (b.dark ? t.dark : t.light).row2};
}

static void paintFrame(const Theme& t, const Palette& p, const Metrics& m) {  // column headings
  if (!m.colsH) return;
  const Face f = headingFace(t);
  const int y = m.headH + (f.font ? 16 : 18), at[] = {m.xLine, m.xDest, X_MIN_R - widthOf(f, t.heads[2])};
  box(0, m.headH, W, m.colsH, p.cols);
  if (!f.font) unlit(0, m.headH, W, m.colsH, p.row2, 2);
  for (int i = 0; i < 3; i++) {
    write(at[i], y, f, p.colsText, t.heads[i]);
    if (t.traits & TICKS) box(at[i] - 5, m.headH + 4, 1, m.colsH - 6, p.colsText);
  }
}

static void paintEmpty(const Board& b, const Palette& p, const Metrics& m) {
  const char* msg = b.status == BoardStatus::NO_DATA ? "Daten werden geladen ..." : "Keine Abfahrten";
  const Face f = m.dot ? dots(2) : Face(F_REG);
  write(W / 2 - widthOf(f, msg) / 2 / 2 * 2, (H + m.rowY) / 2 + 6, f, p.muted, msg);
}

// Rows glide over the stripes, which stay where they are.
static void paintMoving(const Board& b, const Settings& s, const Theme& t, const Palette& p, const Metrics& m, const Motion& mo) {
  const Board& a = mo.from;
  auto rowY = [&](int i) { return m.rowY + i * m.rowH; };
  auto colorAt = [&](int y) { return stripeColor(t, p, max((y + m.rowH / 2 - m.rowY) / m.rowH, 0)); };
  auto before = [&](const BoardRow& r) {
    const int k = rowOf(a, r.key);
    return k == mo.taken ? -1 : k;
  };
  int gone = 0, come = 0, last = -1;  // rows that left at the top, that come in there; the last one that stays
  while (gone < a.n && (gone == mo.taken || rowOf(b, a.rows[gone].key) < 0)) gone++;
  const int rise = gone + (mo.taken >= gone);  // new rows follow from below
  while (come < b.n && before(b.rows[come]) < 0) come++;
  for (int i = 0; i < b.n; i++)
    if (before(b.rows[i]) >= 0) last = i;
  for (int k = 0; k < a.n; k++) {
    if (k == mo.taken || rowOf(b, a.rows[k].key) >= 0) continue;
    int y = rowY(k);
    if (mo.back) y += int(come * m.rowH * mo.t);
    else if (k < gone) y -= int(gone * m.rowH * mo.t);
    fade = int(256 * max(1 - 1.6f * mo.t, 0.f)), fadeTo = colorAt(y);
    if (fade) paintRow(a, a.rows[k], s, t, p, m, y);
  }
  for (int i = 0; i < b.n; i++) {
    const int k = before(b.rows[i]);
    int y = rowY(i);
    fade = 256;
    if (k >= 0) {
      y += int((k - i) * m.rowH * (1 - mo.t));
    } else {
      if (mo.back) y -= int(come * m.rowH * (1 - mo.t));
      else if (i > last) y += int(rise * m.rowH * (1 - mo.t));
      fade = int(256 * mo.t), fadeTo = colorAt(y);
    }
    if (fade) paintRow(b, b.rows[i], s, t, p, m, y, k >= 0 ? &a.rows[k] : nullptr, mo.t);
  }
  fade = 256;
}

static void (*over)() = nullptr;
static void paint(const Board& b, const Settings& s, BandSink sink, const Motion* mo, int from, int to) {
  const Theme& t = themeFor(s);
  const Palette& p = b.dark ? t.dark : t.light;
  Metrics m = measure(b, s);
  if (mo) {  // the columns move along
    const Metrics old = measure(mo->from, s);
    m.xDest = old.xDest + int((m.xDest - old.xDest) * mo->t);
    m.xMin = old.xMin + int((m.xMin - old.xMin) * mo->t);
  }
  if (live) onScreen = m;
  for (bandY = from; bandY < to; bandY += BAND_H) {
    for (int i = 0; i < s.look.rows; i++) paintStripe(s, t, p, m, i);  // stripes, headings and header cover everything
    if (mo) paintMoving(b, s, t, p, m, *mo);
    else
      for (int i = 0; i < b.n; i++) paintRow(b, b.rows[i], s, t, p, m, m.rowY + i * m.rowH);
    if (!b.n) paintEmpty(b, p, m);
    if (m.headH) paintHead(b, s.look, t, p, mo ? &mo->from : nullptr, mo ? mo->t : 1);
    paintFrame(t, p, m);
    if (over) over();
    sink(band, bandY, min(BAND_H, to - bandY));
  }
  u8f.begin(tft);
}

// Sending takes most of the time of a picture. So the screen is divided into cells, each with a number that stands for its content, and only
// those that differ from the last picture are sent.
constexpr int CELL_W = 32, CELL_H = 8;
static uint32_t cells[H / CELL_H][W / CELL_W];  // 0 = unknown
uint32_t pixelsSent = 0;

void forgetScreen() { memset(cells, 0, sizeof cells); }

static uint32_t cellSum(const uint16_t* px) {
  uint32_t sum = 1;
  for (int row = 0; row < CELL_H; row++, px += W) {
    const uint32_t* two = reinterpret_cast<const uint32_t*>(px);
    for (int i = 0; i < CELL_W / 2; i++) sum = (sum ^ two[i]) * 0x9E3779B1u, sum ^= sum >> 15;
  }
  return sum ? sum : 1;
}

static void send(int x, int y, int w, int h) {  // this part of the band, in screen coordinates
  const uint16_t* px = static_cast<const uint16_t*>(band.getPointer());
  tft.startWrite();
  for (int cy = y / CELL_H; cy * CELL_H < y + h; cy++) {
    const int top = max(y, cy * CELL_H), bottom = min(y + h, (cy + 1) * CELL_H);
    int from = -1;  // cells from here on wait to be sent together
    for (int cx = x / CELL_W;; cx++) {
      const bool end = cx * CELL_W >= x + w;
      bool differs = false;
      if (!end) {
        const bool whole = bottom - top == CELL_H && cx * CELL_W >= x && (cx + 1) * CELL_W <= x + w;
        const uint32_t sum = whole ? cellSum(px + (top - bandY) * W + cx * CELL_W) : 0;
        differs = !sum || sum != cells[cy][cx];
        cells[cy][cx] = sum;
      }
      if (differs && from < 0) from = cx;
      if (!differs && from >= 0) {
        const int left = max(x, from * CELL_W), width = min(x + w, cx * CELL_W) - left;
        tft.setAddrWindow(left, top, width, bottom - top);
        for (int row = top; row < bottom; row++) tft.pushPixels(px + (row - bandY) * W + left, width);
        pixelsSent += width * (bottom - top);
        from = -1;
      }
      if (end) break;
    }
  }
  tft.endWrite();
}
static void toScreen(TFT_eSprite&, int y, int h) { send(0, y, W, h); }

void paintBoard(const Board& b, const Settings& s, BandSink sink) { live = false, paint(b, s, sink, nullptr, 0, H); }
static void repaint(const Board& b, const Settings& s, const Motion* mo, int from, int to) {
  live = true;
  paint(b, s, toScreen, mo, from - from % CELL_H, to);  // whole cells
}
void drawBoard(const Board& b, const Settings& s) {
  forgetScreen();
  repaint(b, s, nullptr, 0, H);
}

void drawBands(const Board* b, const Settings& s, uint8_t bands, void (*extra)()) {
  over = extra;
  static int snowed = 0;
  if (b && b->festive && snowStep != snowed) snowed = snowStep, bands |= 1;  // it goes on snowing in the title bar
  for (int i = 0; i < H / BAND_H; i++) {
    if (!(bands >> i & 1)) continue;
    if (b) {
      repaint(*b, s, nullptr, i * BAND_H, (i + 1) * BAND_H);
    } else {
      bandY = i * BAND_H;
      over();
      toScreen(band, bandY, BAND_H);
    }
  }
  over = nullptr;
  u8f.begin(tft);
}
void paintBox(int x, int y, int w, int h, uint32_t c, int alpha) {
  if (alpha <= 0 || outside(y, h)) return;
  if (alpha >= 256) return box(x, y, w, h, c);
  const int x0 = max(x, 0), x1 = min(x + w, W), y0 = max(y, bandY), y1 = min(y + h, bandY + BAND_H);
  const uint16_t top = rgb565(c);
  for (int row = y0; row < y1; row++)
    for (int at = x0; at < x1; at++) band.drawPixel(at, row - bandY, mix565(top, band.readPixel(at, row - bandY), alpha / 8));
}
void paintText(int cx, int y, const char* text, uint32_t c) { write(cx - widthOf(BOLD[5], text) / 2, y, BOLD[5], c, text); }

Region boardChanges(const Board& a, const Board& b, const Settings& s, int taken) {
  Region r = {strcmp(a.title, b.title) || strcmp(a.clock, b.clock) || a.status != b.status || a.festive != b.festive || mainKind(a) != mainKind(b), MAX_ROWS, -1};
  const Metrics ma = measure(a, s), mb = measure(b, s);
  if (ma.xDest != mb.xDest || a.status != b.status || !a.n != !b.n) r.first = 0, r.last = s.look.rows - 1;
  for (int i = 0; i < s.look.rows; i++)
    if (i == taken || (i < a.n) != (i < b.n) || (i < a.n && memcmp(&a.rows[i], &b.rows[i], sizeof a.rows[i]))) r.first = min(r.first, i), r.last = max(r.last, i);
  return r;
}

void drawMotion(const Board& b, const Settings& s, const Motion& mo, const Region& r) {
  const Metrics m = measure(b, s);
  if (r.head && m.headH) repaint(b, s, &mo, 0, m.headH);
  if (r.first <= r.last) {
    const bool columns = !r.first && m.colsH;  // the headings may move with the columns
    repaint(b, s, &mo, columns ? m.headH : m.rowY + r.first * m.rowH, r.last >= s.look.rows - 1 ? H : m.rowY + (r.last + 1) * m.rowH);
  }
}

void snowTime(int step) { snowStep = step; }
void drawSnow(const Board& b, const Settings& s) {
  repaint(b, s, nullptr, 0, HEAD_H);
}

void scrollReset() { scroller.clear(); }
bool scrollStep(const Board& b, uint32_t now, bool moving) {
  uint32_t keys[MAX_ROWS + 1] = {hashText(b.title)};
  for (int i = 0; i < b.n; i++) keys[i + 1] = b.rows[i].key;
  if (!moving) scroller.keep(keys, b.n + 1);
  return scroller.step(now);
}
static const Scroller::Item* moved(uint32_t key) {
  const Scroller::Item* it = scroller.find(key);
  return it && it->moved ? it : nullptr;
}
uint8_t scrollBands(const Board& b) {
  uint8_t out = moved(hashText(b.title)) ? 1 : 0;
  for (int i = 0; i < b.n; i++)
    if (moved(b.rows[i].key))
      for (int y = onScreen.rowY + i * onScreen.rowH, k = y / BAND_H; k * BAND_H < y + onScreen.rowH; k++) out |= 1 << k;
  return out;
}
void drawScroll(const Board& b, const Settings& s, const Region* painted) {
  if (s.look.head && !(painted && painted->head) && moved(hashText(b.title))) repaint(b, s, nullptr, 0, HEAD_H);
  const Theme& t = themeFor(s);
  const Palette& p = b.dark ? t.dark : t.light;
  const Metrics& m = onScreen;
  const Reach size = reach(m.dest);
  const int h = min(m.dot ? size.up + size.down : min(LINE_HEIGHT[m.dest.size] + 10, m.rowH), BAND_H);
  live = true;
  for (int i = 0; i < b.n; i++) {
    const Scroller::Item* it = moved(b.rows[i].key);
    if (!it || (painted && i >= painted->first && i <= painted->last)) continue;
    const int y = m.rowY + i * m.rowH, room = it->room;
    bandY = m.dot ? y + baseline(m, m.dest) - size.up : y + m.rowH / 2 - h / 2;
    paintStripe(s, t, p, m, i, m.xDest, room);
    paintDest(b.rows[i], s, p, m, y, room, stripeColor(t, p, i));
    send(m.xDest, bandY, room, h);
  }
  u8f.begin(tft);
}

void drawCarScene(const Board& b, const Settings& s, int at, uint32_t ms, Guest guest) {
  const Theme& t = themeFor(s);
  const Palette& p = b.dark ? t.dark : t.light;
  const Metrics m = measure(b, s);
  const BoardRow& r = b.rows[at];
  const uint32_t bg = stripeColor(t, p, at);
  const Car& car = carAt(r.car);
  const bool dark = textOn(bg) != 0;
  drawCar(car, r.line, 0, false, r.key, carImage);
  const CarLayout l = carLayout(m.rowH, carImage.w, m.xDest - 4, X_MIN_R - whenWidth(r, t, m));
  const Scene sc = sceneAt(ms, l, carImage);
  uint8_t front[CAR_H];
  carFront(carImage, l.first, front);
  drawCar(car, r.line, sc.open, sc.boarded, r.key, carImage, guest);
  uint32_t colors[INKS];
  for (int i = 0; i < INKS; i++) colors[i] = inkColor(car, i, r.key, dark, guest);
  uint8_t track[CAR_H][TILE_W];
  drawTrack(car, track);
  const int y0 = m.rowY + at * m.rowH;
  live = true;
  auto rowY = [&](int row) { return y0 + l.top + (row - l.first) * l.scale; };
  const int rails = ms < 256 ? ms : sc.over ? 0 : ms > SCENE_MS - 256 ? SCENE_MS - ms : 256;
  for (bandY = y0; bandY < y0 + m.rowH; bandY += BAND_H) {
    paintStripe(s, t, p, m, at);
    if (!sc.over) paintRow(b, r, s, t, p, m, y0);
    for (int row = l.first, next; !sc.over && row < CAR_H; row = next) {  // it wipes the row: whatever it has touched is gone
      for (next = row + 1; next < CAR_H && front[next] == front[row];) next++;
      paintStripe(s, t, p, m, at, 0, sc.x + front[row] * l.scale, row == l.first ? y0 : rowY(row), rowY(next));
    }
    fade = rails, fadeTo = bg;
    for (int row = l.first; fade && row < CAR_H; row++)
      for (int c = 0; c < TILE_W; c++)
        if (track[row][c])
          for (int x = c * l.scale; x < W; x += TILE_W * l.scale) box(x, rowY(row), l.scale, l.scale, colors[track[row][c]]);
    fade = 256;
    for (int row = l.first; row < CAR_H; row++) {
      const uint8_t* px = carImage.px[row];
      for (int c = 0; c < carImage.w;) {
        int run = 1;
        while (c + run < carImage.w && px[c + run] == px[c]) run++;
        if (px[c]) box(sc.x + c * l.scale, rowY(row), run * l.scale, l.scale, colors[px[c]]);
        c += run;
      }
    }
    for (int row = 0; sc.manFrame >= 0 && row < MAN_H; row++)
      for (int c = 0; c < MAN_W; c++)
        if (const uint8_t k = manInk(manRow(sc.manFrame, row, guest)[c], guest)) box(sc.manX + c * l.scale, rowY(CAR_H - 1 - MAN_H + row), l.scale, l.scale, colors[k]);
    toScreen(band, bandY, min(BAND_H, y0 + m.rowH - bandY));
  }
  u8f.begin(tft);
}

// --- info screen ---
constexpr int BTN_Y = 198, BTN_H = 36;
constexpr int BR_Y = 152, BR_H = 38, BR_MINUS_X = 130, BR_PLUS_X = 262, BR_W = 50;

static int duty = 0, dutyGoal = 0;
void setBacklight(int level, bool smooth) {
  static const uint8_t DUTY[BRIGHT_LEVELS + 1] = {0, 12, 40, 90, 160, 255};
  dutyGoal = DUTY[constrain(level, 0, BRIGHT_LEVELS)];
  if (!smooth) ledcWrite(0, duty = dutyGoal);
}
void backlightLoop() {
  static uint32_t last = 0;
  if (duty == dutyGoal || millis() - last < 15) return;
  last = millis();
  const int d = dutyGoal - duty;
  ledcWrite(0, duty += d / 8 + (d > 0 ? 1 : -1));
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
