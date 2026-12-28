#include <unity.h>
#include <ArduinoJson.h>
#include <cstdio>
#include <cstring>
#include <set>
#include <string>
#include "../text_in.h"
#include "departures.h"

static std::string doc;
static int seen;

static void loadJson(const char* json) { doc = json; }
static int parseStationBoard(const std::string& json, const Wanted& want, Departure* out, int max, Secs from = 0) {
  TextIn in(json);
  return readStationBoard(in, want, seen, out, max, from);
}

static void loadFixture(const char* path = "test/fixtures/stationboard_dreiecksplatz.json") {
  FILE* f = fopen(path, "rb");
  TEST_ASSERT_NOT_NULL(f);
  static char buf[32768];
  size_t n = fread(buf, 1, sizeof(buf) - 1, f);
  buf[n] = 0;
  fclose(f);
  loadJson(buf);
}

void setUp() {}
void tearDown() {}

void test_clock() {
  TEST_ASSERT_TRUE(utcSecs(1970, 1, 1, 0, 0, 0) == 0);
  TEST_ASSERT_TRUE(utcSecs(2026, 12, 24, 15, 14, 10) == 1798125250);
  TEST_ASSERT_TRUE(utcSecs(2024, 3, 1, 0, 0, 0) - utcSecs(2024, 2, 28, 0, 0, 0) == 2 * 86400);
  for (Secs t = 0; t < Secs(4102444800); t += 86400 * 13 + 3661) {
    const LocalTime l = berlinLocal(t);
    TEST_ASSERT_TRUE(utcSecs(l.year, l.month, l.day, l.hour, l.minute, l.second) == t + berlinOffset(t));
  }
}
void test_summertime() {  // 2027: forward on March 28, back on October 31, both at 01:00 UTC
  TEST_ASSERT_EQUAL(3600, berlinOffset(utcSecs(2027, 3, 28, 0, 59, 59)));
  TEST_ASSERT_EQUAL(7200, berlinOffset(utcSecs(2027, 3, 28, 1, 0, 0)));
  TEST_ASSERT_EQUAL(7200, berlinOffset(utcSecs(2027, 10, 31, 0, 59, 59)));
  TEST_ASSERT_EQUAL(3600, berlinOffset(utcSecs(2027, 10, 31, 1, 0, 0)));
  // ten minutes apart, although the clock jumps from 01:55 to 03:05
  TEST_ASSERT_TRUE(hafasSecs("20270328", "030500") - hafasSecs("20270328", "015500") == 600);
  TEST_ASSERT_TRUE(hafasSecs("20270327", "01030500") == hafasSecs("20270328", "030500"));
}
void test_hafas_time() {
  TEST_ASSERT_TRUE(utcSecs(2026, 11, 24, 18, 56, 30) == hafasSecs("20261124", "195630"));
  TEST_ASSERT_TRUE(utcSecs(2026, 11, 24, 23, 15, 0) == hafasSecs("20261124", "01001500"));
  TEST_ASSERT_TRUE(utcSecs(2026, 11, 30, 23, 5, 0) == hafasSecs("20261130", "01000500"));
  TEST_ASSERT_TRUE(utcSecs(2026, 7, 1, 10, 0, 0) == hafasSecs("20260701", "120000"));
}
void test_lineAllowed_empty() { TEST_ASSERT_TRUE(lineAllowed("81", 0, "")); }
void test_lineAllowed_exactToken() {
  TEST_ASSERT_FALSE(lineAllowed("1", 0, "11,51"));
  TEST_ASSERT_TRUE(lineAllowed("51", 0, "11,51"));
  TEST_ASSERT_TRUE(lineAllowed("11", 0, "11,51"));
  TEST_ASSERT_TRUE(lineAllowed("S 1", 0, "U11,S1"));
  TEST_ASSERT_TRUE(lineAllowed("S1", 0, "S 1,U11"));
  TEST_ASSERT_FALSE(lineAllowed("S 1", 0, "S 11"));
  TEST_ASSERT_FALSE(lineAllowed("S 11", 0, "S1"));
}

void test_lineAllowed_direction() {
  TEST_ASSERT_TRUE(lineAllowed("SB54", 'H', "81,SB54>H"));
  TEST_ASSERT_FALSE(lineAllowed("SB54", 'R', "SB54>H,81"));
  TEST_ASSERT_TRUE(lineAllowed("SB54", 'R', "SB54"));
  TEST_ASSERT_TRUE(lineAllowed("SB54", 0, "SB54>H"));
  TEST_ASSERT_FALSE(lineAllowed("SB5", 'H', "SB54>H"));
}
void test_parse_direction() {
  Departure out[2];
  loadJson(R"({"svcResL":[{"err":"OK","res":{"common":{"prodL":[{"name":"Bus 11"}]},"jnyL":[
    {"prodX":0,"dirFlg":"1","dirTxt":"A","date":"20261124","stbStop":{"dTimeS":"120000"}},
    {"prodX":0,"dirFlg":"2","dirTxt":"B","date":"20261124","stbStop":{"dTimeS":"121000"}}]}}]})");
  TEST_ASSERT_EQUAL(1, parseStationBoard(doc, "11>R", out, 2));
  TEST_ASSERT_EQUAL_STRING("B", out[0].dest);
}

void test_parse_fixture_all() {
  loadFixture();
  Departure out[20];
  int n = parseStationBoard(doc, "", out, 20);
  TEST_ASSERT_TRUE(n >= 8);
  TEST_ASSERT_EQUAL_STRING("81", out[0].line);
  TEST_ASSERT_EQUAL_STRING("Suchsdorf", out[0].dest);
  TEST_ASSERT_TRUE(hafasSecs("20261124", "195600") == out[0].plan);
  TEST_ASSERT_TRUE(hafasSecs("20261124", "200200") == out[0].real);
  TEST_ASSERT_EQUAL(6, delayMin(out[0]));
  TEST_ASSERT_FALSE(out[0].cancelled);
}
void test_parse_lineStrip() {
  loadFixture();
  Departure out[20];
  int n = parseStationBoard(doc, "", out, 20);
  for (int i = 0; i < n; i++) TEST_ASSERT_NOT_EQUAL(0, strncmp(out[i].line, "Bus", 3));
}
void test_parse_noRealtime() {
  loadFixture();
  Departure out[20];
  int n = parseStationBoard(doc, "", out, 20);
  bool found = false;
  for (int i = 0; i < n; i++)
    if (!strcmp(out[i].line, "51") && !strcmp(out[i].dest, "Reventloubrücke")) {
      found = true;
      TEST_ASSERT_EQUAL(-1, out[i].real);
      TEST_ASSERT_EQUAL(0, delayMin(out[i]));
    }
  TEST_ASSERT_TRUE(found);
}
void test_parse_filter() {
  loadFixture();
  Departure out[20];
  int n = parseStationBoard(doc, "12,62", out, 20);
  TEST_ASSERT_TRUE(n >= 3);
  for (int i = 0; i < n; i++)
    TEST_ASSERT_TRUE(!strcmp(out[i].line, "12") || !strcmp(out[i].line, "62"));
}
void test_parse_cancelled() {
  Departure out[4];
  loadJson(R"({"svcResL":[{"err":"OK","res":{"common":{"prodL":[{"name":"Bus 5"}]},"jnyL":[
    {"prodX":0,"dirTxt":"A","date":"20261124","stbStop":{"dTimeS":"120000","dCncl":true}},
    {"prodX":0,"dirTxt":"B","date":"20261124","isCncl":true,"stbStop":{"dTimeS":"121000"}},
    {"prodX":0,"dirTxt":"C","date":"20261124","stbStop":{"dTimeS":"122000"}}]}}]})");
  TEST_ASSERT_EQUAL(3, parseStationBoard(doc, "", out, 4));
  TEST_ASSERT_TRUE(out[0].cancelled);
  TEST_ASSERT_TRUE(out[1].cancelled);
  TEST_ASSERT_FALSE(out[2].cancelled);
  TEST_ASSERT_EQUAL_STRING("5", out[0].line);
}
void test_parse_error() {
  Departure out[4];
  loadJson(R"({"svcResL":[{"err":"PARSE"}]})");
  TEST_ASSERT_EQUAL(-1, parseStationBoard(doc, "", out, 4));
}
void test_parse_emptyList() {
  Departure out[4];
  loadJson(R"({"svcResL":[{"err":"OK","res":{"common":{"prodL":[]},"jnyL":[]}}]})");
  TEST_ASSERT_EQUAL(0, parseStationBoard(doc, "", out, 4));
}
void test_parse_cut_off() {  // a board must not go empty because the connection broke
  Departure out[4];
  const std::string whole = R"({"svcResL":[{"err":"OK","res":{"common":{"prodL":[{"name":"5"}]},"type":"DEP","jnyL":[
    {"prodX":0,"dirTxt":"A","date":"20261124","stbStop":{"dTimeS":"120000"}},{"prodX":0,"dirTxt":"B","date":"20261124","stbStop":{"dTimeS":"121000"}}]}}]})";
  for (size_t cut = 0; cut <= whole.find("]}}]}"); cut++) {
    TextIn in(whole, cut);
    TEST_ASSERT_EQUAL(-1, readStationBoard(in, "", seen, out, 4));
  }
  TEST_ASSERT_EQUAL(2, parseStationBoard(whole, "", out, 4));
  TEST_ASSERT_EQUAL(0, parseStationBoard(R"({"svcResL":[{"err":"OK","res":{"common":{"prodL":[]},"type":"DEP"}}]})", "", out, 4));  // nothing leaves today
}
void test_common_any_order() {  // unknown tables in between, nested and with brackets in their texts
  Departure out[2];
  TEST_ASSERT_EQUAL(2, parseStationBoard(R"({"svcResL":[{"meth":"StationBoard","res":{"common":{"himL":[{"a":"]}\"{","b":[1,{"c":-2.5e3}]}],"n":12,"t":true,
    "a name that is longer than the others":null,"prodL":[{"name":"Bus M41","oprX":0},{"name":"U2","oprX":7}],"remL":[],"opL":[{"name":"Berliner Verkehrsbetriebe"}],"locL":[{"extId":"1"}],"z":3},"jnyL":[
    {"prodX":0,"dirTxt":"A","date":"20261124","stbStop":{"locX":0,"dTimeS":"120000","dPltfS":{"txt":"2"}}},{"prodX":9,"dirTxt":"B","date":"20261124","stbStop":{"locX":5,"dTimeS":"121000"}}]},"err":"OK"}]})", "", out, 2));
  TEST_ASSERT_EQUAL_STRING("M41", out[0].line);
  TEST_ASSERT_TRUE(out[0].op);
  TEST_ASSERT_EQUAL(trackId("1", "2"), out[0].track);
  TEST_ASSERT_EQUAL_STRING("?", out[1].line);  // points into nothing
  TEST_ASSERT_EQUAL(0, out[1].op);
  TEST_ASSERT_EQUAL(0, out[1].track);
}
void test_parse_maxRespected() {
  loadFixture();
  Departure out[3];
  TEST_ASSERT_EQUAL(3, parseStationBoard(doc, "", out, 3));
  TEST_ASSERT_TRUE(seen > 3);  // counts all of them
}
void test_delay_early() {
  Departure d{};
  d.plan = 100;
  d.real = 98;
  TEST_ASSERT_EQUAL(0, delayMin(d));
}
void test_delay_seconds() {  // only full minutes count as late
  Departure d{};
  d.plan = 1000, d.real = 1059;
  TEST_ASSERT_EQUAL(0, delayMin(d));
  d.real = 1060;
  TEST_ASSERT_EQUAL(1, delayMin(d));
}
void test_sort() {
  Departure d[3]{};
  d[0].plan = 10; d[0].real = -1;
  d[1].plan = 5;  d[1].real = 12;
  d[2].plan = 8;  d[2].real = 8;
  sortDepartures(d, 3);
  TEST_ASSERT_EQUAL(8, effective(d[0]));
  TEST_ASSERT_EQUAL(10, effective(d[1]));
  TEST_ASSERT_EQUAL(12, effective(d[2]));
}
void test_uniqueLines() {
  loadFixture();
  Departure out[20];
  int n = parseStationBoard(doc, "", out, 20);
  LineInfo lines[20];
  int u = uniqueLines(out, n, lines, 20);
  TEST_ASSERT_TRUE(u >= 6);
  std::set<std::string> seen;
  int i11 = -1, i62 = -1;
  for (int i = 0; i < u; i++) {
    TEST_ASSERT_TRUE(seen.insert(lines[i].name).second);
    if (!strcmp(lines[i].name, "11")) i11 = i;
    if (!strcmp(lines[i].name, "62")) i62 = i;
  }
  TEST_ASSERT_TRUE(i11 >= 0 && i62 > i11);
}

void test_parse_longLineName() {
  Departure out[2];
  loadJson(R"({"svcResL":[{"err":"OK","res":{"common":{"prodL":[{"name":"SEV RB73"},{"name":"SEVRE70X"}]},"jnyL":[
    {"prodX":0,"dirTxt":"A","date":"20261124","stbStop":{"dTimeS":"120000"}},
    {"prodX":1,"dirTxt":"B","date":"20261124","stbStop":{"dTimeS":"121000"}}]}}]})");
  TEST_ASSERT_EQUAL(2, parseStationBoard(doc, "", out, 2));
  TEST_ASSERT_EQUAL_STRING("SEV RB73", out[0].line);
  TEST_ASSERT_EQUAL_STRING("SEVRE70X", out[1].line);
  TEST_ASSERT_EQUAL(1, parseStationBoard(doc, "SEV RB73", out, 2));
}
void test_makeRoom() {  // 10 min to walk: what is too soon gives way to what can still be reached
  Departure d[3]{};
  int n = 2;
  for (int i = 0; i < 3; i++) d[i].plan = 100 * (i + 1), d[i].real = -1;
  TEST_ASSERT_TRUE(makeRoom(d, n, 3, 0));
  TEST_ASSERT_EQUAL(2, n);
  n = 3;
  TEST_ASSERT_FALSE(makeRoom(d, n, 3, 0));
  TEST_ASSERT_FALSE(makeRoom(d, n, 3, 100));
  TEST_ASSERT_TRUE(makeRoom(d, n, 3, 250));
  TEST_ASSERT_EQUAL(2, n);
  TEST_ASSERT_EQUAL(200, d[0].plan);
  TEST_ASSERT_EQUAL(300, d[1].plan);
}

void test_parse_vbb() {  // BVG lines via VBB HAFAS: names without "Bus " prefix
  loadFixture("test/fixtures/stationboard_vbb_alexanderplatz.json");
  Departure out[10];
  TEST_ASSERT_EQUAL(8, parseStationBoard(doc, "", out, 10));
  TEST_ASSERT_EQUAL(2, parseStationBoard(doc, "M4", out, 10));
  TEST_ASSERT_EQUAL_STRING("Falkenberg", out[1].dest);
  TEST_ASSERT_EQUAL(-1, out[1].real);  // no realtime
  TEST_ASSERT_EQUAL(1, parseStationBoard(doc, "300", out, 10));
  TEST_ASSERT_EQUAL(1, parseStationBoard(doc, "S5", out, 10));
  TEST_ASSERT_EQUAL(1, delayMin(out[0]));
}
static void checkHide(const char* in, const char* csv, const char* want) {
  char s[40];
  strcpy(s, in);
  hideWords(s, csv);
  TEST_ASSERT_EQUAL_STRING(want, s);
}
void test_hideWords() {
  checkHide("Bochum Blankensteiner Str.", "Bochum", "Blankensteiner Str.");
  checkHide("Chemnitz, Yorckgebiet", "chemnitz", "Yorckgebiet");
  checkHide("Castrop-Rauxel Münsterplatz", " Castrop-Rauxel ", "Münsterplatz");
  checkHide("Bochum Hbf über Hiltrop", "Kiel, Bochum", "Hbf über Hiltrop");
  checkHide("Bochumer Str.", "Bochum", "Bochumer Str.");  // only whole words
  checkHide("Bochum", "Bochum", "Bochum");                // never empty
  checkHide("Kiel Hbf", "", "Kiel Hbf");
  checkHide("Hbf Kiel", "Kiel", "Hbf");
  checkHide("Söllingen (b. Karlsruhe)", "Karlsruhe", "Söllingen");
  checkHide("Westerland(Sylt) ZOB", "Sylt", "Westerland ZOB");
  checkHide("Rathaus (Karlsruhe Nord)", "Karlsruhe", "Rathaus (Nord)");
  checkHide("Rathaus (Nord Karlsruhe)", "Karlsruhe", "Rathaus (Nord)");
  checkHide("(Kiel)", "Kiel", "(Kiel)");
  checkHide("Schenefeld(b Hamburg) Aneken", "Hamburg", "Schenefeld Aneken");  // whole bracket goes
  checkHide("Wedel(Holstein)", "Hamburg", "Wedel(Holstein)");
  checkHide("Hamburg Airport (Flughafen)", "Hamburg", "Airport (Flughafen)");
  checkHide("Hamburg-Neugraben", "Hamburg", "Neugraben");
}
void test_tracks() {
  TEST_ASSERT_EQUAL(0, trackId("", ""));
  TEST_ASSERT_TRUE(trackId("a", "1") != trackId("b", "1"));  // two stations of a town, both have a platform 1
  TEST_ASSERT_TRUE(trackId("a", "1") != trackId("a", "2"));
  TEST_ASSERT_TRUE(trackId("a1", "") != trackId("a", "1"));
  Departure d[24] = {};
  auto set = [&](int i, const char* line, const char* dest, const char* platform) {
    strcpy(d[i].line, line), strcpy(d[i].dest, dest), strcpy(d[i].platform, platform), d[i].track = trackId("x", platform);
  };
  set(0, "2", "Nord", "10"), set(1, "3", "Süd", "2"), set(2, "2", "Nord", "10"), set(3, "4", "Süd", "2"), set(4, "9", "West", "");
  TrackInfo t[3];
  TEST_ASSERT_EQUAL(3, uniqueTracks(d, 5, t, 3));
  TEST_ASSERT_EQUAL_STRING("", d[t[0].trips[0]].platform);  // sorted by number, not by letter
  TEST_ASSERT_EQUAL_STRING("2", d[t[1].trips[0]].platform);
  TEST_ASSERT_EQUAL(2, t[1].n);
  TEST_ASSERT_EQUAL(1, t[2].n);  // the same trip counts once
  TEST_ASSERT_EQUAL(1, uniqueTracks(d, 5, t, 1));
  for (int i = 0; i < 24; i++) {
    char dest[8];
    snprintf(dest, sizeof dest, "Ziel%d", i);
    set(i, "1", dest, "1");
  }
  TEST_ASSERT_EQUAL(1, uniqueTracks(d, 24, t, 3));
  TEST_ASSERT_EQUAL(10, t[0].n);  // enough to recognize the direction
}
void test_hafas_platform() {
  const char* d = R"({"svcResL":[{"err":"OK","res":{"common":{"locL":[{"extId":"900100003"},{"extId":"900100703"}],"opL":[{"name":"Berliner Verkehrsbetriebe"}],
    "prodL":[{"name":"U2","oprX":0,"prodCtx":{"catOutL":"U       "}},{"name":"Bus 200","prodCtx":{"catOutL":"Bus"}}]},"jnyL":[
    {"prodX":0,"dirTxt":"Pankow","dirFlg":"1","date":"20261224","stbStop":{"locX":1,"dTimeS":"190000","dPltfS":{"type":"PL","txt":"2"}}},
    {"prodX":1,"dirTxt":"Zoo","dirFlg":"2","date":"20261224","stbStop":{"locX":0,"dTimeS":"190100","dPlatfS":"Pos. 1"}},
    {"prodX":1,"dirTxt":"Nirgends","date":"20261224","stbStop":{"dTimeS":"190200"}}]}}]})";
  Departure out[4];
  TEST_ASSERT_EQUAL(3, parseStationBoard(d, "", out, 4));
  TEST_ASSERT_TRUE(Kind::METRO == out[0].kind && out[0].op && Kind::BUS == out[1].kind && !out[1].op);
  TEST_ASSERT_EQUAL_STRING("2", out[0].platform);
  TEST_ASSERT_EQUAL_STRING("Pos. 1", out[1].platform);
  TEST_ASSERT_EQUAL(trackId("900100703", "2"), out[0].track);
  TEST_ASSERT_EQUAL(0, out[2].track);
  const uint32_t tracks[] = {trackId("900100003", "Pos. 1"), 5};
  TEST_ASSERT_EQUAL(1, parseStationBoard(d, Wanted("", tracks, 2), out, 4));
  TEST_ASSERT_EQUAL_STRING("Zoo", out[0].dest);
}
void test_hamburg() {  // names as NAH.SH sends them, December 2026
  const char* d = R"({"svcResL":[{"err":"OK","res":{"common":{"locL":[],"opL":[{"name":"HADAG Seetouristik und Fährdienst AG"},{"name":"Verkehrsbetriebe Hamburg-Holstein GmbH"}],
    "prodL":[{"name":"Fäh 62","oprX":0,"prodCtx":{"catOutL":"Fähre   "}},{"name":"Bus 186","oprX":1,"prodCtx":{"catOutL":"Niederflur"}},{"name":"Fähre","prodCtx":{"catOutL":"Fähre"}}]},"jnyL":[
    {"prodX":0,"dirTxt":"Finkenwerder","date":"20261228","stbStop":{"dTimeS":"120000"}},
    {"prodX":1,"dirTxt":"U S  Elbbrücken","date":"20261228","stbStop":{"dTimeS":"120100"}},
    {"prodX":2,"dirTxt":"Laboe","date":"20261228","stbStop":{"dTimeS":"120200"}}]}}]})";
  Departure out[4];
  TEST_ASSERT_EQUAL(3, parseStationBoard(d, "", out, 4));
  TEST_ASSERT_EQUAL_STRING("62", out[0].line);
  TEST_ASSERT_TRUE(Kind::FERRY == out[0].kind);
  TEST_ASSERT_EQUAL_STRING("186", out[1].line);
  TEST_ASSERT_TRUE(Kind::BUS == out[1].kind && out[1].op);
  TEST_ASSERT_EQUAL_STRING("U S Elbbrücken", out[1].dest);
  TEST_ASSERT_EQUAL_STRING("Fähre", out[2].line);  // Kiel: no number
}
int main() {
  UNITY_BEGIN();
  RUN_TEST(test_parse_longLineName);
  RUN_TEST(test_makeRoom);
  RUN_TEST(test_clock);
  RUN_TEST(test_summertime);
  RUN_TEST(test_hafas_time);
  RUN_TEST(test_delay_seconds);
  RUN_TEST(test_lineAllowed_empty);
  RUN_TEST(test_lineAllowed_exactToken);
  RUN_TEST(test_lineAllowed_direction);
  RUN_TEST(test_parse_direction);
  RUN_TEST(test_parse_fixture_all);
  RUN_TEST(test_parse_lineStrip);
  RUN_TEST(test_parse_noRealtime);
  RUN_TEST(test_parse_filter);
  RUN_TEST(test_parse_cancelled);
  RUN_TEST(test_parse_error);
  RUN_TEST(test_parse_emptyList);
  RUN_TEST(test_parse_maxRespected);
  RUN_TEST(test_delay_early);
  RUN_TEST(test_sort);
  RUN_TEST(test_uniqueLines);
  RUN_TEST(test_hideWords);
  RUN_TEST(test_parse_vbb);
  RUN_TEST(test_tracks);
  RUN_TEST(test_hafas_platform);
  RUN_TEST(test_hamburg);
  RUN_TEST(test_parse_cut_off);
  RUN_TEST(test_common_any_order);
  return UNITY_END();
}
