#pragma once
#include <cstdint>

// All times are UTC seconds since 1970. Local time only exists at the edges (HAFAS sends it, the display shows it).
using Secs = int64_t;

struct LocalTime {
  int year, month, day, hour, minute, second;
};

Secs utcSecs(int year, int month, int day, int hour, int minute, int second);
int berlinOffset(Secs utc);  // 3600 or 7200 (EU daylight saving rule)
Secs berlinToUtc(int year, int month, int day, int hour, int minute, int second);
LocalTime berlinLocal(Secs utc);
