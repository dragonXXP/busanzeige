#pragma once
#include <ArduinoJson.h>
#include <mutex>
// HTTPS GET (postBody == nullptr) or JSON POST; parses the response through filter. false on any error.
// All requests share one connection that stays open: a new TLS handshake takes this chip longer than the request itself.
bool httpJson(const char* url, const char* postBody, JsonDocument& filter, JsonDocument& doc);
// Holds back all other requests and frees the memory of the shared connection, e.g. while an update is loading.
std::unique_lock<std::mutex> netPause();
String urlEncode(const char* s);
