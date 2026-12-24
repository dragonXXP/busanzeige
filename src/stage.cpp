#include "stage.h"
#include <Arduino.h>
#include <cstring>
#include "display.h"

constexpr uint32_t ROW_MS = 420, STEP_MS = 70, FRAME_MS = 20, SNOW_MS = 100;

enum class Move { NONE, CAR, GLIDE };
static Move move = Move::NONE;
static Board shown, from;  // what the screen shows (or will, at the end of the movement); where it started
static Region region;
static bool taken = false;  // the vehicle took the first row of `shown` along
static bool asleep = false;  // the screen is off
static bool trial = false, wish = false;  // somebody wants to see the vehicle now
static uint32_t started = 0, painted = 0, length = 0, frames = 0, busyMs = 0;
static int frameMs = 0;

static void start(Move m, uint32_t ms) {
  move = m;
  length = ms;
  started = millis();
  painted = started - FRAME_MS;
  frames = busyMs = 0;
}

static void glide(const Board& next, const Settings& s) {
  from = shown;
  shown = next;
  region = boardChanges(from, shown, s, taken);
  start(Move::GLIDE, from.page != shown.page ? ROW_MS + 3 * STEP_MS : ROW_MS + STEP_MS * (region.last > region.first));
}

bool stageBusy() { return move != Move::NONE; }
int stageFrameMs() { return frameMs; }

void stageStop() {
  move = Move::NONE;
  taken = trial = false;
  shown = Board{};  // no snow on other screens
  scrollReset();
}

void stageShow(const Board& next, const Settings& s, bool repaint, bool still) {
  asleep = still;
  if (repaint) stageStop();
  else if (stageBusy() || (!taken && !memcmp(&next, &shown, sizeof next))) return;
  if (!repaint && !still) {
    if (s.look.train && !taken && takenAway(shown, next)) return start(Move::CAR, SCENE_MS);
    if (s.look.smooth) return glide(next, s);
  }
  drawBoard(next, s);
  shown = next;
  taken = false;
}

void stagePlay() { wish = true; }

static void drawFrame(const Settings& s, uint32_t now, uint32_t t) {
  static const Region TOP = {false, 0, 0};
  if (scrollStep(shown, now, true)) drawScroll(shown, s, move == Move::CAR ? &TOP : &region);  // the other rows don't wait
  if (move == Move::CAR) return drawCarScene(shown, s, t);
  const float x = float(t) / length, e = x < 0.5f ? 4 * x * x * x : 1 - 4 * (1 - x) * (1 - x) * (1 - x);  // gently in and out
  drawMotion(shown, s, Motion{from, t >= length ? 1.f : e, shown.page < from.page, taken}, region);
}

bool stageLoop(const Settings& s) {
  const uint32_t now = millis();
  if (move == Move::NONE) {
    if (asleep || !shown.n) return false;
    if (scrollStep(shown, now, false)) drawScroll(shown, s);
    if (wish && !taken) {
      wish = false, trial = true;
      start(Move::CAR, SCENE_MS);
      return false;
    }
    static uint32_t flakes = 0;
    if (shown.festive && s.look.smooth && s.look.head && now - flakes >= SNOW_MS) flakes = now, drawSnow(shown, s, now / SNOW_MS % 8400);
    return false;
  }
  if (now - painted < FRAME_MS) return false;
  painted = now;
  const uint32_t t = min(now - started, length);
  drawFrame(s, now, t);
  frames++, busyMs += millis() - now;
  if (t < length) return false;
  frameMs = busyMs / frames;
  Serial.printf("animation: %u frames, %d ms each\n", unsigned(frames), frameMs);
  const Move done = move;
  move = Move::NONE;
  taken = done == Move::CAR;
  if (!trial) return true;
  trial = false;
  if (done == Move::CAR) {  // the others move up; then the real board brings the first one back
    static Board rest;
    rest = shown;
    dropFirst(rest);
    stageShow(rest, s, false);
  }
  return false;
}
