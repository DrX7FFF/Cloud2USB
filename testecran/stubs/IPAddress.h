#pragma once
#include "Arduino.h"
struct IPAddress {
  uint32_t v = 0;
  IPAddress(uint32_t x = 0) : v(x) {}
  operator uint32_t() const { return v; }
  bool fromString(const char *) { return false; }
  String toString() const { char b[16]; snprintf(b, sizeof b, "%u.%u.%u.%u", v & 255, v >> 8 & 255, v >> 16 & 255, v >> 24); return b; }
};
