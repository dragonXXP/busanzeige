#include "stage.h"
#include <Arduino.h>
#include <cstring>
#include <ctime>
#include "display.h"
#include "fetcher.h"
#include "pace.h"
#include "show.h"

constexpr uint32_t ROW_MS = 420, STEP_MS = 70, FRAME_MS = 20, SNOW_MS = 100;

enum class Move { NONE, CAR, GLIDE, SLEIGH, NEW_YEAR };
static Move move = Move::NONE;
static Board shown, from;  // what the screen shows (or will, at the end of the movement); where it started
static Region region;
static int empty = -1;  // the row of `from` that the vehicle took along
static int carRow = 0;      // where the vehicle stops
static int taken = -1;      // the row of `shown` that it took along, -1 = none
static uint32_t fetched[8];  // these had their vehicle: should the forecast bring them back, they go without
static bool asleep = false;  // the screen is off
static bool trial = false, wish = false;  // somebody wants to see the vehicle now
static bool secret = false;  // somebody found the secret sign
static Guest guest = PERSON;
static uint32_t countdown = 0;
static uint32_t started = 0, painted = 0, length = 0, pixels = 0;
static PaceRun run;

static void start(Move m, uint32_t ms) {
  move = m;
  length = ms;
  started = millis();
  painted = started - FRAME_MS;
  run = {};
  pixels = pixelsSent;
}

static void glide(const Board& next, const Settings& s) {
  from = shown;
  shown = next;
  empty = taken;
  region = boardChanges(from, shown, s, empty);
  taken = -1;
  forgetScreen();  // so whatever may have gone wrong on the way to the screen doesn't stay there
  start(Move::GLIDE, from.page != shown.page ? ROW_MS + 3 * STEP_MS : ROW_MS + STEP_MS * (region.last > region.first));
}

bool stageBusy() { return move != Move::NONE; }
bool stageGliding() { return stageBusy() && !(move == Move::CAR && sceneRests(millis() - started)); }

void stageStop() {
  move = Move::NONE;
  taken = -1, trial = false;
  shown = Board{};  // no snow on other screens
  scrollReset();
}

static void change(const Board& next, const Settings& s, bool smooth) {
  if (smooth) return glide(next, s);
  drawBoard(next, s);
  shown = next;
  taken = -1;
}

static void moveUp(const Settings& s) {  // only closes the gap
  static Board rest;
  rest = shown;
  dropRow(rest, taken);
  change(rest, s, s.look.smooth);
}

static bool hadItsCar(uint32_t key) {
  for (uint32_t k : fetched)
    if (k == key) return true;
  return false;
}

static void sendCar(int row, const Settings& s) {
  carRow = row;
  guest = s.look.festive ? guestFor(shown.rows[row].key, berlinLocal(time(nullptr))) : PERSON;
  start(Move::CAR, SCENE_MS);
}

static void startShow(Show show, const LocalTime& t) {
  countdown = secondsToMidnight(t) * 1000;
  if (show == Show::SLEIGH) start(Move::SLEIGH, SLEIGH_MS);
  else start(Move::NEW_YEAR, countdown + FIREWORKS_MS);
}

// true = one begins; each only once
static bool isShowTime(const Settings& s, Secs now) {
  static long last = 0;
  const LocalTime t = berlinLocal(now);
  const Show show = s.look.festive ? showAt(t) : Show::NONE;
  const long hour = long((now + 10) / 3600);  // the last ten seconds of a year belong to midnight
  if (show == Show::NONE || hour == last) return false;
  last = hour;
  startShow(show, t);
  return true;
}

void stageShow(const Board& next, const Settings& s, const Upcoming& up, bool repaint, bool still) {
  asleep = still;
  if (repaint) stageStop();
  else if (stageBusy()) return;
  else if (taken < 0 && !memcmp(&next, &shown, sizeof next)) return void(!still && isShowTime(s, up.now));
  if (!repaint && !still && taken < 0 && isShowTime(s, up.now)) return;
  if (!repaint && !still && s.look.train)
    for (int row = -1; (row = leavingRow(shown, next, up, s, row + 1)) >= 0;) {
      if (row == taken || hadItsCar(shown.rows[row].key)) continue;
      if (taken >= 0) return moveUp(s);  // the next one gets its vehicle after that
      static uint8_t at = 0;
      fetched[at++ % 8] = shown.rows[row].key;
      return sendCar(row, s);
    }
  change(next, s, s.look.smooth && !repaint && !still);
}

void stagePlay() { wish = true; }
void stageSurprise() { secret = true; }

// The flakes fall on, whatever else moves. true = they are due
static bool snowfall(const Settings& s, uint32_t now) {
  static uint32_t last = 0;
  static PaceRun snow;
  const uint32_t step = now / SNOW_MS;
  if (!shown.festive || !s.look.smooth || !s.look.head) return last = 0, false;
  if (step == last / SNOW_MS) return false;
  if (!last || snow.frames >= 600) snow = {};  // it has just begun
  else snow.add(now - last, 0), paceKeep(PACE_SNOW, snow, 0);
  last = now;
  snowTime(step % 8400);
  return true;
}

static void drawFrame(const Settings& s, uint32_t now, uint32_t t) {
  if (move == Move::NEW_YEAR) return drawNewYear(s, t, countdown, newYear(berlinLocal(time(nullptr))), shown.n ? shown.rows[0].car : 0, shown.n ? shown.rows[0].line : "");
  const bool flakes = snowfall(s, now), texts = scrollStep(shown, now, true);  // they don't wait
  if (move == Move::SLEIGH) {
    if (t > 5600) copyStr(shown.title, "Frohe Weihnachten!", sizeof shown.title);  // left behind; the real title comes back by itself
    return drawSleigh(shown, s, t, texts ? scrollBands(shown) : 0);
  }
  const Region car = {false, carRow, carRow};
  if (flakes && !(move == Move::GLIDE && region.head)) drawSnow(shown, s);
  if (texts) drawScroll(shown, s, move == Move::CAR ? &car : &region);
  if (move == Move::CAR) return drawCarScene(shown, s, carRow, t, guest);
  const float x = float(t) / length, e = x < 0.5f ? 4 * x * x * x : 1 - 4 * (1 - x) * (1 - x) * (1 - x);  // gently in and out
  drawMotion(shown, s, Motion{from, t >= length ? 1.f : e, shown.page < from.page, empty}, region);
}

bool stageLoop(const Settings& s) {
  const uint32_t now = millis();
  if (move == Move::NONE) {
    if (asleep) return secret = false;
    if (secret && taken < 0) {
      const LocalTime t = berlinLocal(time(nullptr));
      secret = false;
      if (!s.look.festive || !*shown.title) return false;  // or no board on the screen
      startShow(showFor(t), t);
      return false;
    }
    if (!shown.n) return false;
    if (scrollStep(shown, now, false)) drawScroll(shown, s);
    if (wish && taken < 0) {
      wish = false, trial = true;
      sendCar(0, s);
      return false;
    }
    if (snowfall(s, now)) drawSnow(shown, s);
    static uint32_t tested = 0;
    if (paceTesting() && taken < 0 && now - tested > SCENE_MS + 6000) tested = now, wish = true, fetcherNow();
    return false;
  }
  if (now - painted < FRAME_MS) return false;
  const uint32_t t = min(now - started, length), gap = now - painted;
  painted = now;
  drawFrame(s, now, t);
  run.add(gap, millis() - now);
  if (t < length) return false;
  paceKeep(PaceKind(int(move) - 1), run, pixelsSent - pixels);
  const Move done = move;
  move = Move::NONE;
  if (done == Move::NEW_YEAR) drawBoard(shown, s);
  if (done == Move::CAR) taken = carRow;
  if (!trial) return true;
  trial = false;
  if (done == Move::CAR) moveUp(s);  // then the real board brings the first one back
  return false;
}
