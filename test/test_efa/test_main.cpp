#include <unity.h>
#include <ArduinoJson.h>
#include <cstdio>
#include <cstring>
#include "efa.h"
#include "vehicles.h"

static JsonDocument doc;

static void loadDeps(const char* json) {
  JsonDocument f;
  efaDepartureFilter(f);
  doc.clear();
  TEST_ASSERT_FALSE(deserializeJson(doc, json, DeserializationOption::Filter(f)));
}
static const char* readFile(const char* path) {
  static char buf[16384];
  FILE* f = fopen(path, "rb");
  TEST_ASSERT_NOT_NULL(f);
  size_t n = fread(buf, 1, sizeof buf - 1, f);
  buf[n] = 0;
  fclose(f);
  return buf;
}

void setUp() {}
void tearDown() {}

void test_iso() {
  TEST_ASSERT_TRUE(utcSecs(2026, 12, 3, 14, 36, 12) == isoUtcSecs("2026-12-03T14:36:12Z"));
  TEST_ASSERT_TRUE(utcSecs(2026, 12, 3, 14, 36, 0) == isoUtcSecs("2026-12-03T14:36Z"));
  TEST_ASSERT_EQUAL(-1, isoUtcSecs("kaputt"));
  TEST_ASSERT_EQUAL(-1, isoUtcSecs(nullptr));
}
void test_fixture() {
  loadDeps(readFile("test/fixtures/efa_dm_chemnitz_zentralhaltestelle.json"));
  Departure out[40];
  int n = parseEfaDepartures(doc, "", out, 40);
  TEST_ASSERT_TRUE(n > 0);
  bool found = false;
  for (int i = 0; i < n; i++)
    if (!strcmp(out[i].line, "31") && !strcmp(out[i].dest, "Chemnitz, Yorckgebiet")) {
      found = true;
      TEST_ASSERT_TRUE(utcSecs(2026, 12, 3, 14, 36, 0) == out[i].plan);
      TEST_ASSERT_TRUE(utcSecs(2026, 12, 3, 14, 47, 6) == out[i].real);
      TEST_ASSERT_EQUAL(11, delayMin(out[i]));
      TEST_ASSERT_FALSE(out[i].cancelled);
    }
  TEST_ASSERT_TRUE(found);
}
void test_vrr_bochum() {
  loadDeps(readFile("test/fixtures/efa_dm_bochum_hiltroper_busch.json"));
  Departure out[10];
  int n = parseEfaDepartures(doc, "353", out, 10);
  TEST_ASSERT_EQUAL(6, n);
  TEST_ASSERT_EQUAL_STRING("Bochum Kirchharpener Str.", out[5].dest);
  TEST_ASSERT_TRUE(utcSecs(2026, 12, 4, 15, 5, 0) == out[5].plan);
  TEST_ASSERT_EQUAL(7, delayMin(out[5]));
  TEST_ASSERT_EQUAL(1, parseEfaDepartures(doc, "NE2", out, 10));
  TEST_ASSERT_EQUAL_STRING("Bochum Hbf über Hiltrop u. Harpen", out[0].dest);
}
void test_implausible_dropped() {
  loadDeps(readFile("test/fixtures/efa_dm_chemnitz_zentralhaltestelle.json"));
  Departure out[40];
  int n = parseEfaDepartures(doc, "", out, 40);
  for (int i = 0; i < n; i++) TEST_ASSERT_FALSE(!strcmp(out[i].line, "5") && !strcmp(out[i].dest, "Chemnitz, Hutholz"));
}
void test_filter() {
  loadDeps(readFile("test/fixtures/efa_dm_chemnitz_zentralhaltestelle.json"));
  Departure out[40];
  int n = parseEfaDepartures(doc, "21", out, 40);
  TEST_ASSERT_TRUE(n >= 2);
  for (int i = 0; i < n; i++) TEST_ASSERT_EQUAL_STRING("21", out[i].line);
}
void test_no_estimated() {
  loadDeps(R"({"stopEvents":[{"departureTimePlanned":"2026-12-03T14:00:00Z","transportation":{"number":"7","destination":{"name":"X"}}}]})");
  Departure out[2];
  TEST_ASSERT_EQUAL(1, parseEfaDepartures(doc, "", out, 2));
  TEST_ASSERT_EQUAL(-1, out[0].real);
  TEST_ASSERT_TRUE(utcSecs(2026, 12, 3, 14, 0, 0) == out[0].plan);
}
void test_cancelled() {
  loadDeps(R"({"stopEvents":[
    {"departureTimePlanned":"2026-12-03T14:00:00Z","isCancelled":true,"transportation":{"number":"7","destination":{"name":"X"}}},
    {"departureTimePlanned":"2026-12-03T14:05:00Z","realtimeStatus":["MONITORED","TRIP_CANCELLED"],"transportation":{"number":"7","destination":{"name":"Y"}}},
    {"departureTimePlanned":"2026-12-03T14:10:00Z","realtimeStatus":["MONITORED"],"transportation":{"number":"7","destination":{"name":"Z"}}}]})");
  Departure out[3];
  TEST_ASSERT_EQUAL(3, parseEfaDepartures(doc, "", out, 3));
  TEST_ASSERT_TRUE(out[0].cancelled);
  TEST_ASSERT_TRUE(out[1].cancelled);
  TEST_ASSERT_FALSE(out[2].cancelled);
}
void test_missing_number() {
  loadDeps(R"({"stopEvents":[{"departureTimePlanned":"2026-12-03T14:00:00Z","transportation":{"destination":{"name":"X"}}},
    {"departureTimePlanned":"kaputt","transportation":{"number":"7"}}]})");
  Departure out[2];
  TEST_ASSERT_EQUAL(0, parseEfaDepartures(doc, "", out, 2));
}
void test_empty() {
  Departure out[2];
  loadDeps(R"({"stopEvents":[]})");
  TEST_ASSERT_EQUAL(0, parseEfaDepartures(doc, "", out, 2));
  loadDeps("{}");
  TEST_ASSERT_EQUAL(-1, parseEfaDepartures(doc, "", out, 2));
}
void test_direction() {
  JsonDocument f, d;
  efaDepartureFilter(f);
  deserializeJson(d, R"({"stopEvents":[
    {"departureTimePlanned":"2026-12-17T11:00:00Z","transportation":{"id":"vrs:1: :H:696","number":"SB54","destination":{"name":"Overath"}}},
    {"departureTimePlanned":"2026-12-17T11:05:00Z","transportation":{"id":"vrs:1: :R:696","number":"SB54","destination":{"name":"Eitorf"}}}]})",
                  DeserializationOption::Filter(f));
  Departure out[2];
  TEST_ASSERT_EQUAL(2, parseEfaDepartures(d, "SB54", out, 2));
  TEST_ASSERT_EQUAL(1, parseEfaDepartures(d, "SB54>R", out, 2));
  TEST_ASSERT_EQUAL_STRING("Eitorf", out[0].dest);
}
void test_lines() {  // adds to the departures' lines; "S1" is the "S 1" already there
  JsonDocument d;
  deserializeJson(d, R"({"lines":[{"number":"N11"},{"number":"S1","id":"ddb:920S1:C:R:j26","destination":{"name":"Dortmund"}},{"number":"S1","id":"ddb:920S1: :H:j26","destination":{"name":"Solingen"}},{"number":"2"},{"number":"2"},{"number":""},{}]})");
  LineInfo out[4] = {{"C11", {}}, {"S 1", {"", "Essen"}}};
  TEST_ASSERT_EQUAL(4, parseEfaLines(d, out, 2, 4));
  TEST_ASSERT_EQUAL_STRING("2", out[3].name);
  for (const LineInfo& l : out)
    if (!strcmp(l.name, "S 1")) {
      TEST_ASSERT_EQUAL_STRING("Solingen", l.to[0]);
      TEST_ASSERT_EQUAL_STRING("Essen / Dortmund", l.to[1]);
    }
  TEST_ASSERT_EQUAL(4, parseEfaLines(d, out, 4, 4));
}
void test_stops() {
  JsonDocument f, d, res;
  efaStopFilter(f);
  TEST_ASSERT_FALSE(deserializeJson(d, readFile("test/fixtures/efa_stopfinder_chemnitz.json"), DeserializationOption::Filter(f)));
  JsonArray arr = res.to<JsonArray>();
  int n = parseEfaStops(d, arr, 10);
  TEST_ASSERT_TRUE(n >= 3);
  bool found = false;
  for (JsonObject o : arr)
    if (!strcmp(o["name"] | "", "Chemnitz, Hauptbahnhof")) found = !strcmp(o["lid"] | "", "de:14511:30062");
  TEST_ASSERT_TRUE(found);
}
void test_stops_best_first() {
  JsonDocument f, d, res;
  efaStopFilter(f);
  deserializeJson(d, R"({"locations":[{"id":"a","name":"Essen, Hbf Kruppstr.","type":"stop","matchQuality":239},{"id":"s","name":"Essener Str.","type":"street","matchQuality":999},
    {"id":"b","name":"Essen, Hauptbahnhof","type":"stop","matchQuality":992},{"id":"c","name":"X","type":"stop"}]})", DeserializationOption::Filter(f));
  TEST_ASSERT_EQUAL(2, parseEfaStops(d, res.to<JsonArray>(), 2));
  TEST_ASSERT_EQUAL_STRING("b", res[0]["lid"]);
  TEST_ASSERT_EQUAL_STRING("a", res[1]["lid"]);
}
void test_platform_and_vehicle() {
  loadDeps(R"({"stopEvents":[
    {"departureTimePlanned":"2026-12-24T14:00:00Z","location":{"id":"de:05124:11","properties":{"platform":"S1"}},"transportation":{"disassembledName":"60","destination":{"name":"W-Oberbarmen Bf"},"operator":{"code":"WSW"},"product":{"class":11,"name":"Schwebebahn"}}},
    {"departureTimePlanned":"2026-12-24T14:01:00Z","location":{"id":"de:05124:12","properties":{"platform":"S2"}},"transportation":{"disassembledName":"60","destination":{"name":"W-Vohwinkel Schwebebahn"},"operator":{"code":"WSW"},"product":{"class":11,"name":"Schwebebahn"}}},
    {"departureTimePlanned":"2026-12-24T14:02:00Z","location":{"id":"de:05124:11","properties":{"platform":"S1"}},"transportation":{"number":"NE9","destination":{"name":"Ronsdorf"},"operator":{"code":"WSW"},"product":{"class":5,"name":"Bus"}}}]})");
  Departure out[4];
  TEST_ASSERT_EQUAL(3, parseEfaDepartures(doc, "", out, 4));
  TEST_ASSERT_EQUAL_STRING("60", out[0].line);  // comes without a "number"
  TEST_ASSERT_TRUE(Kind::HANGING == out[0].kind);
  TEST_ASSERT_EQUAL(operatorOf("WSW", ""), out[0].op);
  TEST_ASSERT_EQUAL_STRING("S2", out[1].platform);
  TEST_ASSERT_EQUAL(out[0].track, out[2].track);
  const uint32_t one = trackId("de:05124:11", "S1");
  TEST_ASSERT_EQUAL(2, parseEfaDepartures(doc, Wanted("", &one, 1), out, 4));  // everything in one direction
  TEST_ASSERT_EQUAL_STRING("NE9", out[1].line);
  TEST_ASSERT_EQUAL(1, parseEfaDepartures(doc, Wanted("60", &one, 1), out, 4));
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_iso);
  RUN_TEST(test_fixture);
  RUN_TEST(test_vrr_bochum);
  RUN_TEST(test_implausible_dropped);
  RUN_TEST(test_filter);
  RUN_TEST(test_no_estimated);
  RUN_TEST(test_cancelled);
  RUN_TEST(test_missing_number);
  RUN_TEST(test_empty);
  RUN_TEST(test_direction);
  RUN_TEST(test_lines);
  RUN_TEST(test_stops);
  RUN_TEST(test_stops_best_first);
  RUN_TEST(test_platform_and_vehicle);
  return UNITY_END();
}
