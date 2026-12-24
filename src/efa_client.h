#pragma once
#include <ArduinoJson.h>
#include "departures.h"
int efaBoard(const char* base, const char* stopId, const char* csv, int limit, int& seen, Departure* out, int max, Secs from);  // -1 on error
int efaLines(const char* base, const char* stopId, LineInfo* out, int n, int max);  // adds every scheduled line to the n in out
int efaSearch(const char* base, const char* query, JsonDocument& result);  // [{name,lid}], -1 on error
