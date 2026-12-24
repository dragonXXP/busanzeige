#pragma once
#include <ArduinoJson.h>
#include "departures.h"
#include "providers.h"
// limit = departures to ask for before filtering, seen = how many came back, from = see parseStationBoard; -1 on error
int providerBoard(const Provider& p, const char* lid, const Wanted& want, int limit, int& seen, Departure* out, int max, Secs from = 0);
// lines of a stop, -1 on error; the departures they came from stay in buf (found = how many)
int providerLines(const Provider& p, const char* lid, Departure* buf, int bufLen, int& found, LineInfo* out, int max);
int providerSearch(const Provider& p, const char* query, JsonDocument& result);                  // [{name,lid}]
