#include <unity.h>
#include <cstring>
#include "board.h"
#include "providers.h"
#include "dotfont.h"
#include "themes.h"
#include "vehicles.h"

void setUp() {}
void tearDown() {}

static const Secs NOW = utcSecs(2026, 12, 24, 15, 0, 0);
static Settings s;
static Board b;

static Departure dep(int secsFromNow, int stop = 0, bool live = true) {
  Departure d{};
  strcpy(d.line, "3");
  strcpy(d.dest, "Rintheim");
  d.plan = NOW + secsFromNow, d.real = live ? d.plan : -1, d.stop = stop;
  return d;
}
static void reset(int stops = 1) {
  s = Settings{};
  s.count = stops;
  for (int i = 0; i < stops; i++) strcpy(s.stops[i].lines, "3"), strcpy(s.stops[i].name, "Karlsruhe, Marktplatz");
  memset(&b, 0, sizeof b);
}

void test_minutes() {
  reset();
  Departure d[] = {dep(-30), dep(-20), dep(59), dep(60), dep(119), dep(120, 0, false), dep(3599), dep(3600)};
  s.look.rows = 8;
  TEST_ASSERT_EQUAL(6, fillRows(b, d, 8, s, NOW, 0));  // -20 s is already leaving with its vehicle
  s.look.train = false;
  TEST_ASSERT_EQUAL(7, fillRows(b, d, 8, s, NOW, 0));  // the first one is gone
  TEST_ASSERT_EQUAL_STRING("jetzt", b.rows[0].mins);
  TEST_ASSERT_EQUAL_STRING("jetzt", b.rows[1].mins);
  TEST_ASSERT_EQUAL_STRING("1", b.rows[2].mins);
  TEST_ASSERT_EQUAL_STRING("1", b.rows[3].mins);
  TEST_ASSERT_EQUAL_STRING("2", b.rows[4].mins);
  TEST_ASSERT_TRUE(b.rows[3].flags & ROW_LIVE);
  TEST_ASSERT_FALSE(b.rows[4].flags & ROW_LIVE);
  TEST_ASSERT_EQUAL_STRING("59", b.rows[5].mins);
  TEST_ASSERT_EQUAL_STRING("17:00", b.rows[6].mins);  // local time from one hour on
}
void test_delay_and_cancelled() {
  reset();
  Departure d[] = {dep(300), dep(400)};
  d[0].plan -= 180;
  d[1].cancelled = true;
  fillRows(b, d, 2, s, NOW, 0);
  TEST_ASSERT_EQUAL_STRING("+3", b.rows[0].mark);
  TEST_ASSERT_EQUAL_STRING("fällt aus", b.rows[1].mins);
  TEST_ASSERT_TRUE(b.rows[1].flags & ROW_CANCELLED);
}
void test_walk() {  // 5 min to walk: gone, leave now, leave now, later; the other stop is at the door
  reset(2);
  s.stops[0].walk = 5;
  Departure d[] = {dep(100, 1), dep(299), dep(300), dep(419), dep(420)};
  TEST_ASSERT_EQUAL(4, fillRows(b, d, 5, s, NOW, 0));
  TEST_ASSERT_EQUAL(1, b.rows[0].stop);
  TEST_ASSERT_FALSE(b.rows[0].flags & ROW_GO);
  TEST_ASSERT_TRUE(b.rows[1].flags & ROW_GO);
  TEST_ASSERT_TRUE(b.rows[2].flags & ROW_GO);
  TEST_ASSERT_FALSE(b.rows[3].flags & ROW_GO);
  s.look.showMissed = true;
  TEST_ASSERT_EQUAL(5, fillRows(b, d, 5, s, NOW, 0));
  TEST_ASSERT_TRUE(b.rows[1].flags & ROW_MISSED);
}
void test_missed_leaves_room() {  // 20 min to walk, a tram every 2 min: one missed row, then the reachable ones
  reset();
  s.stops[0].walk = 20;
  s.look.showMissed = true;
  Departure d[20];
  for (int i = 0; i < 20; i++) d[i] = dep(120 * i + 30);
  TEST_ASSERT_EQUAL(11, fillRows(b, d, 20, s, NOW, 0));
  TEST_ASSERT_TRUE(b.rows[0].flags & ROW_MISSED);
  TEST_ASSERT_EQUAL_STRING("18", b.rows[0].mins);
  TEST_ASSERT_FALSE(b.rows[1].flags & ROW_MISSED);
  TEST_ASSERT_EQUAL_STRING("20", b.rows[1].mins);
}
void test_pages() {
  reset();
  Departure d[7];
  for (int i = 0; i < 7; i++) d[i] = dep(60 * (i + 1));
  TEST_ASSERT_EQUAL(7, fillRows(b, d, 7, s, NOW, 1));
  TEST_ASSERT_EQUAL(2, b.n);
  TEST_ASSERT_EQUAL_STRING("6", b.rows[0].mins);
  fillRows(b, d, 7, s, NOW, 2);
  TEST_ASSERT_EQUAL(0, b.n);
}
void test_title() {
  reset();
  fillTitle(b, s, berlinLocal(NOW));
  TEST_ASSERT_EQUAL_STRING("Marktplatz", b.title);
  TEST_ASSERT_EQUAL_STRING("16:00", b.clock);
  TEST_ASSERT_TRUE(b.festive);
  fillTitle(b, s, berlinLocal(NOW + 18 * 86400));  // January 11
  TEST_ASSERT_TRUE(b.festive);
  fillTitle(b, s, berlinLocal(NOW + 19 * 86400));
  TEST_ASSERT_FALSE(b.festive);
  reset(2);
  fillTitle(b, s, berlinLocal(NOW));
  TEST_ASSERT_EQUAL_STRING("Abfahrten", b.title);
  s.stops[1].lines[0] = 0;  // only stops with lines count
  fillTitle(b, s, berlinLocal(NOW));
  TEST_ASSERT_EQUAL_STRING("Marktplatz", b.title);
  strcpy(s.stops[0].name, "S+U Alexanderplatz Bhf (Berlin)");
  fillTitle(b, s, berlinLocal(NOW));
  TEST_ASSERT_EQUAL_STRING("S+U Alexanderplatz Bhf", b.title);
  strcpy(s.look.title, "Küche");
  fillTitle(b, s, berlinLocal(NOW));
  TEST_ASSERT_EQUAL_STRING("Küche", b.title);
}
static const char* shortened(const char* dest, const char* stop) {
  static char d[40];
  strcpy(d, dest);
  shortenDest(d, stop, s);
  return d;
}
void test_shorten() {
  reset();
  TEST_ASSERT_EQUAL_STRING("Europaplatz über Hbf", shortened("Karlsruhe Europaplatz über Hbf", "Karlsruhe, Marktplatz"));
  TEST_ASSERT_EQUAL_STRING("Messe", shortened("Erfurt, Messe", "Erfurt, Anger"));
  TEST_ASSERT_EQUAL_STRING("Erfurter Kreuz", shortened("Erfurter Kreuz", "Erfurt, Anger"));
  TEST_ASSERT_EQUAL_STRING("Karlsruhe", shortened("Karlsruhe", "Karlsruhe, Marktplatz"));  // never empty
  TEST_ASSERT_EQUAL_STRING("Kiel Hbf", shortened("Kiel Hbf", "Kiel Dreiecksplatz"));  // no city given
  strcpy(s.hide, "Hbf");
  s.look.shortCity = false;
  TEST_ASSERT_EQUAL_STRING("Karlsruhe", shortened("Karlsruhe Hbf", "Karlsruhe, Marktplatz"));
}
void test_poll() {
  TEST_ASSERT_EQUAL(15, pollSeconds(60, 1, 0, false));
  TEST_ASSERT_EQUAL(30, pollSeconds(3600, 1, 0, false));
  TEST_ASSERT_EQUAL(32, pollSeconds(60, 4, 0, false));
  TEST_ASSERT_EQUAL(60, pollSeconds(60, 1, 2, false));
  TEST_ASSERT_EQUAL(240, pollSeconds(60, 1, 50, false));
  TEST_ASSERT_EQUAL(300, pollSeconds(60, 1, 0, true));
}
void test_limit() {  // settles instead of jumping up and down
  TEST_ASSERT_EQUAL(80, nextLimit(40, 40, 3, 10));
  TEST_ASSERT_EQUAL(100, nextLimit(80, 80, 6, 10));
  TEST_ASSERT_EQUAL(40, nextLimit(40, 12, 3, 10));  // there simply aren't more
  int limit = 100;
  for (int i = 0; i < 10; i++) limit = nextLimit(limit, limit, limit, 10);
  TEST_ASSERT_EQUAL(limit, nextLimit(limit, limit, limit, 10));
  TEST_ASSERT_TRUE(limit >= 20 && limit < 30);
  TEST_ASSERT_EQUAL(26, nextLimit(40, 40, 20, 10));  // the cache holds 20, that is plenty: ask for less
  TEST_ASSERT_EQUAL(26, nextLimit(26, 26, 13, 10));
}
void test_themes() {
  for (int i = 0; i < providerCount(); i++) {
    TEST_ASSERT_TRUE_MESSAGE(themeExists(providerAt(i).id), providerAt(i).id);  // every network has its own design
    TEST_ASSERT_TRUE(strlen(providerAt(i).id) < sizeof(Look::design));
  }
  reset();
  strcpy(s.provider, "kvv");
  TEST_ASSERT_EQUAL_STRING("kvv", themeFor(s).id);
  TEST_ASSERT_EQUAL_HEX32(0x947139, lineColor(s, "3"));
  TEST_ASSERT_EQUAL_HEX32(0xa066aa, lineColor(s, "S 2"));
  TEST_ASSERT_EQUAL_HEX32(0x64717B, lineColor(s, "RE73"));
  TEST_ASSERT_EQUAL_HEX32(0xC30A37, lineColor(s, "999"));
  strcpy(s.look.design, "bvg");  // another design, still the lines of Karlsruhe
  TEST_ASSERT_EQUAL_STRING("bvg", themeFor(s).id);
  TEST_ASSERT_EQUAL_HEX32(0x947139, lineColor(s, "3"));
  TEST_ASSERT_EQUAL_HEX32(0x947139, officialColor("kvv", "3"));
  strcpy(s.look.design, "kvv-led");
  TEST_ASSERT_EQUAL_HEX32(0x947139, lineColor(s, "3"));
  TEST_ASSERT_FALSE(hasBadge(s, "3"));  // LED boards have none ...
  s.look.colorCount = 1;
  s.look.colors[0] = LineColor{"3", COLOR_SET | 0x123456};
  TEST_ASSERT_TRUE(hasBadge(s, "3"));  // ... except in a color of one's own
  TEST_ASSERT_FALSE(hasBadge(s, "4"));
  s.look.badges = false;
  TEST_ASSERT_FALSE(hasBadge(s, "3"));
  TEST_ASSERT_EQUAL_HEX32(0x123456, lineColor(s, "3"));
  TEST_ASSERT_EQUAL_HEX32(0x000000, textOn(0xffcb04));
  TEST_ASSERT_EQUAL_HEX32(0xFFFFFF, textOn(0xC30A37));
}
void test_designs() {
  for (int i = 0; i < themeCount(); i++) {
    const Theme& t = themeAt(i);
    TEST_ASSERT_TRUE_MESSAGE(strlen(t.id) < sizeof(Look::design), t.id);
    TEST_ASSERT_TRUE_MESSAGE(!t.heads[0] == !t.heads[1] && !t.heads[0] == !t.heads[2], t.id);  // all headings or none
    for (const char* w : t.when) TEST_ASSERT_NOT_NULL_MESSAGE(w, t.id);
    TEST_ASSERT_TRUE_MESSAGE(strlen(t.when[0]) + strlen(t.when[1]) < 12, t.id);
    for (const Palette* p : {&t.light, &t.dark}) {
      TEST_ASSERT_TRUE_MESSAGE(p->text != p->row1 && p->muted != p->row1 && p->go != p->row1 && p->headText != p->head, t.id);
      if (t.traits & DOT_HEAD) TEST_ASSERT_EQUAL_HEX32(p->row1, p->head);  // one large board
    }
  }
  reset();
  strcpy(s.provider, "kvv");
  TEST_ASSERT_EQUAL_HEX32(0xB00D30, accentOf(themeFor(s)));
  strcpy(s.look.design, "kvv-led");
  TEST_ASSERT_EQUAL_HEX32(0xC30A37, accentOf(themeFor(s)));  // the title bar is black, so buttons are red
  strcpy(s.look.design, "dvb-dresden");
  TEST_ASSERT_EQUAL_HEX32(0xFDC400, accentOf(themeFor(s)));
}
void test_screens_first() {
  auto isLed = [](const Theme& t) { return !strcmp(t.type, "LED-Tafel"); };
  for (int i = 0; i < themeCount(); i++) {
    const Theme& t = themeAt(i);
    TEST_ASSERT_TRUE_MESSAGE(*t.type && *t.where, t.id);
    if (!*t.net) continue;
    TEST_ASSERT_EQUAL_STRING_MESSAGE(t.net, providerById(t.net).id, t.id);
    if (!strcmp(t.id, t.net)) {
      for (int k = 0; k < i; k++) TEST_ASSERT_TRUE_MESSAGE(strcmp(themeAt(k).net, t.net), t.id);  // the default comes first
    } else if (!isLed(t)) {
      reset();
      strcpy(s.provider, t.net);
      TEST_ASSERT_FALSE_MESSAGE(isLed(themeFor(s)), t.net);  // where there is a screen, it is the default
    }
  }
  for (const char* net : {"hvv", "cvag-chemnitz", "dvb-dresden", "vvo", "vrr", "rsvg", "kvv", "bvg"}) {
    reset();
    strcpy(s.provider, net);
    TEST_ASSERT_FALSE_MESSAGE(isLed(themeFor(s)), net);
  }
}
void test_signs() {
  reset();
  strcpy(s.provider, "bvg");  // buses and trams have a sign, the plain number stands next to it
  TEST_ASSERT_TRUE(hasLogo(s, "M10", Kind::TRAM));
  TEST_ASSERT_TRUE(hasLogo(s, "100", Kind::BUS));
  TEST_ASSERT_FALSE(hasLogo(s, "U2", Kind::METRO));
  TEST_ASSERT_FALSE(hasLogo(s, "U2", Kind::OTHER));  // the feed doesn't always tell
  TEST_ASSERT_EQUAL(int(Kind::SBAHN), int(kindByName(Kind::OTHER, "S 41")));
  TEST_ASSERT_EQUAL(int(Kind::OTHER), int(kindByName(Kind::OTHER, "SB16")));
  TEST_ASSERT_EQUAL(int(Kind::BUS), int(kindByName(Kind::BUS, "S1")));
  s.look.colorCount = 1;
  s.look.colors[0] = LineColor{"100", COLOR_SET | 0x123456};
  TEST_ASSERT_FALSE(hasLogo(s, "100", Kind::BUS));  // a color of one's own fills the usual field
  TEST_ASSERT_TRUE(ownBadge(s, "100"));
  s.look.badges = false;
  TEST_ASSERT_FALSE(hasLogo(s, "M10", Kind::TRAM));
  reset();
  strcpy(s.provider, "cvag-chemnitz");
  s.look.badges = false;
  TEST_ASSERT_TRUE(hasBadge(s, "4"));  // there the box is part of the display
  TEST_ASSERT_FALSE(ownBadge(s, "4"));
  TEST_ASSERT_EQUAL_HEX32(0x1E962A, officialColor("hvv", "X35"));
  TEST_ASSERT_EQUAL_HEX32(0x000000, officialColor("hvv", "607"));
  TEST_ASSERT_EQUAL_HEX32(0xE2001A, officialColor("hvv", "6"));
  TEST_ASSERT_EQUAL_HEX32(0xE2001A, officialColor("hvv", "179"));
}
void test_dot_letters() {
  for (int bold = 0; bold < 2; bold++) {
    for (const char* p = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789.,:/()-+!\"'ÄÖÜäöüß"; const uint32_t c = nextLetter(p);) {
      const DotGlyph g = dotGlyph(c, bold);
      TEST_ASSERT_EQUAL(c, g.code);  // drawn, not replaced
      int all = 0;
      for (uint8_t r : g.rows) all |= r;
      TEST_ASSERT_TRUE(all && all < 1 << g.width);
      TEST_ASSERT_TRUE(all & 1 && all >> (g.width - 1));  // no empty columns at the edges
    }
  }
  TEST_ASSERT_EQUAL(dotGlyph('e', false).width, dotGlyph(0xE9, false).width);
  TEST_ASSERT_EQUAL_MEMORY(dotGlyph('e', false).rows, dotGlyph(0xE9, false).rows, DOT_ROWS);  // é
  TEST_ASSERT_EQUAL('-', dotGlyph(0x2013, false).code);
  TEST_ASSERT_EQUAL(' ', dotGlyph(0x20AC, true).code);  // unknown
  TEST_ASSERT_EQUAL(0, dotWidth("", false));
  TEST_ASSERT_EQUAL(5 + 1 + 5, dotWidth("Öd", false));
  TEST_ASSERT_EQUAL(6 + 1 + 6, dotWidth("Öd", true));
  TEST_ASSERT_TRUE(dotWidth("in 12 min", false) < 50);
  const char* broken = "\xC3";  // cut in the middle of a letter
  nextLetter(broken);
  TEST_ASSERT_EQUAL(0, nextLetter(broken));
}
static void board(Board& out, const Departure* d, int n, Secs now, int page = 0) {
  memset(&out, 0, sizeof out);
  out.page = page;
  fillRows(out, d, n, s, now, page);
}
static Departure moved(int plan, int real) {
  Departure d = dep(plan);
  d.real = NOW + real;
  return d;
}
static int leaves(const Board& a, const Board& b, const Departure* d, int n, Secs now) { return leavingRow(a, b, Upcoming{d, n, now}, s); }
void test_leaving() {  // which vehicle comes, and when
  reset();
  Board a, z;
  Departure d[] = {dep(-5), dep(300), dep(600), dep(900)};
  board(a, d, 4, NOW);
  board(z, d, 4, NOW + 6);
  TEST_ASSERT_EQUAL(4, z.n);
  TEST_ASSERT_EQUAL(-1, leaves(a, z, d, 4, NOW + 6));  // still there
  board(z, d, 4, NOW + 8);  // 13 s after its time: it gets 8 s to come and go, so it is over at 20 s as ever
  TEST_ASSERT_EQUAL(3, z.n);
  TEST_ASSERT_EQUAL(0, leaves(a, z, d, 4, NOW + 8));
  TEST_ASSERT_EQUAL(a.rows[1].key, z.rows[0].key);
  dropRow(a, 0);
  TEST_ASSERT_EQUAL(0, rowOf(a, z.rows[0].key));
  TEST_ASSERT_EQUAL(3, a.n);
  board(a, d, 4, NOW);
  board(z, d, 4, NOW + 8, 1);
  TEST_ASSERT_EQUAL(-1, leaves(a, z, d, 4, NOW + 8));  // somebody turned the page
  d[0].cancelled = true;
  board(a, d, 4, NOW);
  board(z, d, 4, NOW + 8);
  TEST_ASSERT_EQUAL(-1, leaves(a, z, d, 4, NOW + 8));  // nothing comes
  d[0].cancelled = false;
  board(a, d, 4, NOW);
  Departure other[] = {dep(1300), dep(1400), dep(1500), dep(1600)};
  board(z, other, 4, NOW);
  TEST_ASSERT_EQUAL(-1, leaves(a, z, other, 4, NOW));  // a new timetable, nobody left
  memset(&a, 0, sizeof a);
  dropRow(a, 0);
  TEST_ASSERT_EQUAL(0, a.n);
  TEST_ASSERT_EQUAL(-1, leaves(a, z, other, 4, NOW));
}
void test_leaving_on_foot() {  // out of reach = gone as well
  reset();
  s.stops[0].walk = 5;
  Board a, z;
  Departure d[] = {dep(301), dep(900)};
  board(a, d, 2, NOW);
  board(z, d, 2, NOW + 5);
  TEST_ASSERT_EQUAL(0, leaves(a, z, d, 2, NOW + 5));
  Departure early[] = {dep(600), dep(900)}, late[] = {moved(600, 280), dep(900)};  // the forecast jumps past "leave now"
  board(a, early, 2, NOW);
  TEST_ASSERT_EQUAL(0, a.rows[0].flags & ROW_GO);
  board(z, late, 2, NOW);
  TEST_ASSERT_EQUAL(1, z.n);
  TEST_ASSERT_EQUAL(0, leaves(a, z, late, 2, NOW));
  s.look.showMissed = true;  // only the latest missed one stays: the vehicle comes when a row goes, not before
  Departure two[] = {dep(200), dep(301), dep(900)};
  board(a, two, 3, NOW);
  TEST_ASSERT_EQUAL(3, a.n);
  board(z, two, 3, NOW + 5);
  TEST_ASSERT_EQUAL(2, z.n);
  TEST_ASSERT_EQUAL(0, leaves(a, z, two, 3, NOW + 5));
}
void test_leaving_further_down() {  // a long walk to one stop, a short one to the other
  reset();
  s.count = 2;
  copyStr(s.stops[1].lines, "9", sizeof s.stops[1].lines);
  s.stops[1].walk = 8;
  Departure d[] = {dep(60), dep(481), dep(482), dep(1200)};
  d[1].stop = d[2].stop = 1;
  d[2].plan++;
  Board a, z;
  board(a, d, 4, NOW);
  board(z, d, 4, NOW + 3);
  TEST_ASSERT_EQUAL(2, z.n);
  const Upcoming up = {d, 4, NOW + 3};
  TEST_ASSERT_EQUAL(1, leavingRow(a, z, up, s));
  TEST_ASSERT_EQUAL(2, leavingRow(a, z, up, s, 2));  // both, one after the other
  TEST_ASSERT_EQUAL(-1, leavingRow(a, z, up, s, 3));
  dropRow(a, 1);
  TEST_ASSERT_EQUAL(1, leavingRow(a, z, up, s));
  dropRow(a, 1);
  TEST_ASSERT_EQUAL(-1, leavingRow(a, z, up, s));
}
void test_not_leaving() {  // rows that go although their train still comes
  reset();
  s.look.rows = 3;
  Board a, z;
  Departure d[] = {dep(100), dep(200), dep(300)};
  board(a, d, 3, NOW);
  Departure more[] = {dep(50), dep(100), dep(200), dep(300)};
  board(z, more, 4, NOW);
  TEST_ASSERT_EQUAL(-1, rowOf(z, a.rows[2].key));
  TEST_ASSERT_EQUAL(-1, leaves(a, z, more, 4, NOW));  // pushed off by an earlier one
  Departure late[] = {dep(200), dep(300), dep(400), moved(100, 900)};
  board(z, late, 4, NOW);
  TEST_ASSERT_EQUAL(-1, leaves(a, z, late, 4, NOW));  // so late that it is on the next page
  Departure renamed[] = {dep(100), dep(200), dep(300)};
  copyStr(renamed[0].dest, "Umleitung", sizeof renamed[0].dest);
  board(z, renamed, 3, NOW);
  TEST_ASSERT_EQUAL(-1, rowOf(z, a.rows[0].key));
  TEST_ASSERT_EQUAL(-1, leaves(a, z, renamed, 3, NOW));
  board(z, d, 2, NOW);
  TEST_ASSERT_EQUAL(-1, leaves(a, z, d, 2, NOW));  // the answer was shorter this time
  board(z, d + 1, 2, NOW);
  TEST_ASSERT_EQUAL(0, leaves(a, z, d + 1, 2, NOW));  // it left early: the network no longer lists it
}
void test_keys() {  // a delay changes the time, not the trip
  reset();
  Board a, z;
  Departure d[] = {dep(100), dep(200), dep(200)};
  board(a, d, 3, NOW);
  TEST_ASSERT_TRUE(a.rows[1].key != a.rows[2].key);
  d[0].real += 240;
  sortDepartures(d, 3);
  board(z, d, 3, NOW);
  TEST_ASSERT_EQUAL(2, rowOf(z, a.rows[0].key));
  TEST_ASSERT_EQUAL(-1, rowOf(z, 1));
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_minutes);
  RUN_TEST(test_delay_and_cancelled);
  RUN_TEST(test_walk);
  RUN_TEST(test_missed_leaves_room);
  RUN_TEST(test_pages);
  RUN_TEST(test_title);
  RUN_TEST(test_shorten);
  RUN_TEST(test_poll);
  RUN_TEST(test_limit);
  RUN_TEST(test_themes);
  RUN_TEST(test_designs);
  RUN_TEST(test_screens_first);
  RUN_TEST(test_signs);
  RUN_TEST(test_dot_letters);
  RUN_TEST(test_leaving);
  RUN_TEST(test_leaving_on_foot);
  RUN_TEST(test_leaving_further_down);
  RUN_TEST(test_not_leaving);
  RUN_TEST(test_keys);
  return UNITY_END();
}
