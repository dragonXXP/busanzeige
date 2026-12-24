#pragma once
#include <ArduinoJson.h>
#include "clock.h"
#include "json_in.h"

constexpr int LINE_LEN = 12;  // fits "SEV RB73", "FBU 4550"

enum class Kind : uint8_t { OTHER, TRAM, METRO, SBAHN, TRAIN, FAST, BUS, LONG_BUS, TAXI, FERRY, HANGING };

struct Departure {
  char line[LINE_LEN];  // "81"
  char dest[40];  // UTF-8
  Secs plan;
  Secs real;      // -1 = no realtime
  bool cancelled;
  char dir;       // 'H' = out, 'R' = back, 0 = unknown
  uint8_t stop;   // index into Settings::stops
  Kind kind;
  uint8_t op;     // see operatorOf() in vehicles.h
  char platform[8];  // "2", "Pos. 3", "A1"; "" = not told
  uint32_t track;    // which platform exactly; names repeat within large stations. 0 = unknown
};

struct LineInfo {  // a line on offer in the web page
  char name[LINE_LEN];
  char to[2][64];  // destinations out / back, "Neureut / Hochstetten"; "" = none seen
  Kind kind;
  uint8_t op;
};

struct TrackInfo {  // a platform = a direction, and what leaves there
  uint32_t id;
  uint8_t n;
  uint8_t trips[10];  // different trips, as indexes into the departures
};

// What to keep of a station's departures: some lines or, with an empty list, all of them; some platforms or all.
struct Wanted {
  const char* lines;
  const uint32_t* tracks;
  int trackCount;
  Wanted(const char* csv = "", const uint32_t* t = nullptr, int n = 0) : lines(csv), tracks(t), trackCount(n) {}
};

Secs hafasSecs(const char* yyyymmdd, const char* hafasTime);  // German local time "HHMMSS" or "DDHHMMSS"
bool sameLine(const char* a, const char* b, size_t bLen);  // spaces don't count: "S 1" is "S1"
// allowedCsv: "81,SB54>H" = 81 both ways, SB54 only out. "" = all (used for /api/lines; settings treat "" as none).
// Ignores spaces; an unknown direction (0) always passes.
bool lineAllowed(const char* line, char dir, const char* allowedCsv);
bool isWanted(const Departure& d, const Wanted& w);
uint32_t hashText(const char* s, uint32_t start = 2166136261u);  // FNV-1a
uint32_t trackId(const char* place, const char* platform);       // never 0 unless both are empty
// HAFAS. seen = departures in the answer, also the unwanted ones; -1 on an error.
// When out is full, departures before `from` (too soon to walk there) make room for later ones.
int readStationBoard(JsonIn& in, const Wanted& want, int& seen, Departure* out, int max, Secs from = 0);
bool makeRoom(Departure* out, int& n, int max, Secs from);  // false = full
Secs effective(const Departure& d);  // real time if known, else timetable
int delayMin(const Departure& d);    // whole minutes late, 0 if on time or early
void sortDepartures(Departure* d, int n);
// new line or new destination; returns the new count
int addLine(LineInfo* out, int n, int max, const char* line, char dir, const char* dest, Kind kind = Kind::OTHER, uint8_t op = 0);
void sortLines(LineInfo* lines, int n);
int uniqueLines(const Departure* d, int n, LineInfo* out, int max);
int uniqueTracks(const Departure* d, int n, TrackInfo* out, int max);  // sorted by platform name
void copyStr(char* dst, const char* src, size_t size);  // truncating, UTF-8 safe, always terminated
// Removes whole words from csv ("Bochum,Chemnitz", case-insensitive) out of s, e.g. "Chemnitz, Yorckgebiet" -> "Yorckgebiet".
// Leaves s unchanged if nothing would remain.
void hideWords(char* s, const char* csv);
