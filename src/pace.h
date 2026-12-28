#pragma once
#include <cstddef>
#include <cstdint>

// How smoothly the display runs, measured on the device itself: /api/state tells it, and a test run puts it on the screen.
struct FrameStats {
  uint16_t frames, ms, most;  // how many, how long painting one took on average and at most
  uint16_t gap;               // longest time from one picture to the next: that is what the eye notices
  uint32_t pixels;            // sent per frame
};
enum PaceKind { PACE_CAR, PACE_ROWS, PACE_SLEIGH, PACE_NEW_YEAR, PACE_SNOW, PACE_KINDS };
struct PaceRun {  // the one that is going on
  uint32_t frames, busyMs, slowest, gap, pixels;
  void add(uint32_t sinceLast, uint32_t took) { frames++, busyMs += took, slowest = took > slowest ? took : slowest, gap = sinceLast > gap ? sinceLast : gap; }
};
extern FrameStats paceStats[PACE_KINDS];  // of the last vehicle, the last gliding rows ...
void paceKeep(PaceKind kind, const PaceRun& run, uint32_t pixels);

struct Pause {  // everything had to wait
  uint32_t at;
  uint16_t ms;
  bool loading;      // while new departures were coming in
  const char* what;  // nullptr = none
};
constexpr int PAUSES = 8;
constexpr uint32_t PAUSE_MS = 60;
extern Pause pauses[PAUSES];
void paceMark(const char* what);  // the main loop has just done that; nullptr = whatever it was does not count

// A test run: it snows, vehicles come one after the other and departures are loaded whenever one has left.
void paceTest(uint32_t ms);
bool paceTesting();
bool paceReport(char* out, size_t size);  // for the title; false = no test
