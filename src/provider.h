#pragma once
#include <ArduinoJson.h>
#include "departures.h"
#include "providers.h"
// limit = departures to ask for before filtering by line, seen = how many came back, from = see parseStationBoard; -1 on error
int providerBoard(const Provider& p, const char* lid, const char* csv, int limit, int& seen, Departure* out, int max, Secs from = 0);
int providerLines(const Provider& p, const char* lid, Departure* buf, int bufLen, LineInfo* out, int max);  // -1 on error
int providerSearch(const Provider& p, const char* query, JsonDocument& result);                  // [{name,lid}]
