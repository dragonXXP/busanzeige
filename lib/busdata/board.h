#pragma once
#include "departures.h"
#include "settings.h"

// Everything the screen shows, as plain text: decided here (and tested), only painted in src/display.cpp.
enum : uint8_t { ROW_LIVE = 1, ROW_CANCELLED = 2, ROW_GO = 4, ROW_MISSED = 8 };
enum class BoardStatus : uint8_t { OK, OFFLINE, STALE, NO_DATA };
constexpr int MAX_ROWS = 8;

struct BoardRow {
  char line[LINE_LEN];
  char dest[40];
  char mins[12];  // "jetzt", "7", "14:35" from one hour on, "fällt aus"
  char mark[8];   // "+3"
  uint8_t stop, flags;
  uint8_t car;   // see vehicles.h
  Kind kind;
  uint32_t key;  // the same departure keeps it from one board to the next
};
struct Board {  // zeroed before filling, so two boards can be compared with memcmp
  char title[48];
  char clock[6];
  BoardStatus status;
  bool dark, festive;
  uint8_t page, n;
  BoardRow rows[MAX_ROWS];
};

constexpr int GO_WINDOW = 120;   // seconds in which "leave now" is shown
constexpr int GONE_AFTER = 20;   // seconds a departure stays on the board after its time
constexpr int CAR_LEAD = 8;      // the vehicle needs these seconds to come and go
int goneAfter(const Settings& s);

// deps must be sorted. Fills rows of the given page; returns how many departures could be shown in total.
int fillRows(Board& b, const Departure* deps, int n, const Settings& s, Secs now, int page);
int rowOf(const Board& b, uint32_t key);  // -1 = not on it
struct Upcoming {  // what the next board was made of
  const Departure* deps;
  int n;
  Secs now;
};
// The first row from `start` on whose departure is over, or out of reach on foot: time for its vehicle. -1 = none.
// Not the ones that were only pushed off the screen, renamed or cancelled.
int leavingRow(const Board& shown, const Board& next, const Upcoming& up, const Settings& s, int start = 0);
void dropRow(Board& b, int row);
void shortenDest(char* dest, const char* stopName, const Settings& s);  // leaves out the own city and the chosen words
void fillTitle(Board& b, const Settings& s, const LocalTime& now);  // own title, or the stop's name if there is only one

// How long to wait before asking again. KVV refreshes its predictions every 15-30 s and blocks clients that ask every 5 s.
int pollSeconds(Secs untilNext, int activeStops, int failures, bool screenOff);
// Departures to request: just enough for `want` hits, because one Dresden departure can weigh 18 KB.
constexpr int LIMIT_START = 40, LIMIT_MIN = 20, LIMIT_MAX = 100;
int nextLimit(int limit, int seen, int hits, int want);  // hits = the ones that can still be reached
