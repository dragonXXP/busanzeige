#include "pace.h"
#include <Arduino.h>
#include "fetcher.h"

constexpr uint32_t RESULT_MS = 20000;  // stays on the screen that long

FrameStats paceStats[PACE_KINDS];
Pause pauses[PAUSES];
static uint32_t testStart = 0, testMs = 0;

void paceKeep(PaceKind kind, const PaceRun& r, uint32_t pixels) {
  if (!r.frames) return;
  const bool test = testStart && millis() - testStart < testMs + RESULT_MS;  // counts the worst of all, also what ends a little later
  const FrameStats was = test ? paceStats[kind] : FrameStats{};
  paceStats[kind] = {uint16_t(r.frames), uint16_t(r.busyMs / r.frames), uint16_t(max(r.slowest, uint32_t(was.most))), uint16_t(max(r.gap, uint32_t(was.gap))), pixels / r.frames};
}

void paceMark(const char* what) {
  static uint32_t last = 0;
  static uint8_t next = 0;
  const uint32_t now = millis(), took = last ? now - last : 0;  // the first time there is nothing to compare with
  last = now;
  if (what && took >= PAUSE_MS) pauses[next++ % PAUSES] = {now, uint16_t(min(took, uint32_t(65535))), fetcherLoading(), what};
}

void paceTest(uint32_t ms) {
  testStart = millis() | 1, testMs = ms;
  for (FrameStats& f : paceStats) f = {};
  for (Pause& p : pauses) p = {};
}
bool paceTesting() { return testStart && millis() - testStart < testMs; }

bool paceReport(char* out, size_t size) {
  if (!testStart) return false;
  if (millis() - testStart > testMs + RESULT_MS) return testStart = 0, false;
  uint32_t gap = 0;
  for (int i = 0; i < PACE_SNOW; i++) gap = max(gap, uint32_t(paceStats[i].gap));
  const unsigned hundredths = (gap + 5) / 10;  // of a second
  if (!gap) snprintf(out, size, "Messung läuft ...");
  else if (paceTesting()) snprintf(out, size, "Ruckler bis 0,%02u s", min(hundredths, 99u));
  else snprintf(out, size, gap < 100 ? "Läuft flüssig (0,%02u s)" : "Ruckelt (0,%02u s)", min(hundredths, 99u));
  return true;
}
