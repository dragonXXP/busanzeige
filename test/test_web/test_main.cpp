#include <unity.h>
#include <ArduinoJson.h>
#include <algorithm>
#include <cstring>
#include <string>
#include "body_reader.h"
#include "session.h"

void setUp() {}
void tearDown() {}

struct Wire {  // hands out at most `step` bytes at a time, like a slow connection
  std::string data;
  size_t step, at = 0;
  size_t readSome(char* b, size_t n) {
    n = std::min(std::min(n, step), data.size() - at);
    memcpy(b, data.data() + at, n);
    at += n;
    return n;
  }
};

static void check(std::string wire, long len, const char* want, bool reusable) {
  for (size_t step : {1, 3, 7, 1000}) {
    Wire w{wire, step};
    BodyReader<Wire> r(w, len);
    char out[2000];
    const size_t n = r.readBytes(out, sizeof out - 1);
    out[n] = 0;
    TEST_ASSERT_EQUAL_STRING(want, out);
    TEST_ASSERT_EQUAL(reusable, r.finish());
  }
}
void test_body() {
  check("hallo", 5, "hallo", true);
  check("halloHTTP/1.1", 5, "hallo", true);  // stops before the next response
  check("hal", 5, "hal", false);
  check("", 0, "", true);
  check("5\r\nhallo\r\nA;x=1\r\n0123456789\r\n0\r\n\r\n", -1, "hallo0123456789", true);
  check("5\r\nhallo\r\n0\r\nTrailer: x\r\n\r\n", -1, "hallo", true);
  check("5\r\nhal", -1, "hal", false);
  check("5\r\nhallo\r\n", -1, "hallo", false);
  check("kaputt", -1, "", false);
  check("FFFFFFFFF\r\n", -1, "", false);
}
void test_body_exact_end() {
  Wire w{"5\r\nhallo\r\n0\r\n\r\nHTTP", 1000};
  BodyReader<Wire> r(w, -1);
  TEST_ASSERT_EQUAL('h', r.read());
  TEST_ASSERT_TRUE(r.finish());
  TEST_ASSERT_EQUAL_STRING("HTTP", w.data.c_str() + w.at);
}
void test_body_json() {
  Wire w{"9\r\n{\"a\":[1,2\r\n9\r\n],\"b\":7} \r\n0\r\n\r\n", 4};
  BodyReader<Wire> r(w, -1);
  JsonDocument d;
  TEST_ASSERT_FALSE(deserializeJson(d, r));
  TEST_ASSERT_EQUAL(7, d["b"].as<int>());
  TEST_ASSERT_TRUE(r.finish());
}

void test_guard() {
  LoginGuard g;
  for (int i = 0; i < 5; i++) {
    TEST_ASSERT_EQUAL(0, g.waitMs(1000));
    g.failed(1000);
  }
  TEST_ASSERT_EQUAL(30000, g.waitMs(1000));
  TEST_ASSERT_EQUAL(1, g.waitMs(30999));
  TEST_ASSERT_EQUAL(0, g.waitMs(31000));
  g.failed(31000);
  TEST_ASSERT_EQUAL(60000, g.waitMs(31000));
  for (int i = 0; i < 200; i++) g.failed(0xFFFFFFF0u);  // also when millis() wraps
  TEST_ASSERT_EQUAL(960000 - 32, g.waitMs(16));
  g.succeeded();
  TEST_ASSERT_EQUAL(0, g.waitMs(16));
}
void test_cookie() {
  char v[8];
  TEST_ASSERT_TRUE(cookieValue("a=1; sid=abc; b=2", "sid", v, sizeof v));
  TEST_ASSERT_EQUAL_STRING("abc", v);
  TEST_ASSERT_TRUE(cookieValue("sid=x", "sid", v, sizeof v));
  TEST_ASSERT_FALSE(cookieValue("xsid=abc", "sid", v, sizeof v));
  TEST_ASSERT_FALSE(cookieValue("sid", "sid", v, sizeof v));
  TEST_ASSERT_FALSE(cookieValue("sid=12345678", "sid", v, sizeof v));  // too long: no match, no overflow
  TEST_ASSERT_FALSE(cookieValue("", "sid", v, sizeof v));
}
void test_secret() {
  TEST_ASSERT_TRUE(sameSecret("abc", "abc"));
  TEST_ASSERT_FALSE(sameSecret("abc", "abd"));
  TEST_ASSERT_FALSE(sameSecret("abc", "abcabc"));
  TEST_ASSERT_FALSE(sameSecret("abcabc", "abc"));
  TEST_ASSERT_FALSE(sameSecret("", ""));  // no session is not a session
  TEST_ASSERT_FALSE(sameSecret("a", ""));
}
void test_host() {
  for (const char* h : {"192.168.178.50", "192.168.178.50:80", "busanzeige", "busanzeige.local", "Busanzeige.fritz.box", "localhost:8032", "busanzeige.local."})
    TEST_ASSERT_TRUE_MESSAGE(hostAllowed(h), h);
  for (const char* h : {"evil.com", "192.168.178.50.evil.com", "local.evil.com", ".local", "", "evil.com:80"}) TEST_ASSERT_FALSE_MESSAGE(hostAllowed(h), h);
  TEST_ASSERT_FALSE(hostAllowed(nullptr));
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_body);
  RUN_TEST(test_body_exact_end);
  RUN_TEST(test_body_json);
  RUN_TEST(test_guard);
  RUN_TEST(test_cookie);
  RUN_TEST(test_secret);
  RUN_TEST(test_host);
  return UNITY_END();
}
