#pragma once
#include "board.h"
#include "settings.h"

// Special moments, see lib/busdata/surprise.h. If you'd rather be surprised, read no further.
constexpr uint32_t SLEIGH_MS = 10500, FIREWORKS_MS = 22000;
void drawSleigh(const Board& b, const Settings& s, uint32_t ms, uint8_t moved);           // over the departures; moved = bands that have changed
void drawNewYear(const Settings& s, uint32_t ms, uint32_t countdown, int year, uint8_t car, const char* line);  // countdown in ms, year 0 = no greeting
