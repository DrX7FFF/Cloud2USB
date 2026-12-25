// Arduino minimal pour compiler le code de l'écran sur PC
#pragma once
#include <stdint.h>
#include <stddef.h>
#include <string.h>
#include <stdlib.h>
#include <ctype.h>
#include <string>
#include <vector>
#include <array>
#include <algorithm>
#include <math.h>
#define radians(d) ((d) * M_PI / 180)
class __FlashStringHelper;
#define PROGMEM
#define HIGH 1
#define LOW 0
#define INPUT_PULLUP 2
#define OUTPUT 1
typedef bool boolean;
typedef uint8_t byte;
class String {
 public:
  std::string s;
  String(const char *c = "") : s(c ? c : "") {}
  String(const std::string &x) : s(x) {}
  String(char c) : s(1, c) {}
  String(int v) : s(std::to_string(v)) {}
  String(unsigned v) : s(std::to_string(v)) {}
  String(long v) : s(std::to_string(v)) {}
  String(unsigned long v) : s(std::to_string(v)) {}
  String(size_t v, int) : s(std::to_string(v)) {}
  const char *c_str() const { return s.c_str(); }
  unsigned length() const { return s.size(); }
  bool isEmpty() const { return s.empty(); }
  String substring(unsigned a, unsigned b = ~0u) const { if (a > s.size()) a = s.size(); if (b > s.size()) b = s.size(); return b > a ? s.substr(a, b - a) : std::string(); }
  int indexOf(const char *x, unsigned f = 0) const { auto p = s.find(x, f); return p == std::string::npos ? -1 : p; }
  int indexOf(char x, unsigned f = 0) const { auto p = s.find(x, f); return p == std::string::npos ? -1 : p; }
  int lastIndexOf(char x) const { auto p = s.rfind(x); return p == std::string::npos ? -1 : p; }
  int lastIndexOf(char x, int f) const { if (f < 0) return -1; auto p = s.rfind(x, f); return p == std::string::npos ? -1 : p; }
  bool startsWith(const char *x) const { return s.rfind(x, 0) == 0; }
  bool endsWith(const char *x) const { size_t n = strlen(x); return s.size() >= n && s.compare(s.size() - n, n, x) == 0; }
  void trim() { size_t a = s.find_first_not_of(" \t\r\n"); if (a == std::string::npos) { s.clear(); return; } s = s.substr(a, s.find_last_not_of(" \t\r\n") - a + 1); }
  String &operator+=(const String &o) { s += o.s; return *this; }
  bool operator==(const String &o) const { return s == o.s; }
  bool operator!=(const String &o) const { return s != o.s; }
  friend String operator+(const String &a, const String &b) { return a.s + b.s; }
  friend String operator+(const String &a, const char *b) { return a.s + b; }
  friend String operator+(const char *a, const String &b) { return a + b.s; }
  friend String operator+(const String &a, int b) { return a.s + std::to_string(b); }
  friend String operator+(const String &a, unsigned b) { return a.s + std::to_string(b); }
  friend String operator+(const String &a, size_t b) { return a.s + std::to_string(b); }
};
class Print {
 public:
  virtual ~Print() {}
  virtual size_t write(uint8_t) = 0;
  virtual size_t write(const uint8_t *b, size_t n) { size_t c = 0; while (n--) c += write(*b++); return c; }
  size_t write(const char *s) { return write((const uint8_t *)s, strlen(s)); }
  size_t print(const char *s) { return write(s); }
  size_t print(const String &s) { return write(s.c_str()); }
};
uint32_t millis();
void pinMode(int, int);
void digitalWrite(int, int);
int digitalRead(int);
