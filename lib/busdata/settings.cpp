#include "settings.h"
#include <ArduinoJson.h>
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include "providers.h"
#include "themes.h"
#include "vehicles.h"

bool stopActive(const Stop& s) { return s.all || *s.lines; }
Wanted wantedAt(const Stop& s) { return s.all ? Wanted("", s.tracks, s.trackCount) : Wanted(s.lines); }
bool sameChoice(const Stop& a, const Stop& b) {
  if (strcmp(a.lid, b.lid) || a.all != b.all) return false;
  if (!a.all) return !strcmp(a.lines, b.lines);
  return a.trackCount == b.trackCount && std::equal(a.tracks, a.tracks + a.trackCount, b.tracks);
}

uint32_t parseColor(const char* s) {
  if (!s || *s != '#' || strlen(s) != 7) return 0;
  uint32_t v = 0;
  for (s++; *s; s++) {
    const char c = *s | 0x20;
    if (*s >= '0' && *s <= '9') v = v * 16 + (*s - '0');
    else if (c >= 'a' && c <= 'f') v = v * 16 + (c - 'a' + 10);
    else return 0;
  }
  return COLOR_SET | v;
}

static void setColor(JsonVariant at, uint32_t color) {
  char hex[8];
  snprintf(hex, sizeof hex, "#%06x", unsigned(color & 0xFFFFFF));
  at.set(static_cast<char*>(hex));  // char* is copied into the document
}

bool nightActive(const Look& l, int m) {
  if (!l.night || l.nightFrom == l.nightTo) return false;
  return l.nightFrom < l.nightTo ? m >= l.nightFrom && m < l.nightTo : m >= l.nightFrom || m < l.nightTo;
}

bool darkActive(const Look& l, bool night) { return l.mode == Mode::DARK || (l.mode == Mode::AUTO && night); }

static void addCsv(JsonArray out, const char* csv) {
  for (const char* p = csv; *p;) {
    const char* e = strchr(p, ',');
    const size_t n = e ? size_t(e - p) : strlen(p);
    if (n) out.add(JsonString(p, n));
    if (!e) break;
    p = e + 1;
  }
}

static void readCsv(JsonVariant list, char* out, size_t size, size_t maxEntry) {  // keeps only whole entries that fit
  size_t used = 0;
  out[0] = 0;
  for (JsonVariant v : list.as<JsonArray>()) {
    const char* w = v.as<const char*>();
    if (!w || !*w || strchr(w, ',') || strlen(w) > maxEntry) continue;
    const size_t need = strlen(w) + (used ? 1 : 0);
    if (used + need >= size) break;
    if (used) out[used++] = ',';
    strcpy(out + used, w);
    used += strlen(w);
  }
}

static void writeCore(const Settings& s, JsonDocument& doc) {
  doc["provider"] = providerById(s.provider).id;
  JsonArray stops = doc["stops"].to<JsonArray>();
  for (int i = 0; i < s.count && i < MAX_STOPS; i++) {
    const Stop& st = s.stops[i];
    JsonObject o = stops.add<JsonObject>();
    o["lid"] = st.lid;
    o["name"] = st.name;
    addCsv(o["lines"].to<JsonArray>(), st.lines);
    if (st.all && !st.trackCount) o["all"] = true;
    for (int k = 0; st.all && k < st.trackCount; k++) {
      char hex[9];
      snprintf(hex, sizeof hex, "%08x", unsigned(st.tracks[k]));
      o["all"].add(static_cast<char*>(hex));
    }
    if (st.walk) o["walk"] = st.walk;
    if (st.color) setColor(o["color"].to<JsonVariant>(), st.color);
  }
  addCsv(doc["hide"].to<JsonArray>(), s.hide);
  doc["invert"] = s.invert;
}

static const char* const MODES[] = {"light", "dark", "auto"};

static void writeLook(const Look& l, JsonObject o) {
  o["design"] = l.design;
  o["mode"] = MODES[int(l.mode)];
  o["level"] = l.level;
  o["night"] = l.night;
  o["nightFrom"] = l.nightFrom;
  o["nightTo"] = l.nightTo;
  o["nightLevel"] = l.nightLevel;
  o["rows"] = l.rows;
  o["text"] = l.text;
  o["lineW"] = l.lineW;
  o["minW"] = l.minW;
  o["head"] = l.head;
  o["cols"] = l.cols;
  o["badges"] = l.badges;
  o["showMissed"] = l.showMissed;
  o["shortCity"] = l.shortCity;
  o["festive"] = l.festive;
  o["smooth"] = l.smooth;
  o["train"] = l.train;
  o["scroll"] = l.scroll;
  o["title"] = l.title;
  JsonObject colors = o["colors"].to<JsonObject>();
  for (int i = 0; i < l.colorCount; i++) setColor(colors[l.colors[i].line].to<JsonVariant>(), l.colors[i].color);
  JsonObject cars = o["cars"].to<JsonObject>();
  for (int i = 0; i < l.carCount; i++) cars[l.cars[i].line] = carAt(l.cars[i].car).id;
}

static size_t finish(JsonDocument& doc, char* buf, size_t len) {
  if (doc.overflowed() || measureJson(doc) >= len) return 0;  // never hand out cut JSON
  return serializeJson(doc, buf, len);
}

size_t coreToJson(const Settings& s, char* buf, size_t len) {
  JsonDocument doc;
  writeCore(s, doc);
  return finish(doc, buf, len);
}

size_t lookToJson(const Settings& s, char* buf, size_t len) {
  JsonDocument doc;
  writeLook(s.look, doc.to<JsonObject>());
  return finish(doc, buf, len);
}

size_t settingsToJson(const Settings& s, char* buf, size_t len) {
  JsonDocument doc;
  writeCore(s, doc);
  writeLook(s.look, doc["look"].to<JsonObject>());
  return finish(doc, buf, len);
}

static int parseHhmm(const char* t, int fallback) {  // "6:30" or "06:30"
  int h, m;
  char end;
  if (sscanf(t, "%d:%d%c", &h, &m, &end) != 2 || h < 0 || h > 23 || m < 0 || m > 59) return fallback;
  return h * 60 + m;
}

static int clampInt(JsonVariant v, int lo, int hi, int def) { return v.is<int>() ? std::min(std::max(v.as<int>(), lo), hi) : def; }

static int widthOf(JsonVariant v, int lo, int hi) {  // 0 = automatic
  const int w = v | 0;
  return w <= 0 ? 0 : std::min(std::max(w, lo), hi);
}

static void readLook(JsonObject o, Look& out) {
  Look l;
  const char* design = o["design"] | "";
  if (!strcmp(design, "bogestra")) design = "vrr";  // its name up to 1.26
  copyStr(l.design, themeExists(design) ? design : "", sizeof l.design);
  for (int i = 0; i < 3; i++)
    if (!strcmp(o["mode"] | "", MODES[i])) l.mode = Mode(i);
  l.level = clampInt(o["level"], 1, BRIGHT_LEVELS, l.level);
  l.night = o["night"] | l.night;
  l.nightFrom = clampInt(o["nightFrom"], 0, 1439, l.nightFrom);
  l.nightTo = clampInt(o["nightTo"], 0, 1439, l.nightTo);
  l.nightLevel = clampInt(o["nightLevel"], 0, BRIGHT_LEVELS, l.nightLevel);
  l.rows = clampInt(o["rows"], 3, 8, l.rows);
  l.text = clampInt(o["text"], 0, 6, l.text);
  l.lineW = widthOf(o["lineW"], 24, 120);
  l.minW = widthOf(o["minW"], 30, 140);
  l.head = o["head"] | l.head;
  l.cols = o["cols"] | l.cols;
  l.badges = o["badges"] | l.badges;
  l.showMissed = o["showMissed"] | l.showMissed;
  l.shortCity = o["shortCity"] | l.shortCity;
  l.festive = o["festive"] | l.festive;
  l.smooth = o["smooth"] | l.smooth;
  l.train = o["train"] | l.train;
  l.scroll = o["scroll"] | l.scroll;
  copyStr(l.title, o["title"] | "", sizeof l.title);
  for (JsonPair p : o["colors"].as<JsonObject>()) {
    const uint32_t c = parseColor(p.value() | "");
    if (!c || !*p.key().c_str() || strlen(p.key().c_str()) >= size_t(LINE_LEN) || l.colorCount >= MAX_LINE_COLORS) continue;
    copyStr(l.colors[l.colorCount].line, p.key().c_str(), LINE_LEN);
    l.colors[l.colorCount++].color = c;
  }
  for (JsonPair p : o["cars"].as<JsonObject>()) {
    const int car = carIndex(p.value() | "");
    if (car < 0 || !*p.key().c_str() || strlen(p.key().c_str()) >= size_t(LINE_LEN) || l.carCount >= MAX_LINE_CARS) continue;
    copyStr(l.cars[l.carCount].line, p.key().c_str(), LINE_LEN);
    l.cars[l.carCount++].car = car;
  }
  out = l;
}

bool lookFromJson(const char* json, Look& out) {
  JsonDocument doc;
  if (deserializeJson(doc, json) || !doc.is<JsonObject>()) return false;
  readLook(doc.as<JsonObject>(), out);
  return true;
}

bool settingsFromJson(const char* json, Settings& out) {
  JsonDocument doc;
  if (deserializeJson(doc, json) || !doc.is<JsonObject>()) return false;
  out.provider[0] = 0, out.count = 0, out.hide[0] = 0;  // the look may stay, everything else is replaced
  copyStr(out.provider, providerById(doc["provider"] | "").id, sizeof out.provider);
  for (JsonObject o : doc["stops"].as<JsonArray>()) {
    if (out.count >= MAX_STOPS) break;
    const char* lid = o["lid"] | "";
    if (!*lid || strlen(lid) >= sizeof out.stops[0].lid) continue;  // a cut id would never find anything
    Stop& st = out.stops[out.count++];
    copyStr(st.lid, lid, sizeof st.lid);
    copyStr(st.name, o["name"] | "", sizeof st.name);
    readCsv(o["lines"], st.lines, sizeof st.lines, LINE_LEN + 1);  // longer ones could never match a line
    st.trackCount = 0;
    st.all = o["all"] | false;
    for (JsonVariant v : o["all"].as<JsonArray>())
      if (st.trackCount < MAX_TRACKS && v.is<const char*>()) st.tracks[st.trackCount++] = strtoul(v, nullptr, 16), st.all = true;
    st.walk = clampInt(o["walk"], 0, MAX_WALK_MIN, 0);
    st.color = parseColor(o["color"] | "");
  }
  readCsv(doc["hide"], out.hide, sizeof out.hide, sizeof out.hide);
  out.invert = doc["invert"] | false;
  if (doc["look"].is<JsonObject>()) {
    readLook(doc["look"], out.look);
  } else if (doc["night"].is<JsonObject>()) {  // version 1.20 of FelixGaebler/busanzeige: {"on":true,"from":"22:00","to":"06:00"}
    const Look def;
    out.look.night = doc["night"]["on"] | false;
    out.look.nightFrom = parseHhmm(doc["night"]["from"] | "", def.nightFrom);
    out.look.nightTo = parseHhmm(doc["night"]["to"] | "", def.nightTo);
  }
  return true;
}
