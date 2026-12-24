#include <unity.h>
#include "scroll.h"

void setUp() {}
void tearDown() {}

constexpr int FRAME = 20;
static uint32_t now;
static Scroller s;

static void start(uint32_t at = 0xFFFFF000u) {  // the clock wraps around after seven weeks
  now = at;
  s = Scroller();
  s.step(now);
}
static bool run(uint32_t ms) {
  bool any = false;
  for (uint32_t t = 0; t < ms; t += FRAME) any |= s.step(now += FRAME);
  return any;
}
static int pos(uint32_t key) { return s.find(key) ? s.find(key)->pos : -1; }

void test_there_and_back() {
  start();
  TEST_ASSERT_EQUAL(0, s.at(1, 150, 100));
  TEST_ASSERT_FALSE(run(SCROLL_REST_START - 100));  // time to read the beginning
  TEST_ASSERT_TRUE(run(100 + 25 * SCROLL_PX_MS));
  TEST_ASSERT_INT_WITHIN(2, 25, s.at(1, 150, 100));
  run(26 * SCROLL_PX_MS);
  TEST_ASSERT_EQUAL(50, pos(1));
  TEST_ASSERT_FALSE(run(SCROLL_REST_END - 200));
  run(200 + 52 * SCROLL_PX_MS);
  TEST_ASSERT_EQUAL(0, pos(1));
  TEST_ASSERT_FALSE(run(SCROLL_REST_START - 100));
  TEST_ASSERT_TRUE(run(200));  // and again
}
void test_together() {  // the short one waits at the end for the long one
  start();
  s.at(1, 110, 100), s.at(2, 180, 100);
  run(SCROLL_REST_START + 40 * SCROLL_PX_MS);
  TEST_ASSERT_EQUAL(10, pos(1));
  TEST_ASSERT_FALSE(s.find(1)->moved);  // not painted again for nothing
  run(41 * SCROLL_PX_MS + SCROLL_REST_END - 100);
  TEST_ASSERT_EQUAL(10, pos(1));
  TEST_ASSERT_EQUAL(80, pos(2));
  run(200 + 5 * SCROLL_PX_MS);
  TEST_ASSERT_TRUE(pos(1) < 10 && pos(2) < 80);
}
void test_late() {  // a new row shows its beginning until everybody is back
  start();
  s.at(1, 150, 100);
  run(SCROLL_REST_START + 10 * SCROLL_PX_MS);
  s.at(2, 130, 100);
  run(60 * SCROLL_PX_MS);
  TEST_ASSERT_EQUAL(50, pos(1));
  TEST_ASSERT_EQUAL(0, pos(2));
  run(SCROLL_REST_END + 50 * SCROLL_PX_MS + SCROLL_REST_START + 10 * SCROLL_PX_MS);
  TEST_ASSERT_TRUE(pos(1) > 0 && pos(2) > 0);
}
void test_room_changes() {
  start();
  s.at(1, 150, 100);
  run(SCROLL_REST_START + 60 * SCROLL_PX_MS);
  TEST_ASSERT_EQUAL(30, s.at(1, 150, 120));  // the minutes got narrower: never beyond the end
  TEST_ASSERT_EQUAL(0, s.at(1, 90, 100));
  TEST_ASSERT_NULL(s.find(1));  // fits now
  TEST_ASSERT_FALSE(run(5000));
}
void test_held_up() {  // the network took long: no jump
  start();
  s.at(1, 400, 100);
  run(SCROLL_REST_START + 10 * SCROLL_PX_MS);
  const int before = pos(1);
  s.step(now += 900);
  TEST_ASSERT_EQUAL(before + 2, pos(1));
}
void test_keep() {
  start();
  for (uint32_t k = 1; k <= 40; k++) s.at(k, 150, 100);  // more than there is room for: they just stand still
  const uint32_t keys[] = {3, 5, 99};
  s.keep(keys, 3);
  TEST_ASSERT_NOT_NULL(s.find(3));
  TEST_ASSERT_NOT_NULL(s.find(5));
  TEST_ASSERT_NULL(s.find(1));
  TEST_ASSERT_NULL(s.find(99));
  s.clear();
  TEST_ASSERT_NULL(s.find(3));
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_there_and_back);
  RUN_TEST(test_together);
  RUN_TEST(test_late);
  RUN_TEST(test_room_changes);
  RUN_TEST(test_held_up);
  RUN_TEST(test_keep);
  return UNITY_END();
}
