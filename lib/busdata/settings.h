#pragma once
#include <cstddef>
#include <cstdint>
#include "departures.h"

constexpr int MAX_STOPS = 4;
constexpr int MAX_WALK_MIN = 60;
constexpr int MAX_LINE_COLORS = 32;
constexpr int BRIGHT_LEVELS = 5;
// Saved as two NVS strings (each must stay below 4000 bytes). The first one keeps the format of version 1.x,
// so an older firmware still finds its stops after a rollback.
constexpr int CORE_JSON_LEN = 3800, LOOK_JSON_LEN = 1800;
constexpr int SETTINGS_JSON_LEN = CORE_JSON_LEN + LOOK_JSON_LEN;

// Colors are 0x1RRGGBB; 0 = not set, so black stays a valid choice.
constexpr uint32_t COLOR_SET = 0x1000000;

struct Stop {
  char lid[128];
  char name[48];
  char lines[256];  // "81,SB54>H" (>H / >R = only that direction); "" = no line ticked, stop shows nothing
  uint8_t walk;     // minutes to walk there; 0 = ignore
  uint32_t color;   // stripe in front of its rows
};

enum class Mode : uint8_t { LIGHT, DARK, AUTO };  // AUTO = dark at night

struct LineColor {
  char line[LINE_LEN];
  uint32_t color;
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
  bool festive = true;        // snow in the title bar on Dec 24-26
  char title[32] = "";        // "" = automatic
  LineColor colors[MAX_LINE_COLORS] = {};
  int colorCount = 0;
};

struct Settings {
  char provider[24];  // Provider id; "" until loaded, normalized to a known id on load
  Stop stops[MAX_STOPS];
  int count;
  char hide[64];  // "Bochum,Chemnitz": words removed from destinations on the display
  bool invert;    // some CYD panels show a negative without display inversion
  Look look;
};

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
