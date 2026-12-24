#pragma once
struct SimMdns {
  bool begin(const char*) { return false; }
  void addService(const char*, const char*, int) {}
};
static SimMdns MDNS;
