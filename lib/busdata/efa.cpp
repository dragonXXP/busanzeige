#include "efa.h"
#include <algorithm>
#include <cctype>
#include <cstring>
#include <initializer_list>
#include "vehicles.h"

Secs isoUtcSecs(const char* s) {
  if (!s || strlen(s) < 16 || s[4] != '-' || s[7] != '-' || s[10] != 'T' || s[13] != ':') return -1;
  for (int i : {0, 1, 2, 3, 5, 6, 8, 9, 11, 12, 14, 15})
    if (s[i] < '0' || s[i] > '9') return -1;
  auto n = [&](int at, int len) {
    int v = 0;
    for (int i = 0; i < len; i++) v = v * 10 + (s[at + i] - '0');
    return v;
  };
  const bool hasSecs = strlen(s) >= 19 && s[16] == ':' && isdigit(s[17]) && isdigit(s[18]);
  return utcSecs(n(0, 4), n(5, 2), n(8, 2), n(11, 2), n(14, 2), hasSecs ? n(17, 2) : 0);
}

void efaDepartureFilter(JsonDocument& f) {
  f.clear();
  JsonObject e = f["stopEvents"].add<JsonObject>();
  e["departureTimePlanned"] = true;
  e["departureTimeEstimated"] = true;
  e["isCancelled"] = true;
  e["realtimeStatus"] = true;
  e["location"]["id"] = true;
  e["location"]["properties"]["platform"] = true;
  JsonObject t = e["transportation"].to<JsonObject>();
  t["number"] = true;
  t["disassembledName"] = true;
  t["id"] = true;
  t["destination"]["name"] = true;
  t["operator"]["code"] = true;
  t["operator"]["name"] = true;
  t["product"]["class"] = true;
  t["product"]["name"] = true;
}

// Wuppertal's suspended railway has no "number", only the 60 behind it
static const char* efaNumber(JsonVariant line) {
  const char* number = line["number"] | "";
  return *number ? number : line["disassembledName"] | "";
}
static Kind efaKind(JsonVariant line) { return kindOf(line["product"]["name"] | "", line["product"]["class"] | -1); }
static uint8_t efaOperator(JsonVariant line) { return operatorOf(line["operator"]["code"] | "", line["operator"]["name"] | ""); }

// "vrs:08576: :H:696" -> 'H'
static char efaDir(const char* id) {
  const char* e = strrchr(id, ':');
  if (!e || e - id < 2 || e[-2] != ':') return 0;
  return e[-1] == 'H' || e[-1] == 'R' ? e[-1] : 0;
}

static bool hasStatus(JsonVariant st, const char* want) {
  for (const char* s : st.as<JsonArray>())
    if (s && !strcmp(s, want)) return true;
  return false;
}

int parseEfaDepartures(JsonDocument& doc, const Wanted& want, Departure* out, int max, Secs from) {
  JsonVariant events = doc["stopEvents"];
  if (!events.is<JsonArray>()) return -1;
  int n = 0;
  for (JsonObject e : events.as<JsonArray>()) {
    if (!makeRoom(out, n, max, from)) break;
    JsonVariant line = e["transportation"];
    const char* number = efaNumber(line);
    Secs plan = isoUtcSecs(e["departureTimePlanned"] | "");
    if (!*number || plan < 0) continue;
    Secs real = isoUtcSecs(e["departureTimeEstimated"] | "");
    if (real >= 0 && real - plan > MAX_PLAUSIBLE_DELAY_MIN * 60) continue;
    Departure& d = out[n];
    copyStr(d.line, number, sizeof d.line);
    d.dir = efaDir(line["id"] | "");
    const char* platform = e["location"]["properties"]["platform"] | "";
    copyStr(d.platform, platform, sizeof d.platform);
    d.track = trackId(e["location"]["id"] | "", platform);
    if (!isWanted(d, want)) continue;
    d.kind = efaKind(line);
    d.op = efaOperator(line);
    copyStr(d.dest, line["destination"]["name"] | "", sizeof d.dest);
    d.plan = plan;
    d.real = real;
    d.stop = 0;
    d.cancelled = (e["isCancelled"] | false) || hasStatus(e["realtimeStatus"], "TRIP_CANCELLED");
    n++;
  }
  return n;
}

void efaLineFilter(JsonDocument& f) {
  f.clear();
  JsonObject l = f["lines"].add<JsonObject>();
  l["number"] = true;
  l["disassembledName"] = true;
  l["id"] = true;
  l["destination"]["name"] = true;
  l["operator"]["code"] = true;
  l["operator"]["name"] = true;
  l["product"]["class"] = true;
  l["product"]["name"] = true;
}

int parseEfaLines(JsonDocument& doc, LineInfo* out, int n, int max) {
  for (JsonObject l : doc["lines"].as<JsonArray>()) {
    char line[LINE_LEN];
    copyStr(line, efaNumber(l), sizeof line);  // cut like the departures, so they still match
    n = addLine(out, n, max, line, efaDir(l["id"] | ""), l["destination"]["name"] | "", efaKind(l), efaOperator(l));
  }
  sortLines(out, n);
  return n;
}

void efaStopFilter(JsonDocument& f) {
  f.clear();
  JsonObject l = f["locations"].add<JsonObject>();
  l["id"] = true;
  l["name"] = true;
  l["matchQuality"] = true;
  l["type"] = true;
}

int parseEfaStops(JsonDocument& doc, JsonArray out, int max) {
  // the answer is unsorted: for "Essen Hbf" the main station (992) comes after a side entrance (239)
  constexpr int MAX = 60;
  struct Hit { int index, quality; } hit[MAX];
  int hits = 0, index = 0;
  JsonArray locations = doc["locations"];
  for (JsonObject l : locations) {
    if (hits < MAX && !strcmp(l["type"] | "", "stop") && *(l["id"] | "")) hit[hits++] = Hit{index, l["matchQuality"] | 0};
    index++;
  }
  std::stable_sort(hit, hit + hits, [](const Hit& a, const Hit& b) { return a.quality > b.quality; });
  int n = std::min(hits, max);
  for (int i = 0; i < n; i++) {
    JsonObject l = locations[hit[i].index], o = out.add<JsonObject>();
    o["name"] = l["name"];
    o["lid"] = l["id"];
  }
  return n;
}
