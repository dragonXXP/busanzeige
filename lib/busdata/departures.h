#pragma once
#include <ArduinoJson.h>
#include "clock.h"

constexpr int LINE_LEN = 12;  // fits "SEV RB73", "FBU 4550"

struct Departure {
  char line[LINE_LEN];  // "81"
  char dest[40];  // UTF-8
  Secs plan;
  Secs real;      // -1 = no realtime
  bool cancelled;
  char dir;       // 'H' = out, 'R' = back, 0 = unknown
  uint8_t stop;   // index into Settings::stops
};

struct LineInfo {  // a line on offer in the web page
  char name[LINE_LEN];
  char to[2][64];  // destinations out / back, "Neureut / Hochstetten"; "" = none seen
};

Secs hafasSecs(const char* yyyymmdd, const char* hafasTime);  // German local time "HHMMSS" or "DDHHMMSS"
bool sameLine(const char* a, const char* b, size_t bLen);  // spaces don't count: "S 1" is "S1"
// allowedCsv: "81,SB54>H" = 81 both ways, SB54 only out. "" = all (used for /api/lines; settings treat "" as none).
// Ignores spaces; an unknown direction (0) always passes.
bool lineAllowed(const char* line, char dir, const char* allowedCsv);
void stationBoardFilter(JsonDocument& filter);
// When out is full, departures before `from` (too soon to walk there) make room for later ones. -1 if err != OK
int parseStationBoard(JsonDocument& doc, const char* allowedCsv, Departure* out, int max, Secs from = 0);
bool makeRoom(Departure* out, int& n, int max, Secs from);  // false = full
Secs effective(const Departure& d);  // real time if known, else timetable
int delayMin(const Departure& d);    // whole minutes late, 0 if on time or early
void sortDepartures(Departure* d, int n);
int addLine(LineInfo* out, int n, int max, const char* line, char dir, const char* dest);  // new line or new destination; returns the new count
void sortLines(LineInfo* lines, int n);
int uniqueLines(const Departure* d, int n, LineInfo* out, int max);
void copyStr(char* dst, const char* src, size_t size);  // truncating, UTF-8 safe, always terminated
// Removes whole words from csv ("Bochum,Chemnitz", case-insensitive) out of s, e.g. "Chemnitz, Yorckgebiet" -> "Yorckgebiet".
// Leaves s unchanged if nothing would remain.
void hideWords(char* s, const char* csv);
