#pragma once
#include <ArduinoJson.h>
#include "departures.h"
#include "providers.h"

int hafasStationBoard(const Provider& p, const char* lid, const Wanted& want, int limit, int& seen, Departure* out, int max, Secs from);  // -1 on error
int hafasSearch(const Provider& p, const char* query, JsonDocument& result);  // fills [{"name","lid"}], max 10; -1 on error
