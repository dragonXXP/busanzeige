#include "display.h"
#include <cstring>
#include "ota.h"  // FW_VERSION
#include "qrcodegen.h"
#include "scroll.h"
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
static int capital(const uint8_t* font) {
  u8f.setFont(font);
  return u8f.getFontAscent();
}
struct Reach {
  int up, down;  // from the baseline: up to the dots of a capital Ä, down to the tail of a g
};
static Reach reach(const uint8_t* font) {
  const int cap = capital(font);
  return {cap * 4 / 3 + 1, cap / 3 + 1};
}
static bool hidden(int y, const Reach& r) { return outside(y - r.up, r.up + r.down); }
static void write(int x, int y, const uint8_t* font, uint32_t c, const char* s, bool right = false) {
  if (!hidden(y, reach(font))) textAt(band, x, y - bandY, font, ink(c), s, right);
}
static uint16_t mix565(uint16_t a, uint16_t b, int k) {  // k = share of a, 0..32
  auto part = [&](int sh, int mask) { return (((a >> sh & mask) * k + (b >> sh & mask) * (32 - k)) >> 5) << sh; };
  return part(11, 31) | part(5, 63) | part(0, 31);
}
// Text in its full size. What doesn't fit goes on beyond a soft edge and comes into view bit by bit.
static void writeLong(uint32_t key, int x, int room, int y, const uint8_t* font, uint32_t c, const char* s, uint32_t bg, uint32_t bg2) {
  constexpr int SOFT = 10;
  const int width = widthOf(font, s);
  const bool fits = width <= room + 4;  // there is a little air before the next column
  const int shift = live ? scroller.at(key, fits ? 0 : width, room) : 0;
  if (fits) return write(x, y, font, c, s);
  const Reach r = reach(font);
  if (room < 2 * SOFT || hidden(y, r)) return;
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
  int headH, colsH, rowY, rowH, size, minSize, badgeH, xDest, xMin;
};
static Metrics onScreen;

int headerHeight(const Look& l) { return l.head ? HEAD_H : 0; }

static int badgeWidth(const char* line, const Metrics& m, bool badges) {
  const int w = widthOf(BOLD[m.size], line);
  return badges ? max(w + m.badgeH / 2 + 2, m.badgeH * 5 / 4) : w;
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

static uint32_t stripeColor(const Palette& p, int i) { return i % 2 ? p.row2 : p.row1; }
static void paintStripe(const Settings& s, const Palette& p, const Metrics& m, int i) {
  const int y = m.rowY + i * m.rowH;
  box(0, y, W, i == s.look.rows - 1 ? H - y : m.rowH, stripeColor(p, i));  // the last row takes the rounding rest
}

static void paintDest(const BoardRow& r, const Settings& s, const Palette& p, const Metrics& m, int mid, int room, uint32_t bg) {
  const uint32_t c = r.flags & (ROW_MISSED | ROW_CANCELLED) ? p.muted : p.text;
  auto base = [&](int size) { return mid + (capital(REGULAR[size]) + 1) / 2; };
  if (s.look.scroll) return writeLong(r.key, m.xDest, room, base(m.size), REGULAR[m.size], c, r.dest, bg, bg == p.row1 ? p.row2 : p.row1);
  char dest[sizeof r.dest];
  strcpy(dest, r.dest);
  int size = m.size;
  for (int i = 0; i < 2 && size > 2 && widthOf(REGULAR[size], dest) > room; i++) size--;  // rather smaller than cut
  fitText(REGULAR[size], dest, room, true);
  write(m.xDest, base(size), REGULAR[size], c, dest);
}

// was + e: the minutes roll from the old text to the new one, e = 0..1
static void paintRow(const Board& b, const BoardRow& r, const Settings& s, const Theme& t, const Palette& p, const Metrics& m, int y,
                     const BoardRow* was = nullptr, float e = 1) {
  const int h = m.rowH;
  if (outside(y, h)) return;
  const uint32_t bg = stripeColor(p, max((y + h / 2 - m.rowY) / h, 0));
  const int solid = fade;
  const bool roll = was && strcmp(was->mins, r.mins);
  auto dim = [&](float k) { fade = int(solid * k), fadeTo = bg; };
  const bool missed = r.flags & ROW_MISSED, go = r.flags & ROW_GO, cancelled = r.flags & ROW_CANCELLED;
  const int mid = y + m.rowH / 2;
  auto base = [&](const uint8_t* font) { return mid + (capital(font) + 1) / 2; };

  if (r.stop < s.count && s.stops[r.stop].color) box(0, y, 5, h, s.stops[r.stop].color);

  // right block first, so the destination can stop before it
  auto fontOf = [&](const BoardRow& q) { return BOLD[q.flags & ROW_CANCELLED ? min(m.minSize, 3) : m.minSize]; };
  const uint8_t* fMin = fontOf(r);
  const int minW = widthOf(fMin, r.mins), goW = widthOf(BOLD[1], "Los!");
  auto edge = [&](const BoardRow& q) { return X_MIN_R - widthOf(fontOf(q), q.mins) - (q.flags & ROW_GO ? 13 + goW : 0); };
  auto markW = [&](const BoardRow& q) { return *q.mark ? 6 + widthOf(REGULAR[1], q.mark) : 0; };
  // what is old fades in the first half, what is new comes in the second; things make room before and close up afterwards
  const float out = max(1 - 2 * e, 0.f), in = max(2 * e - 1, 0.f);
  auto between = [&](int a, int b) { return a + int((b - a) * (b < a ? 1 - out : in)); };
  const int up = roll ? int((1 - e) * (h / 4)) : 0;  // the new number comes from below
  const bool goes = go && was && !(was->flags & ROW_GO);
  if (goes || (roll && !go)) {
    const uint8_t* fOld = fontOf(*was);
    dim(out);
    if (fade) write(X_MIN_R, base(fOld) - int(e * (h / 4)), fOld, p.text, was->mins, true);
  }
  if (go) {
    const int ph = min(capital(fMin) + 12, m.rowH - 4);
    if (goes) dim(in);
    if (fade) {
      roundBox(X_MIN_R - minW - 7, mid - ph / 2, minW + 13, ph, 5, p.go);
      write(X_MIN_R, base(fMin), fMin, 0xFFFFFF, r.mins, true);
      write(X_MIN_R - minW - 13, base(BOLD[1]), BOLD[1], p.go, "Los!", true);
    }
  } else {
    if (roll) dim(in);
    if (fade) write(X_MIN_R, base(fMin) + up, fMin, cancelled ? p.late : missed || !(r.flags & ROW_LIVE) || b.status != BoardStatus::OK ? p.muted : p.text, r.mins, true);
  }
  fade = solid;
  const bool other = was && strcmp(was->mark, r.mark), slides = roll || other || (was && was->flags != r.flags);
  int left = slides ? between(edge(*was), edge(r)) : edge(r);
  const char* mark = r.mark;
  if (other) {
    dim(max(out, in));
    if (e < 0.5f) mark = was->mark;
  }
  if (*mark && fade) write(left - 6, base(REGULAR[1]), REGULAR[1], missed ? p.muted : p.late, mark, true);
  fade = solid;
  left -= slides ? between(markW(*was), markW(r)) : markW(r);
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

  paintDest(r, s, p, m, mid, left - 10 - m.xDest, bg);
}

static void paintSnow(uint32_t color, int from, int to) {  // flakes only between title and clock: above a letter they look like accents
  static const uint8_t FLAKES[][3] = {{14, 5, 2}, {47, 24, 1}, {71, 9, 1}, {98, 3, 2}, {123, 27, 2}, {149, 7, 1}, {166, 19, 2}, {188, 4, 1},
                                      {203, 25, 1}, {219, 11, 2}, {236, 28, 1}, {250, 6, 2}};
  for (const auto& f : FLAKES) {
    const int r = f[2], x = f[0] * W / 256, y = 2 + (f[1] - 2 + (live ? snowStep : 0) * r / 2) % 28;  // the large ones fall faster
    if (x - r < from || x + r > to) continue;
    box(x - r, y, 2 * r + 1, 1, color);
    box(x, y - r, 1, 2 * r + 1, color);
    if (r > 1) box(x - 1, y - 1, 3, 3, color);
  }
  for (int x = 0; x < W; x += 16) roundBox(x - 4, 28 + (x / 16 * 7) % 4, 24, 14, 6, color);  // lies on the edge
}

static void paintHead(const Board& b, const Look& l, const Palette& p, const Board* was = nullptr, float e = 1) {
  if (outside(0, HEAD_H)) return;
  box(0, 0, W, HEAD_H - 3, p.head);
  int room = 310 - widthOf(F_BOLD, b.clock) - 10;
  const char* note = b.status == BoardStatus::OFFLINE ? "offline" : b.status == BoardStatus::STALE ? "veraltet" : "";
  const int noteX = room;
  if (*note) room -= widthOf(F_SMALL, note) + 8;
  char title[sizeof b.title];
  strcpy(title, b.title);
  const uint8_t* font = l.scroll || widthOf(F_TITLE, title) <= room - 10 ? F_TITLE : F_BOLD;
  if (!l.scroll) fitText(font, title, room - 10, true);
  if (b.festive) paintSnow(similar(p.head, 0xFFFFFF) ? 0xBFD9EE : 0xFFFFFF, 10 + widthOf(font, title) + 5, room);
  box(0, HEAD_H - 3, W, 3, p.stripe);
  fadeTo = p.head;
  if (was && strcmp(was->title, b.title)) fade = int(e * 256);
  if (l.scroll) writeLong(hashText(b.title), 10, room - 10, 25, font, p.headText, title, p.head, p.head);
  else write(10, 25, font, p.headText, title);
  fade = 256;
  if (*note) write(noteX, 23, F_SMALL, p.headText, note, true);
  const bool roll = was && strcmp(was->clock, b.clock);
  if (roll) {
    fade = int(max(1 - 2 * e, 0.f) * 256);
    if (fade) write(310, 24 - int(e * 7), F_BOLD, p.headText, was->clock, true);
    fade = int(max(2 * e - 1, 0.f) * 256);
  }
  if (fade) write(310, 24 + (roll ? int((1 - e) * 7) : 0), F_BOLD, p.headText, b.clock, true);
  fade = 256;
}

Layout boardLayout(const Board& b, const Settings& s) {
  const Metrics m = measure(b, s.look);
  return {m.rowY, m.rowH, m.xDest, m.xMin};
}

static void paintFrame(const Settings& s, const Palette& p, const Metrics& m) {  // column headings
  if (!m.colsH) return;
  box(0, m.headH, W, m.colsH, p.cols);
  write(X_LINE, m.headH + 16, F_SMALL, p.colsText, "Linie");
  write(m.xDest, m.headH + 16, F_SMALL, p.colsText, "Ziel");
  write(X_MIN_R, m.headH + 16, F_SMALL, p.colsText, "Min", true);
}

static void paintEmpty(const Board& b, const Palette& p, const Metrics& m) {
  const char* msg = b.status == BoardStatus::NO_DATA ? "Daten werden geladen ..." : "Keine Abfahrten";
  write(W / 2 - widthOf(F_REG, msg) / 2, (H + m.rowY) / 2 + 6, F_REG, p.muted, msg);
}

// Rows glide over the stripes, which stay where they are.
static void paintMoving(const Board& b, const Settings& s, const Theme& t, const Palette& p, const Metrics& m, const Motion& mo) {
  const Board& a = mo.from;
  auto rowY = [&](int i) { return m.rowY + i * m.rowH; };
  auto colorAt = [&](int y) { return stripeColor(p, max((y + m.rowH / 2 - m.rowY) / m.rowH, 0)); };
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
  Metrics m = measure(b, s.look);
  if (mo) {  // the columns move along
    const Metrics old = measure(mo->from, s.look);
    m.xDest = old.xDest + int((m.xDest - old.xDest) * mo->t);
    m.xMin = old.xMin + int((m.xMin - old.xMin) * mo->t);
  }
  if (live) onScreen = m;
  for (bandY = from; bandY < to; bandY += BAND_H) {
    for (int i = 0; i < s.look.rows; i++) paintStripe(s, p, m, i);  // stripes, headings and header cover everything
    if (mo) paintMoving(b, s, t, p, m, *mo);
    else
      for (int i = 0; i < b.n; i++) paintRow(b, b.rows[i], s, t, p, m, m.rowY + i * m.rowH);
    if (!b.n) paintEmpty(b, p, m);
    if (m.headH) paintHead(b, s.look, p, mo ? &mo->from : nullptr, mo ? mo->t : 1);
    paintFrame(s, p, m);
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

static bool led = false;  // everything painted over the board stays amber there
void drawBands(const Board* b, const Settings& s, uint8_t bands, void (*extra)()) {
  over = extra;
  led = !themeFor(s).lines;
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
  if (led) c = amber(c);
  if (alpha >= 256) return box(x, y, w, h, c);
  const int x0 = max(x, 0), x1 = min(x + w, W), y0 = max(y, bandY), y1 = min(y + h, bandY + BAND_H);
  const uint16_t top = rgb565(c);
  for (int row = y0; row < y1; row++)
    for (int at = x0; at < x1; at++) band.drawPixel(at, row - bandY, mix565(top, band.readPixel(at, row - bandY), alpha / 8));
}
void paintText(int cx, int y, const char* text, uint32_t c) { write(cx - widthOf(BOLD[5], text) / 2, y, BOLD[5], led ? amber(c) : c, text); }

Region boardChanges(const Board& a, const Board& b, const Settings& s, int taken) {
  Region r = {strcmp(a.title, b.title) || strcmp(a.clock, b.clock) || a.status != b.status, MAX_ROWS, -1};
  const Metrics ma = measure(a, s.look), mb = measure(b, s.look);
  if (ma.xDest != mb.xDest || a.status != b.status || !a.n != !b.n) r.first = 0, r.last = s.look.rows - 1;
  for (int i = 0; i < s.look.rows; i++)
    if (i == taken || (i < a.n) != (i < b.n) || (i < a.n && memcmp(&a.rows[i], &b.rows[i], sizeof a.rows[i]))) r.first = min(r.first, i), r.last = max(r.last, i);
  return r;
}

void drawMotion(const Board& b, const Settings& s, const Motion& mo, const Region& r) {
  const Metrics m = measure(b, s.look);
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
void drawScroll(const Board& b, const Settings& s, const Region* painted) {
  auto moved = [](uint32_t key) {
    const Scroller::Item* it = scroller.find(key);
    return it && it->moved ? it : nullptr;
  };
  if (s.look.head && !(painted && painted->head) && moved(hashText(b.title))) repaint(b, s, nullptr, 0, HEAD_H);
  const Theme& t = themeFor(s);
  const Palette& p = b.dark ? t.dark : t.light;
  const Metrics& m = onScreen;
  const int h = min(min(LINE_HEIGHT[m.size] + 10, m.rowH), BAND_H);
  live = true;
  for (int i = 0; i < b.n; i++) {
    const Scroller::Item* it = moved(b.rows[i].key);
    if (!it || (painted && i >= painted->first && i <= painted->last)) continue;
    const int mid = m.rowY + i * m.rowH + m.rowH / 2, room = it->room;
    bandY = mid - h / 2;
    box(m.xDest, bandY, room, h, stripeColor(p, i));
    paintDest(b.rows[i], s, p, m, mid, room, stripeColor(p, i));
    send(m.xDest, bandY, room, h);
  }
  u8f.begin(tft);
}

void drawCarScene(const Board& b, const Settings& s, int at, uint32_t ms, Guest guest) {
  const Theme& t = themeFor(s);
  const Palette& p = b.dark ? t.dark : t.light;
  const Metrics m = measure(b, s.look);
  const BoardRow& r = b.rows[at];
  const uint32_t bg = stripeColor(p, at);
  const Car& car = carAt(r.car);
  const bool mono = !t.lines, dark = textOn(bg) != 0;
  drawCar(car, r.line, 0, false, r.key, carImage);
  const CarLayout l = carLayout(m.rowH, carImage.w, m.xDest - 4, X_MIN_R - widthOf(BOLD[m.minSize], r.mins));
  const Scene sc = sceneAt(ms, l, carImage);
  drawCar(car, r.line, sc.open, sc.boarded, r.key, carImage, guest);
  uint32_t colors[INKS];
  for (int i = 0; i < INKS; i++) colors[i] = inkColor(car, i, r.key, dark, mono, guest);
  uint8_t track[CAR_H][TILE_W];
  drawTrack(car, track);
  const int y0 = m.rowY + at * m.rowH;
  live = true;
  // behind the vehicle the row is empty: the destination goes when it arrives, badge and minutes when it leaves
  const int nose = sc.x + (carImage.w - 3) * l.scale, tail = sc.leaving ? 0 : min(sc.x + 2 * l.scale, m.xDest - 4);
  auto rowY = [&](int row) { return y0 + l.top + (row - l.first) * l.scale; };
  const int rails = ms < 256 ? ms : sc.over ? 0 : ms > SCENE_MS - 256 ? SCENE_MS - ms : 256;
  for (bandY = y0; bandY < y0 + m.rowH; bandY += BAND_H) {
    box(0, y0, W, m.rowH, bg);
    if (!sc.over) paintRow(b, r, s, t, p, m, y0);
    if (!sc.over && nose > max(tail, 0)) box(max(tail, 0), y0, nose - max(tail, 0), m.rowH, bg);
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
