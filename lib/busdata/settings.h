#pragma once
#include <cstddef>
#include <cstdint>
#include "departures.h"

constexpr int MAX_STOPS = 4;
constexpr int MAX_WALK_MIN = 60;
constexpr int MAX_LINE_COLORS = 32, MAX_LINE_CARS = 16;
constexpr int MAX_TRACKS = 18;
constexpr int BRIGHT_LEVELS = 5;
// Saved as two NVS strings (each at most 4000 bytes with the final zero). The first one keeps the format of version 1.x,
// so an older firmware still finds its stops after a rollback.
constexpr int CORE_JSON_LEN = 3960, LOOK_JSON_LEN = 2400;
constexpr int SETTINGS_JSON_LEN = CORE_JSON_LEN + LOOK_JSON_LEN;

// Colors are 0x1RRGGBB; 0 = not set, so black stays a valid choice.
constexpr uint32_t COLOR_SET = 0x1000000;

struct Stop {
  char lid[128];
  char name[48];
  char lines[256];  // "81,SB54>H" (>H / >R = only that direction); "" = no line ticked
  bool all;         // every departure instead of the ticked lines
  uint32_t tracks[MAX_TRACKS];  // ... but only from these platforms
  uint8_t trackCount;           // 0 = from all
  uint8_t walk;     // minutes to walk there; 0 = ignore
  uint32_t color;   // stripe in front of its rows
};

enum class Mode : uint8_t { LIGHT, DARK, AUTO };  // AUTO = dark at night

struct LineColor {
  char line[LINE_LEN];
  uint32_t color;
};

struct LineCar {
  char line[LINE_LEN];
  uint8_t car;  // index into the vehicles
};

struct Look {
  char design[16] = "";       // theme id; "" = the one of the chosen network
  Mode mode = Mode::LIGHT;
  uint8_t level = BRIGHT_LEVELS;  // brightness by day, 1..BRIGHT_LEVELS
  bool night = false;
  int16_t nightFrom = 22 * 60, nightTo = 6 * 60;  // minutes of the day
  uint8_t nightLevel = 1;     // 0 = screen off (a tap wakes it)
  uint8_t rows = 5;           // 3..8
  uint8_t text = 0;           // 1..6, 0 = as large as the rows allow
  uint8_t lineW = 0, minW = 0;  // column widths in pixels, 0 = automatic
  bool head = true, cols = true;  // title bar, column headings
  bool badges = true;         // line numbers on colored badges
  bool showMissed = false;    // false = hide what can't be reached on foot any more, true = grey it out
  bool shortCity = true;      // at "Erfurt, Anger" the destination "Erfurt, Messe" is just "Messe"
  bool festive = true;        // snow in the title bar from Dec 23 to Jan 11 and other surprises
  bool smooth = true;         // rows, pages and minutes glide instead of jumping
  bool train = true;          // a little vehicle takes the top departure away
  bool scroll = true;         // long texts keep their size and glide back and forth; false = smaller, then cut
  char title[32] = "";        // "" = automatic
  LineColor colors[MAX_LINE_COLORS] = {};
  int colorCount = 0;
  LineCar cars[MAX_LINE_CARS] = {};  // own choice instead of the usual vehicle of a line
  int carCount = 0;
};

struct Settings {
  char provider[24];  // Provider id; "" until loaded, normalized to a known id on load
  Stop stops[MAX_STOPS];
  int count;
  char hide[64];  // "Bochum,Chemnitz": words removed from destinations on the display
  bool invert;    // some CYD panels show a negative without display inversion
  Look look;
};

bool stopActive(const Stop& s);  // false = nothing chosen yet, the stop shows nothing
Wanted wantedAt(const Stop& s);  // points into s
bool sameChoice(const Stop& a, const Stop& b);  // same stop, same lines, same platforms

uint32_t parseColor(const char* hex);  // "#a0302c" -> 0x1a0302c, anything else -> 0
bool nightActive(const Look& look, int minuteOfDay);  // also across midnight; from == to means never
bool darkActive(const Look& look, bool night);

size_t coreToJson(const Settings& s, char* buf, size_t len);  // everything except the look
size_t lookToJson(const Settings& s, char* buf, size_t len);
// {"provider":"kvv","stops":[{"lid":"...","name":"...","lines":["3"],"walk":5,"color":"#ffcb04"}],"hide":[],"invert":false,"look":{...}}
size_t settingsToJson(const Settings& s, char* buf, size_t len);
// false on broken JSON; out untouched then. Without "look" the one already in out stays.
bool settingsFromJson(const char* json, Settings& out);
bool lookFromJson(const char* json, Look& out);
