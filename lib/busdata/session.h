#pragma once
#include <cstddef>
#include <cstdint>

// Rules for the password of the web page; hashing and storage live in src/auth.cpp.
class LoginGuard {  // slows down guessing: 5 tries, then 30 s pause, doubling up to 16 min
  int fails = 0;
  uint32_t since = 0;

 public:
  uint32_t waitMs(uint32_t now) const;  // 0 = may try
  void failed(uint32_t now);
  void succeeded() { fails = 0; }
};

constexpr int MIN_PASSWORD = 4, MAX_PASSWORD = 64;
bool cookieValue(const char* header, const char* name, char* out, size_t size);  // "a=1; sid=abc" -> "abc"
bool sameSecret(const char* a, const char* b);  // takes equally long for every wrong guess
// Only names a device at home can have. Stops foreign websites that point their own domain at this IP (DNS rebinding).
bool hostAllowed(const char* host);
