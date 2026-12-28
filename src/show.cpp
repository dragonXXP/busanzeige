#include "show.h"
#include <cmath>
#include <cstdio>
#include <cstring>
#include "display.h"
#include "vehicles.h"

constexpr int W = 320, H = 240;

static uint32_t noise(uint32_t x) {
  x = (x ^ x >> 15) * 2246822519u;
  x = (x ^ x >> 13) * 3266489917u;
  return x ^ x >> 16;
}
static uint8_t bandsOf(int top, int bottom) {  // which bands of the screen a picture touches
  uint8_t out = 0;
  for (int i = 0; i < H / BAND_H; i++)
    if (top < (i + 1) * BAND_H && bottom > i * BAND_H) out |= 1 << i;
  return out;
}

// --- sleigh ---
constexpr int DEER_H = 11, DEER_W = 13, SLED_H = 14, SLED_W = 22, PX = 2;
static const char* const DEER[2][DEER_H] = {
    {"        a a a", "        aaaa ", "         bb  ", "         beb ", " w      bbbbn", " bbbbbbbbb   ", " bbbbbbbb    ", " bcccccbb    ",
     " bb    bb    ", "bb      bbb  ", "h          h "},
    {"        a a a", "        aaaa ", "         bb  ", "         beb ", " w      bbbbn", " bbbbbbbbb   ", " bbbbbbbb    ", " bcccccbb    ",
     "  bb  bb     ", "   bb bb     ", "    h h      "}};
static const char* const SLED[SLED_H] = {
    "         rr           ", "       wrrrr          ", "        wwwww         ", "        ssess         ", "   GGG  wwwws         ",
    "  GGGGG rwwwr         ", " GyGGGGGrrrrrrm       ", " GGGGyGGrrrrr         ", "RRGGGGGGrrrrr      R  ", "RRRRRRRRRRRRRRRRRRRR  ",
    " RyRRyRRyRRyRRyRRyR   ", "  RRRRRRRRRRRRRRRR   y", "    y     y    y    yy", " yyyyyyyyyyyyyyyyyyy  "};
static uint32_t dye(char c) {
  switch (c) {
    case 'a': return 0x7A5A35;
    case 'b': return 0x9A6838;
    case 'c': return 0xC9A173;
    case 'e': case 'h': return 0x2A1A10;
    case 'n': return 0x4A2C18;
    case 'N': return 0xFF2A2A;
    case 'w': return 0xE4EBF2;
    case 'r': return 0xDC1F2E;
    case 'R': return 0xA3141F;
    case 's': return 0xF1C9A5;
    case 'm': return 0x2E7D3A;
    case 'G': return 0x8A6239;
    default: return 0xF2B632;
  }
}
static void sprite(const char* const* rows, int h, int x, int y, bool leader = false) {
  for (int r = 0; r < h; r++)
    for (const char* c = rows[r]; *c;) {
      const char* e = c;
      while (*e == *c) e++;
      if (*c != ' ') paintBox(x + int(c - rows[r]) * PX, y + r * PX, int(e - c) * PX, PX, dye(leader && *c == 'n' ? 'N' : *c));
      c = e;
    }
}

struct Point {
  float x, y;
};
constexpr int TEAM = 3, TEAM_W = (SLED_W + TEAM * (DEER_W + 2)) * PX;
constexpr float FLIGHT_MS = 7600;
static Point flight(float ms) {  // rises from the lower left over the title bar
  const float p = ms / FLIGHT_MS;
  return {-TEAM_W - 10 + p * (W + TEAM_W + 20), 158 - 150 * sinf(p * 1.45f) + 5 * sinf(ms / 260)};
}

struct Present {
  float x, y, alpha;
  bool moves;
};
constexpr int PRESENTS = 6, GIFT = 16;
static bool present(int i, float ms, Present& out) {
  const float thrown = 2290 + i * 790, a = (ms - thrown) / 1000, G = 300;
  if (a < 0) return false;
  const Point from = flight(thrown);
  const float floor = H - GIFT - 1, start = from.y + 14, land = sqrtf(2 * (floor - start) / G), hop = (a - land) / 0.4f;
  const float gone = (ms - (SLEIGH_MS - 900)) / 700;
  out.x = from.x + 6;
  out.y = a < land ? start + G * a * a / 2 : hop < 1 ? floor - 52 * hop * (1 - hop) : floor;
  out.alpha = gone > 0 ? 1 - gone : 1;
  out.moves = hop < 1.15f || gone > 0;
  return out.x > -GIFT && out.x < W && out.alpha > 0;
}

static float nowMs;
static void paintSleigh() {
  const Point at = flight(nowMs);
  for (int k = 0; k < 34; k++) {  // stardust
    const float then = nowMs - k * 42 - 60;
    if (then < 0) break;
    const uint32_t r = noise(uint32_t(then / 42) + 5);
    const Point p = flight(floorf(then / 42) * 42);
    const int size = k < 12 && r & 1 ? 3 : 2, fall = k * k / 40;
    paintBox(int(p.x) + int(r >> 4 & 15), int(p.y) + 6 + int(r >> 8) % 22 + fall, size, size, r & 4 ? 0xFFD34D : 0xF2A900, 256 - k * 7);
  }
  for (int i = 0; i < PRESENTS; i++) {
    static const uint32_t PAPER[][2] = {{0xD8202A, 0xFFE08A}, {0x2E9E5B, 0xFF6B6B}, {0x2F80ED, 0xFFE08A}, {0xA05BD6, 0xFFB3E6}, {0xF08A24, 0x2F6FD6}, {0x12A5A5, 0xFFE08A}};
    Present g;
    if (!present(i, nowMs, g)) continue;
    const int x = int(g.x), y = int(g.y), a = int(g.alpha * 256);
    paintBox(x, y + 4, GIFT, GIFT - 4, PAPER[i][0], a);
    paintBox(x + 7, y + 4, 3, GIFT - 4, PAPER[i][1], a), paintBox(x, y + 9, GIFT, 2, PAPER[i][1], a);
    paintBox(x + 3, y, 4, 3, PAPER[i][1], a), paintBox(x + 10, y, 4, 3, PAPER[i][1], a), paintBox(x + 6, y + 2, 5, 2, PAPER[i][1], a);
  }
  const int x = int(at.x), y = int(at.y);
  if (x >= W) return;
  paintBox(x + 26, y + 15, TEAM_W - 40, 1, 0x7A4A21);  // the reins
  for (int i = 0; i < TEAM; i++) {
    const int step = int(nowMs / 130) + i;
    sprite(DEER[step & 1], DEER_H, x + (SLED_W + i * (DEER_W + 2)) * PX, y + 4 - (step & 1) * 2 - i * 2, i == TEAM - 1);
  }
  sprite(SLED, SLED_H, x, y);
}

void drawSleigh(const Board& b, const Settings& s, uint32_t ms, uint8_t moved) {
  static uint8_t before = 0;
  if (!ms) before = 0;
  nowMs = ms;
  uint8_t now = 0;
  const Point at = flight(nowMs), dust = flight(nowMs > 1500 ? nowMs - 1500 : 0);
  if (dust.x < W) now |= bandsOf(int(at.y) - 8, int(at.y) + SLED_H * PX + 8) | bandsOf(int(at.y) - 8, int(dust.y) + 62);
  for (int i = 0; i < PRESENTS; i++) {
    Present g;
    if (present(i, nowMs, g) && g.moves) now |= bandsOf(int(g.y), int(g.y) + GIFT);
  }
  drawBands(&b, s, now | before | moved, paintSleigh);
  before = now;
}

// --- New Year ---
static struct {
  uint32_t ms, countdown;
  int year;
  uint32_t colors[INKS];
} party;

static void digits(const char* text, int cx, int cy, int px, uint32_t c, int alpha = 256) {  // large, in blocks
  static const uint16_t FONT[] = {075557, 026227, 071747, 071717, 055711, 074717, 074757, 071222, 075757, 075717};  // 3 x 5
  int x = cx - (int(strlen(text)) * 4 - 1) * px / 2;
  for (; *text; text++, x += 4 * px)
    for (int i = 0; i < 15; i++)
      if (FONT[*text - '0'] >> (14 - i) & 1) paintBox(x + i % 3 * px, cy + (i / 3 * 2 - 5) * px / 2, px, px, c, alpha);
}

static void paintRocket(int i, float ms) {
  static const uint32_t COLORS[] = {0xFF4D5A, 0xFFD34D, 0x5AC8FF, 0x7CFF8A, 0xFF8AE2, 0xFFFFFF, 0xFFA23A};
  constexpr float RISE = 900, GLOW = 1700;
  const uint32_t r = noise(i * 31 + 7);
  const int x = 30 + int(r % 260), top = 28 + int(r >> 10) % 70;
  if (ms < RISE) {
    const float p = ms / RISE, y = 200 - (200 - top) * (1 - (1 - p) * (1 - p));
    for (int k = 0; k < 5; k++) paintBox(x + (k & 1), int(y) + k * 4, 2, 3, 0xFFD9A0, 256 - k * 48);
    return;
  }
  const float a = (ms - RISE) / 1000, p = (ms - RISE) / GLOW;
  if (p >= 1) return;
  const uint32_t c = COLORS[(r >> 20) % 7], c2 = COLORS[(r >> 24) % 7];
  const float reach = (34 + r % 22) * (1 - expf(-3.2f * a));
  const int count = 30, alpha = int(256 * (1 - p * p));
  for (int k = 0; k < count; k++) {
    const bool inner = k % 3 == 0;
    const float angle = k * 6.2832f / count + r % 7, d = reach * (inner ? 0.55f : 1);
    if (p > 0.55f && noise(k + int(ms / 60)) & 1) continue;  // crackles
    const int size = p < 0.5f ? 3 : 2;
    paintBox(x + int(cosf(angle) * d), top + int(sinf(angle) * d + 26 * a * a), size, size, inner ? c2 : c, alpha);
  }
  if (a < 0.09f) paintBox(x - 5, top - 5, 12, 12, 0xFFFFFF);
}

static void paintCity() {
  for (int x = 0, i = 0; x < W; i++) {
    const uint32_t r = noise(i + 40);
    const int w = 18 + r % 20, h = 14 + (r >> 6) % 34, y = 221 - h;
    paintBox(x, y, w, h, 0x101626);
    for (int wy = y + 4; wy < 216; wy += 7)
      for (int wx = x + 4; wx < x + w - 4; wx += 6)
        if (noise(wx * 97 + wy) % 5 < 2) paintBox(wx, wy, 2, 3, 0xF2C462);
    x += w + 1;
  }
  paintBox(0, 221, W, H - 221, 0x1B2130);
  paintBox(0, 238, W, 1, 0x7E888F);
}

static void paintNewYear() {
  for (int y = 0; y < 224; y += 8) {  // the sky gets lighter towards the city
    const uint32_t k = y / 8;
    paintBox(0, y, W, 8, (4 + k / 2) << 16 | (7 + k) << 8 | (24 + k * 2));
  }
  for (int i = 0; i < 40; i++) {
    const uint32_t r = noise(i + 900);
    if ((r + party.ms / 400) % 9) paintBox(r % W, int(r >> 9) % 170, 1 + (i % 7 == 0), 1 + (i % 7 == 0), 0xAFC3E6);
  }
  if (party.ms < party.countdown) {
    const uint32_t left = party.countdown - party.ms, part = 1000 - (left - 1) % 1000;  // within this second
    char n[8];
    snprintf(n, sizeof n, "%u", unsigned((left - 1) / 1000 + 1));
    digits(n, W / 2, 105, 26 - int(part / 170), left <= 3000 ? 0xFFD34D : 0xFFFFFF, part > 750 ? int(1000 - part) : 256);
  } else {
    const float t = party.ms - party.countdown;
    for (int i = 0; i < 40; i++) {
      const float since = t - i * 430;
      if (since >= 0 && since < 2600 && i * 430 < int(FIREWORKS_MS) - 3400) paintRocket(i, since);
    }
    if (party.year && t > 700) {
      char year[8];
      snprintf(year, sizeof year, "%d", party.year % 10000);
      const int in = int(fminf((t - 700) / 2, 256));
      digits(year, W / 2 + 2, 84, 11, 0x05070F, in), digits(year, W / 2, 82, 11, 0xFFD34D, in);
      if (t > 1500) paintText(W / 2, 150, "Frohes neues Jahr!", 0xFFFFFF);
    }
  }
  paintCity();
  // and the last one home still runs
  const int x = int((party.ms + 1000) % 14000) * (W + 2 * CAR_W) / 14000 - CAR_W;
  for (int row = CAR_ROOF; row < CAR_H - 1; row++)
    for (int c = 0; c < carImage.w; c++)
      if (const uint8_t k = carImage.px[row][c]) paintBox(x + c, 222 + row, 1, 1, party.colors[k]);
}

void drawNewYear(const Settings& s, uint32_t ms, uint32_t countdown, int year, uint8_t car, const char* line) {
  party.ms = ms, party.countdown = countdown, party.year = year;
  drawCar(carAt(car), line, 0, false, 1, carImage);
  for (int i = 0; i < INKS; i++) party.colors[i] = inkColor(carAt(car), i, 1, true);
  drawBands(nullptr, s, 0x3F, paintNewYear);
}
