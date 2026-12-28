#include <unity.h>
#include <cstring>
#include <string>
#include "settings.h"
#include "vehicles.h"

void setUp() {}
void tearDown() {}

static char buf[SETTINGS_JSON_LEN];

void test_roundtrip() {
  Settings s{};
  s.count = 2;
  strcpy(s.stops[0].lid, "A=1@O=Kiel Dreiecksplatz@L=9049014@");
  strcpy(s.stops[0].name, "Kiel Dreiecksplatz");
  strcpy(s.stops[0].lines, "81,62");
  strcpy(s.stops[1].lid, "A=1@O=Kiel Reventloubrücke@");
  strcpy(s.stops[1].name, "Reventloubrücke");
  TEST_ASSERT_TRUE(settingsToJson(s, buf, sizeof buf) > 0);
  Settings r{};
  TEST_ASSERT_TRUE(settingsFromJson(buf, r));
  TEST_ASSERT_EQUAL(2, r.count);
  TEST_ASSERT_EQUAL_STRING(s.stops[0].lid, r.stops[0].lid);
  TEST_ASSERT_EQUAL_STRING("Kiel Dreiecksplatz", r.stops[0].name);
  TEST_ASSERT_EQUAL_STRING("81,62", r.stops[0].lines);
  TEST_ASSERT_EQUAL_STRING("Reventloubrücke", r.stops[1].name);
}
void test_emptyLines() {
  Settings s{};
  s.count = 1;
  strcpy(s.stops[0].lid, "x");
  settingsToJson(s, buf, sizeof buf);
  TEST_ASSERT_NOT_NULL(strstr(buf, "\"lines\":[]"));
  Settings r{};
  TEST_ASSERT_TRUE(settingsFromJson(R"({"stops":[{"lid":"x","name":"n","lines":[]}]})", r));
  TEST_ASSERT_EQUAL_STRING("", r.stops[0].lines);
}
void test_maxStops() {
  std::string j = "{\"stops\":[";
  for (int i = 0; i < 6; i++) j += std::string(i ? "," : "") + "{\"lid\":\"l" + std::to_string(i) + "\",\"name\":\"n\",\"lines\":[]}";
  j += "]}";
  Settings r{};
  TEST_ASSERT_TRUE(settingsFromJson(j.c_str(), r));
  TEST_ASSERT_EQUAL(MAX_STOPS, r.count);
}
void test_truncate() {
  std::string j = "{\"stops\":[{\"lid\":\"" + std::string(300, 'L') + "\",\"name\":\"" + std::string(200, 'N') + "\",\"lines\":[]}]}";
  Settings r{};
  TEST_ASSERT_TRUE(settingsFromJson(j.c_str(), r));
  TEST_ASSERT_EQUAL(0, r.count);  // a cut stop id would never return departures
  TEST_ASSERT_TRUE(settingsFromJson(("{\"stops\":[{\"lid\":\"x\",\"name\":\"" + std::string(200, 'N') + "\"}]}").c_str(), r));
  TEST_ASSERT_EQUAL(47, strlen(r.stops[0].name));
}
void test_tooManyLines() {
  std::string j = "{\"stops\":[{\"lid\":\"x\",\"name\":\"n\",\"lines\":[";
  for (int i = 0; i < 100; i++) j += std::string(i ? "," : "") + "\"" + std::to_string(100 + i) + "\"";
  j += "]}]}";
  Settings r{};
  TEST_ASSERT_TRUE(settingsFromJson(j.c_str(), r));
  const char* l = r.stops[0].lines;
  size_t n = strlen(l);
  TEST_ASSERT_TRUE(n < sizeof r.stops[0].lines && n > 0);
  TEST_ASSERT_NOT_EQUAL(',', l[n - 1]);
  TEST_ASSERT_EQUAL(0, (n + 1) % 4);  // only whole 3-digit entries "100,101,..."
}
void test_fullSettingsFit() {  // everything ticked at 4 stops survives saving and fits the buffer
  Settings s{};
  s.count = MAX_STOPS;
  for (Stop& st : s.stops) {
    memset(st.lid, 'x', sizeof st.lid - 1);
    memset(st.name, 'n', sizeof st.name - 1);
    for (size_t i = 0; i < sizeof st.lines - 1; i++) st.lines[i] = i % 2 ? ',' : '1';
  }
  for (Stop& st : s.stops) st.walk = MAX_WALK_MIN, st.color = COLOR_SET | 0xABCDEF, st.all = true, st.trackCount = MAX_TRACKS;
  memset(s.hide, 'h', sizeof s.hide - 1);
  memset(s.look.title, 't', sizeof s.look.title - 1);
  strcpy(s.look.design, "cvag-chemnitz");
  s.look.nightFrom = s.look.nightTo = 1439;
  s.look.colorCount = MAX_LINE_COLORS;
  for (int i = 0; i < MAX_LINE_COLORS; i++) snprintf(s.look.colors[i].line, LINE_LEN, "LINIE %05d", i), s.look.colors[i].color = COLOR_SET | i;
  s.look.carCount = MAX_LINE_CARS;
  for (int i = 0; i < MAX_LINE_CARS; i++) snprintf(s.look.cars[i].line, LINE_LEN, "WAGEN %05d", i), s.look.cars[i].car = carIndex("schwebebahn");
  static_assert(CORE_JSON_LEN <= 4000 && LOOK_JSON_LEN <= 4000, "limit of an NVS string");
  TEST_ASSERT_TRUE(coreToJson(s, buf, CORE_JSON_LEN) > 0);
  TEST_ASSERT_TRUE(lookToJson(s, buf, LOOK_JSON_LEN) > 0);
  TEST_ASSERT_TRUE(settingsToJson(s, buf, sizeof buf) > 0);
  Settings r{};
  TEST_ASSERT_TRUE(settingsFromJson(buf, r));
  TEST_ASSERT_EQUAL(MAX_LINE_COLORS, r.look.colorCount);
  TEST_ASSERT_EQUAL_STRING("LINIE 00031", r.look.colors[31].line);
  TEST_ASSERT_EQUAL_STRING(s.stops[3].lines, r.stops[3].lines);
  TEST_ASSERT_EQUAL(MAX_TRACKS, r.stops[3].trackCount);
  TEST_ASSERT_EQUAL(MAX_LINE_CARS, r.look.carCount);
}
void test_all_departures() {
  Settings s{};
  TEST_ASSERT_TRUE(settingsFromJson(R"({"stops":[{"lid":"a","all":true},{"lid":"b","lines":["3"],"all":["0000002a","ffffffff",7]},{"lid":"c","lines":["3"],"all":false},{"lid":"d","all":[]}]})", s));
  TEST_ASSERT_TRUE(s.stops[0].all && !s.stops[0].trackCount && stopActive(s.stops[0]));
  TEST_ASSERT_TRUE(s.stops[1].all);
  TEST_ASSERT_EQUAL(2, s.stops[1].trackCount);
  TEST_ASSERT_EQUAL_HEX32(0xffffffff, s.stops[1].tracks[1]);
  TEST_ASSERT_EQUAL_STRING("3", s.stops[1].lines);  // the ticked lines wait for the way back
  TEST_ASSERT_EQUAL_STRING("", wantedAt(s.stops[1]).lines);
  TEST_ASSERT_EQUAL_STRING("3", wantedAt(s.stops[2]).lines);
  TEST_ASSERT_FALSE(s.stops[3].all || stopActive(s.stops[3]));
  settingsToJson(s, buf, sizeof buf);
  Settings r{};
  TEST_ASSERT_TRUE(settingsFromJson(buf, r));
  for (int i = 0; i < 4; i++) TEST_ASSERT_TRUE(sameChoice(s.stops[i], r.stops[i]));
  TEST_ASSERT_FALSE(sameChoice(s.stops[0], s.stops[1]));
  strcpy(r.stops[1].lines, "5");
  TEST_ASSERT_TRUE(sameChoice(s.stops[1], r.stops[1]));  // doesn't matter while everything is shown
  r.stops[1].tracks[0]++;
  TEST_ASSERT_FALSE(sameChoice(s.stops[1], r.stops[1]));
}
void test_animations() {  // on by default, also with settings from before
  Look l;
  TEST_ASSERT_TRUE(lookFromJson("{}", l));
  TEST_ASSERT_TRUE(l.smooth && l.train && l.scroll && !l.carCount);
  TEST_ASSERT_TRUE(lookFromJson(R"({"smooth":false,"train":false,"scroll":false,"cars":{"S2":"gt8n","3":"rakete","":"ice"}})", l));
  TEST_ASSERT_FALSE(l.smooth || l.train || l.scroll);
  TEST_ASSERT_EQUAL(1, l.carCount);
  Settings s{};
  s.look = l;
  lookToJson(s, buf, sizeof buf);
  Look r;
  TEST_ASSERT_TRUE(lookFromJson(buf, r));
  TEST_ASSERT_FALSE(r.smooth || r.train || r.scroll);
  TEST_ASSERT_EQUAL_STRING("S2", r.cars[0].line);
  TEST_ASSERT_EQUAL(carIndex("gt8n"), r.cars[0].car);
}
void test_direction() {  // also on the longest possible line name
  Settings r{};
  TEST_ASSERT_TRUE(settingsFromJson(R"({"stops":[{"lid":"x","lines":["81","SEV RB73 12>H"]}]})", r));
  TEST_ASSERT_EQUAL_STRING("81,SEV RB73 12>H", r.stops[0].lines);
}
void test_brokenJson() {
  Settings r{};
  r.count = 3;
  TEST_ASSERT_FALSE(settingsFromJson("{oops", r));
  TEST_ASSERT_EQUAL(3, r.count);
}
void test_missingLid() {
  Settings r{};
  TEST_ASSERT_TRUE(settingsFromJson(R"({"stops":[{"name":"a"},{"lid":"b","name":"b"}]})", r));
  TEST_ASSERT_EQUAL(1, r.count);
  TEST_ASSERT_EQUAL_STRING("b", r.stops[0].lid);
}
void test_utf8Truncate() {
  std::string name = std::string(46, 'a') + "ü";  // ü would straddle byte 47
  std::string j = "{\"stops\":[{\"lid\":\"x\",\"name\":\"" + name + "\"}]}";
  Settings r{};
  TEST_ASSERT_TRUE(settingsFromJson(j.c_str(), r));
  TEST_ASSERT_EQUAL(46, strlen(r.stops[0].name));
}

void test_overlongLineTokenDropped() {
  Settings r{};
  TEST_ASSERT_TRUE(settingsFromJson(R"({"stops":[{"lid":"x","lines":["SEV RB73","ABCDEFGHIJKLMNOP","81"]}]})", r));
  TEST_ASSERT_EQUAL_STRING("SEV RB73,81", r.stops[0].lines);
}

void test_provider_roundtrip() {
  Settings s{};
  strcpy(s.provider, "cvag-chemnitz");
  settingsToJson(s, buf, sizeof buf);
  Settings r{};
  TEST_ASSERT_TRUE(settingsFromJson(buf, r));
  TEST_ASSERT_EQUAL_STRING("cvag-chemnitz", r.provider);
}
void test_provider_missing() {
  Settings r{};
  TEST_ASSERT_TRUE(settingsFromJson(R"({"stops":[]})", r));
  TEST_ASSERT_EQUAL_STRING("kvg-kiel", r.provider);
}
void test_provider_unknown() {
  Settings r{};
  TEST_ASSERT_TRUE(settingsFromJson(R"({"provider":"xyz","stops":[]})", r));
  TEST_ASSERT_EQUAL_STRING("kvg-kiel", r.provider);
}

void test_hide() {
  Settings r{};
  TEST_ASSERT_TRUE(settingsFromJson(R"({"stops":[],"hide":["Bochum","","a,b","Chemnitz,"]})", r));
  TEST_ASSERT_EQUAL_STRING("Bochum", r.hide);
  TEST_ASSERT_TRUE(settingsFromJson(R"({"stops":[],"hide":["Bochum","Kiel"]})", r));
  TEST_ASSERT_EQUAL_STRING("Bochum,Kiel", r.hide);
  char buf[512];
  settingsToJson(r, buf, sizeof buf);
  TEST_ASSERT_NOT_NULL(strstr(buf, "\"hide\":[\"Bochum\",\"Kiel\"]"));
  TEST_ASSERT_TRUE(settingsFromJson(R"({"stops":[]})", r));  // old saved settings
  TEST_ASSERT_EQUAL_STRING("", r.hide);
}
void test_invert() {
  Settings r{};
  TEST_ASSERT_TRUE(settingsFromJson(R"({"stops":[],"invert":true})", r));
  TEST_ASSERT_TRUE(r.invert);
  char buf[512];
  settingsToJson(r, buf, sizeof buf);
  TEST_ASSERT_NOT_NULL(strstr(buf, "\"invert\":true"));
  TEST_ASSERT_TRUE(settingsFromJson(R"({"stops":[]})", r));  // old saved settings
  TEST_ASSERT_FALSE(r.invert);
}
void test_walk_and_colors() {
  Settings r{};
  TEST_ASSERT_TRUE(settingsFromJson(R"({"stops":[{"lid":"x","walk":7,"color":"#000000"},{"lid":"y","walk":999,"color":"rot"},{"lid":"z","walk":-3}]})", r));
  TEST_ASSERT_EQUAL(7, r.stops[0].walk);
  TEST_ASSERT_EQUAL_HEX32(COLOR_SET, r.stops[0].color);  // black is a color, not "none"
  TEST_ASSERT_EQUAL(MAX_WALK_MIN, r.stops[1].walk);
  TEST_ASSERT_EQUAL(0, r.stops[1].color);
  TEST_ASSERT_EQUAL(0, r.stops[2].walk);
  settingsToJson(r, buf, sizeof buf);
  TEST_ASSERT_NOT_NULL(strstr(buf, "\"color\":\"#000000\""));
}
void test_look() {
  Settings r{};
  TEST_ASSERT_TRUE(settingsFromJson(R"({"stops":[],"look":{"design":"bvg","mode":"auto","level":9,"night":true,"nightFrom":1380,"nightTo":330,"nightLevel":0,
    "rows":99,"text":4,"lineW":5,"minW":0,"badges":false,"title":"Küche","colors":{"3":"#112233","S 1":"#FFffFF","bad":"#12","LINIENNAME ZU LANG":"#112233"}}})", r));
  TEST_ASSERT_EQUAL_STRING("bvg", r.look.design);
  TEST_ASSERT_TRUE(r.look.mode == Mode::AUTO);
  TEST_ASSERT_EQUAL(BRIGHT_LEVELS, r.look.level);
  TEST_ASSERT_EQUAL(0, r.look.nightLevel);
  TEST_ASSERT_EQUAL(8, r.look.rows);
  TEST_ASSERT_EQUAL(24, r.look.lineW);
  TEST_ASSERT_EQUAL(0, r.look.minW);
  TEST_ASSERT_FALSE(r.look.badges);
  TEST_ASSERT_TRUE(r.look.head);
  TEST_ASSERT_EQUAL(2, r.look.colorCount);
  static char again[SETTINGS_JSON_LEN];
  settingsToJson(r, buf, sizeof buf);
  Settings t{};
  TEST_ASSERT_TRUE(settingsFromJson(buf, t));
  settingsToJson(t, again, sizeof again);
  TEST_ASSERT_EQUAL_STRING(buf, again);
}
void test_look_kept_or_default() {  // settings of version 1.20 have no look
  Settings r{};
  TEST_ASSERT_TRUE(settingsFromJson(R"({"stops":[]})", r));
  TEST_ASSERT_EQUAL(5, r.look.rows);
  TEST_ASSERT_TRUE(r.look.badges);
  r.look.rows = 7;
  TEST_ASSERT_TRUE(settingsFromJson(R"({"stops":[],"invert":true})", r));  // an old page doesn't send it: keep
  TEST_ASSERT_EQUAL(7, r.look.rows);
  TEST_ASSERT_TRUE(settingsFromJson(R"({"stops":[],"look":{"design":"gibtsnicht","mode":7,"rows":"x"}})", r));
  TEST_ASSERT_EQUAL_STRING("", r.look.design);
  TEST_ASSERT_TRUE(settingsFromJson(R"({"stops":[],"look":{"design":"bogestra"}})", r));
  TEST_ASSERT_EQUAL_STRING("vrr", r.look.design);  // its name up to 1.26
  TEST_ASSERT_EQUAL(5, r.look.rows);
}
void test_not_an_object() {
  Settings r{};
  r.count = 2;
  TEST_ASSERT_FALSE(settingsFromJson("[]", r));
  TEST_ASSERT_FALSE(settingsFromJson("", r));
  TEST_ASSERT_FALSE(settingsFromJson("null", r));
  TEST_ASSERT_EQUAL(2, r.count);
}
void test_buffer_too_small() {  // no half JSON
  Settings s{};
  char tiny[20];
  TEST_ASSERT_EQUAL(0, settingsToJson(s, tiny, sizeof tiny));
}
void test_night() {
  Look l;
  TEST_ASSERT_FALSE(nightActive(l, 0));
  l.night = true;  // 22:00-06:00
  TEST_ASSERT_TRUE(nightActive(l, 22 * 60));
  TEST_ASSERT_TRUE(nightActive(l, 0));
  TEST_ASSERT_TRUE(nightActive(l, 6 * 60 - 1));
  TEST_ASSERT_FALSE(nightActive(l, 6 * 60));
  TEST_ASSERT_FALSE(nightActive(l, 12 * 60));
  l.nightFrom = 60, l.nightTo = 300;  // within one day
  TEST_ASSERT_FALSE(nightActive(l, 59));
  TEST_ASSERT_TRUE(nightActive(l, 60));
  TEST_ASSERT_FALSE(nightActive(l, 300));
  l.nightTo = l.nightFrom;
  TEST_ASSERT_FALSE(nightActive(l, 60));
  TEST_ASSERT_FALSE(darkActive(l, true));
  l.mode = Mode::AUTO;
  TEST_ASSERT_TRUE(darkActive(l, true));
  TEST_ASSERT_FALSE(darkActive(l, false));
  l.mode = Mode::DARK;
  TEST_ASSERT_TRUE(darkActive(l, false));
}
void test_night_of_upstream() {  // saved by version 1.20 of FelixGaebler/busanzeige
  Settings r{};
  TEST_ASSERT_TRUE(settingsFromJson(R"({"stops":[],"night":{"on":true,"from":"23:15","to":"6:30"}})", r));
  TEST_ASSERT_TRUE(r.look.night);
  TEST_ASSERT_EQUAL(23 * 60 + 15, r.look.nightFrom);
  TEST_ASSERT_EQUAL(6 * 60 + 30, r.look.nightTo);
  TEST_ASSERT_EQUAL(1, r.look.nightLevel);
  TEST_ASSERT_TRUE(settingsFromJson(R"({"stops":[],"night":{"on":true,"from":"24:00","to":"7:60x"}})", r));
  TEST_ASSERT_EQUAL(22 * 60, r.look.nightFrom);  // invalid times fall back
  TEST_ASSERT_EQUAL(6 * 60, r.look.nightTo);
  TEST_ASSERT_TRUE(settingsFromJson(R"({"stops":[],"night":{"on":true},"look":{"night":false}})", r));
  TEST_ASSERT_FALSE(r.look.night);  // the own format wins
}
int main() {
  UNITY_BEGIN();
  RUN_TEST(test_provider_roundtrip);
  RUN_TEST(test_provider_missing);
  RUN_TEST(test_provider_unknown);
  RUN_TEST(test_overlongLineTokenDropped);
  RUN_TEST(test_roundtrip);
  RUN_TEST(test_emptyLines);
  RUN_TEST(test_maxStops);
  RUN_TEST(test_truncate);
  RUN_TEST(test_tooManyLines);
  RUN_TEST(test_fullSettingsFit);
  RUN_TEST(test_direction);
  RUN_TEST(test_brokenJson);
  RUN_TEST(test_missingLid);
  RUN_TEST(test_utf8Truncate);
  RUN_TEST(test_hide);
  RUN_TEST(test_invert);
  RUN_TEST(test_walk_and_colors);
  RUN_TEST(test_look);
  RUN_TEST(test_look_kept_or_default);
  RUN_TEST(test_not_an_object);
  RUN_TEST(test_buffer_too_small);
  RUN_TEST(test_night);
  RUN_TEST(test_night_of_upstream);
  RUN_TEST(test_all_departures);
  RUN_TEST(test_animations);
  return UNITY_END();
}
