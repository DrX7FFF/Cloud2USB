#pragma once
#include "IPAddress.h"
#include <stdio.h>
enum { WIFI_STA = 1, WIFI_AP = 2 };
struct WiFiClass {
  int mode = WIFI_STA;
  const char *hostname = "Cloud2USB-A1B2C3";
  IPAddress ip = IPAddress(192 | 168 << 8 | 1 << 16 | 42u << 24);
  int getMode() { return mode; }
  const char *getHostname() { return hostname; }
  IPAddress localIP() { return ip; }
  IPAddress softAPIP() { return IPAddress(192 | 168 << 8 | 4 << 16 | 1u << 24); }
};
extern WiFiClass WiFi;
