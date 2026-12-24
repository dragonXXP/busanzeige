#pragma once
#include <Arduino.h>

enum { WIFI_STA };
enum { WL_DISCONNECTED, WL_CONNECTED };
enum { WIFI_AUTH_OPEN, WIFI_AUTH_WPA2_PSK };
struct SimIp {
  String toString() const { return "localhost:8032"; }
};

struct SimWifi {
  void mode(int) {}
  void setAutoReconnect(bool) {}
  void setHostname(const char*) {}
  void setSleep(bool) {}
  void begin(const char* s, const char*) { ssid = s; }  // every password is accepted
  void disconnect(bool = false, bool = false) { ssid.clear(); }
  int status();
  SimIp localIP() { return {}; }
  String SSID() { return ssid; }
  int scanNetworks();
  void scanDelete() {}
  String SSID(int i);
  int RSSI(int i) { return -50 - 12 * i; }
  int encryptionType(int i) { return i == 0 ? WIFI_AUTH_OPEN : WIFI_AUTH_WPA2_PSK; }

 private:
  String ssid;
};
extern SimWifi WiFi;
