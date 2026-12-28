#pragma once
// Simulator only: the few Arduino/ESP32 calls the firmware uses, on top of the C++ standard library.
#include <algorithm>
#include <cctype>
#include <cstdarg>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <string>
#include <thread>

#define PROGMEM
using std::max;
using std::min;

struct String : std::string {
  using std::string::string;
  String() = default;
  String(const std::string& s) : std::string(s) {}
  String(const char* s) : std::string(s ? s : "") {}  // ArduinoJson assigns a null pointer to clear it
  explicit String(int n) : std::string(std::to_string(n)) {}
  void toLowerCase() { for (char& c : *this) c = char(tolower(static_cast<unsigned char>(c))); }
  bool isEmpty() const { return empty(); }
  long toInt() const { return atol(c_str()); }
  bool startsWith(const char* p) const { return rfind(p, 0) == 0; }
  bool concat(const char* s) { return append(s), true; }
  bool concat(const char* s, size_t n) { return append(s, n), true; }
};

struct Print {
  virtual ~Print() = default;
  virtual size_t write(uint8_t) = 0;
  virtual size_t write(const uint8_t* b, size_t n) = 0;
  size_t print(const char* s) { return write(reinterpret_cast<const uint8_t*>(s), strlen(s)); }
};

struct SimSerial {
  void begin(int) {}
  void println(const char* s) { puts(s), fflush(stdout); }
  __attribute__((format(printf, 2, 3))) void printf(const char* f, ...) {
    va_list a;
    va_start(a, f), vprintf(f, a), va_end(a);
    fflush(stdout);
  }
};
extern SimSerial Serial;

struct SimEsp {
  uint32_t getFreeHeap() { return 0; }
  uint32_t getMinFreeHeap() { return 0; }
  [[noreturn]] void restart();
};
extern SimEsp ESP;

inline int constrain(int v, int lo, int hi) { return v < lo ? lo : v > hi ? hi : v; }
uint32_t millis();
void delay(uint32_t ms);
void configTzTime(const char* tz, const char* server, const char* server2);
inline int uxTaskGetStackHighWaterMark(void*) { return 0; }
inline void vTaskPrioritySet(void*, int) {}
inline void xTaskCreatePinnedToCore(void (*f)(void*), const char*, int, void* arg, int, void*, int) { std::thread(f, arg).detach(); }
inline void ledcSetup(int, int, int) {}
inline void ledcAttachPin(int, int) {}
void ledcWrite(int channel, int duty);
