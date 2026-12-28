#include <unity.h>
#include <cstdio>
#include <cstring>
#include "surprise.h"
#include "vehicles.h"

void setUp() {}
void tearDown() {}

static LocalTime at(int y, int mo, int d, int h = 12, int mi = 0, int s = 0) { return {y, mo, d, h, mi, s}; }
static void same(Show want, const LocalTime& t) {
  char where[40];
  snprintf(where, sizeof where, "%d-%d-%d %d:%d:%d", t.year, t.month, t.day, t.hour, t.minute, t.second);
  TEST_ASSERT_EQUAL_MESSAGE(int(want), int(showAt(t)), where);
}

void test_when_it_starts() {
  for (int day = 24; day <= 26; day++) same(Show::SLEIGH, at(2026, 12, day, 0)), same(Show::SLEIGH, at(2026, 12, day, 23, 0, 19));
  same(Show::NONE, at(2026, 12, 23, 23)), same(Show::NONE, at(2026, 12, 27, 0));
  same(Show::NONE, at(2026, 12, 25, 12, 0, 20)), same(Show::NONE, at(2026, 12, 25, 12, 1));
  same(Show::NONE, at(2026, 11, 24)), same(Show::NONE, at(2026, 7, 1));
  same(Show::NONE, at(2026, 12, 31, 23, 59, 49)), same(Show::NEW_YEAR, at(2026, 12, 31, 23, 59, 50)), same(Show::NEW_YEAR, at(2026, 12, 31, 23, 59, 59));
  same(Show::NONE, at(2026, 12, 31, 22, 59, 55)), same(Show::NONE, at(2026, 12, 31, 23));
  same(Show::NEW_YEAR, at(2027, 1, 1, 0)), same(Show::NEW_YEAR, at(2027, 1, 1, 17, 0, 5)), same(Show::NONE, at(2027, 1, 2, 0));
  same(Show::NONE, at(1970, 1, 1, 1));  // no clock yet
}

void test_countdown_and_greeting() {
  TEST_ASSERT_EQUAL(10, secondsToMidnight(at(2026, 12, 31, 23, 59, 50)));
  TEST_ASSERT_EQUAL(1, secondsToMidnight(at(2026, 12, 31, 23, 59, 59)));
  TEST_ASSERT_EQUAL(0, secondsToMidnight(at(2026, 12, 31, 23, 59, 49)));
  TEST_ASSERT_EQUAL(0, secondsToMidnight(at(2027, 1, 1, 0)));
  TEST_ASSERT_EQUAL(0, secondsToMidnight(at(2026, 12, 30, 23, 59, 55)));
  TEST_ASSERT_EQUAL(2027, newYear(at(2026, 12, 31, 23, 59, 55)));  // the same one before and after midnight
  TEST_ASSERT_EQUAL(2027, newYear(at(2027, 1, 1, 0)));
  TEST_ASSERT_EQUAL(2027, newYear(at(2027, 1, 6)));
  TEST_ASSERT_EQUAL(0, newYear(at(2027, 1, 7)));
  TEST_ASSERT_EQUAL(0, newYear(at(2026, 12, 30)));
  TEST_ASSERT_EQUAL(0, newYear(at(1970, 1, 1, 1)));
}

void test_secret_sign_fits_the_season() {
  TEST_ASSERT_EQUAL(int(Show::SLEIGH), int(showFor(at(2026, 12, 1))));
  TEST_ASSERT_EQUAL(int(Show::SLEIGH), int(showFor(at(2026, 12, 26))));
  TEST_ASSERT_EQUAL(int(Show::NEW_YEAR), int(showFor(at(2026, 12, 27))));
  TEST_ASSERT_EQUAL(int(Show::NEW_YEAR), int(showFor(at(2026, 7, 14))));
}

void test_snow() {
  for (int day = 23; day <= 31; day++) TEST_ASSERT_TRUE(isSnowy(at(2026, 12, day)));
  for (int day = 1; day <= 11; day++) TEST_ASSERT_TRUE(isSnowy(at(2027, 1, day)));
  TEST_ASSERT_TRUE(isSnowy(at(2026, 12, 23, 0)));
  TEST_ASSERT_TRUE(isSnowy(at(2027, 1, 11, 23, 59, 59)));
  TEST_ASSERT_FALSE(isSnowy(at(2026, 12, 22, 23, 59, 59)));
  TEST_ASSERT_FALSE(isSnowy(at(2027, 1, 12, 0)));
  TEST_ASSERT_FALSE(isSnowy(at(2027, 2, 5)));
  TEST_ASSERT_FALSE(isSnowy(at(2026, 11, 25)));
  TEST_ASSERT_FALSE(isSnowy(at(1970, 1, 1, 1)));  // no clock yet
}

void test_easter() {
  static const int SUNDAYS[][3] = {{2024, 3, 31}, {2025, 4, 20}, {2026, 4, 5}, {2027, 3, 28}, {2028, 4, 16}, {2029, 4, 1}, {2030, 4, 21}, {2038, 4, 25}, {2049, 4, 18}, {2076, 4, 19}};
  static const int DAYS[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
  for (const auto& e : SUNDAYS) {
    int found = 0, next = 0;
    for (int m = 1; m <= 12; m++)
      for (int d = 1; d <= DAYS[m - 1]; d++) {
        const bool is = isEaster(at(e[0], m, d));
        if (is && !found++) TEST_ASSERT_EQUAL_MESSAGE(e[1], m, "month"), TEST_ASSERT_EQUAL_MESSAGE(e[2], d, "day");
        next += is;
      }
    TEST_ASSERT_EQUAL(2, next);  // Sunday and Monday, nothing else in the year
  }
}

static void count(const LocalTime& t, int out[GUESTS]) {
  memset(out, 0, GUESTS * sizeof *out);
  for (uint32_t i = 0; i < 12000; i++) out[guestFor(i * 2654435761u, t)]++;
}
void test_guests() {
  int n[GUESTS];
  count(at(2026, 7, 14), n);
  TEST_ASSERT_INT_WITHIN(250, 11000, n[PERSON]);  // about one in twelve is somebody else
  for (int g : {CAT, DUCK, PENGUIN, ALIEN}) TEST_ASSERT_INT_WITHIN(80, 250, n[g]);
  TEST_ASSERT_EQUAL(0, n[GHOST] + n[BUNNY] + n[SANTA]);
  const struct { LocalTime t; Guest who; } DAYS[] = {{at(2026, 10, 31), GHOST}, {at(2026, 4, 5), BUNNY}, {at(2026, 4, 6), BUNNY}, {at(2026, 12, 24), SANTA}, {at(2026, 12, 26), SANTA}};
  for (const auto& d : DAYS) {
    count(d.t, n);
    TEST_ASSERT_INT_WITHIN(300, 6000, n[d.who]);
    TEST_ASSERT_EQUAL(12000, n[d.who] + n[PERSON]);
  }
  TEST_ASSERT_EQUAL(guestFor(4711, at(2026, 7, 14)), guestFor(4711, at(2026, 7, 14)));  // keeps its shape during the scene
}

void test_pictures() {
  static CarImage img;
  for (int g = 0; g < GUESTS; g++) {
    for (int f = 0; f < 3; f++) {
      int dots = 0;
      for (int r = 0; r < MAN_H; r++) {
        const char* row = manRow(f, r, Guest(g));
        TEST_ASSERT_EQUAL(MAN_W, strlen(row));
        TEST_ASSERT_EQUAL(MAN_W, strspn(row, " hscp"));
        for (int c = 0; c < MAN_W; c++) dots += row[c] != ' ';
      }
      TEST_ASSERT_TRUE(dots >= 10);
    }
    drawCar(carAt(0), "2", DOOR_STEPS, true, 1, img, Guest(g));  // stands in the open door
    int seen = 0;
    for (int r = 0; r < CAR_H; r++)
      for (int x = 0; x < CAR_W; x++) {
        TEST_ASSERT_TRUE(img.px[r][x] < INKS);
        const bool guest = g ? img.px[r][x] >= GUEST_SKIN : img.px[r][x] >= SKIN && img.px[r][x] <= TROUSERS;
        if (g && guest) TEST_ASSERT_TRUE(x >= img.door && x < img.door + 6);  // the others on board stay who they are
        seen += guest;
      }
    TEST_ASSERT_TRUE(seen >= 9);
  }
  TEST_ASSERT_NOT_EQUAL(inkColor(carAt(0), HAIR, 1, false), inkColor(carAt(0), GUEST_HAIR, 1, false, CAT));
  TEST_ASSERT_EQUAL(inkColor(carAt(0), HAIR, 1, false), inkColor(carAt(0), HAIR, 1, false, CAT));
  TEST_ASSERT_EQUAL(inkColor(carAt(0), BODY, 1, false), inkColor(carAt(0), BODY, 1, false, CAT));  // the vehicle stays as it is
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_when_it_starts);
  RUN_TEST(test_countdown_and_greeting);
  RUN_TEST(test_secret_sign_fits_the_season);
  RUN_TEST(test_snow);
  RUN_TEST(test_easter);
  RUN_TEST(test_guests);
  RUN_TEST(test_pictures);
  return UNITY_END();
}
