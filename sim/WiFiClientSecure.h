#pragma once
#include <cstring>
#include <string>
// Holds the answer that HTTPClient fetched, so src/net.cpp reads it like a real connection.
struct WiFiClientSecure {
  std::string data;
  size_t at = 0;
  bool open = false;
  void setInsecure() {}
  void setHandshakeTimeout(int) {}
  int available() { return int(data.size() - at); }
  bool connected() { return open; }
  void stop() { open = false, data.clear(), at = 0; }
  int read(uint8_t* b, size_t n) {
    n = n < data.size() - at ? n : data.size() - at;
    memcpy(b, data.data() + at, n), at += n;
    return int(n);
  }
};
