#pragma once
#include <cstring>
#include <string>
#include "json_in.h"

// An answer that arrives in small pieces, like from the network; cut = the connection broke there
struct TextIn : JsonIn {
  std::string text;
  size_t at = 0, end;
  explicit TextIn(const std::string& t, size_t cut = std::string::npos) : text(t), end(cut < t.size() ? cut : t.size()) {}
  size_t more(char* out, size_t n) override {
    n = n < end - at ? n : end - at;
    if (n > 7) n = 7;
    memcpy(out, text.data() + at, n);
    at += n;
    return n;
  }
  bool broken() override { return at == end && end < text.size(); }
};
