#pragma once
#include <ArduinoJson.h>
#include "departures.h"

constexpr int MAX_PLAUSIBLE_DELAY_MIN = 120;  // VMS feed has stale trips with +6 h estimates

Secs isoUtcSecs(const char* iso);  // "2026-12-03T14:36:12Z"; -1 on bad format
void efaDepartureFilter(JsonDocument& f);
int parseEfaDepartures(JsonDocument& doc, const char* allowedCsv, Departure* out, int max, Secs from = 0);  // from: see parseStationBoard; -1 if no stopEvents
void efaLineFilter(JsonDocument& f);
int parseEfaLines(JsonDocument& doc, LineInfo* out, int n, int max);  // adds to the n lines already in out
void efaStopFilter(JsonDocument& f);
int parseEfaStops(JsonDocument& doc, JsonArray out, int max);  // appends {name, lid} for type=="stop", best match first
