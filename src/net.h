#pragma once
#include <ArduinoJson.h>
#include <functional>
#include <mutex>
#include "json_in.h"
// HTTPS GET (postBody == nullptr) or JSON POST; use reads the answer and says whether it was good. false on any error.
// All requests share one connection that stays open: a new TLS handshake takes this chip longer than the request itself.
bool httpRead(const char* url, const char* postBody, const std::function<bool(JsonIn&)>& use);
bool httpJson(const char* url, const char* postBody, JsonDocument& filter, JsonDocument& doc);  // for short answers
// Holds back all other requests and frees the memory of the shared connection, e.g. while an update is loading.
std::unique_lock<std::mutex> netPause();
// Memory that can really be used. ESP.getFreeHeap() adds about 45 KB of instruction memory that takes no ordinary data.
unsigned freeHeap();
unsigned leastHeap();     // lowest since the start
unsigned largestBlock();
String urlEncode(const char* s);
