#pragma once
#include <Arduino.h>
#include "WiFiClientSecure.h"

// Real requests to the real providers, via WinHTTP or the system's libcurl.
class HTTPClient {
  std::string url, contentType;
  WiFiClientSecure* client = nullptr;
  long connectMs = 5000, timeoutMs = 8000;
  int request(const char* post);

 public:
  void setReuse(bool) {}
  void setConnectTimeout(int ms) { connectMs = ms; }
  void setTimeout(int ms) { timeoutMs = ms; }
  void collectHeaders(const char**, int) {}
  bool begin(WiFiClientSecure& c, const char* u) { return client = &c, url = u, contentType.clear(), true; }
  void addHeader(const char*, const char* v) { contentType = v; }  // the firmware only sets Content-Type
  int GET() { return request(nullptr); }
  int POST(const char* b) { return request(b); }
  String header(const char*) { return ""; }
  int getSize() { return client->available(); }
  void end() {}
};
