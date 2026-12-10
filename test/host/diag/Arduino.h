#pragma once
#include "../Arduino.h"
#include <algorithm>
#include <cmath>
#include <type_traits>
using std::min;
using std::max;
inline size_t strlcpy(char* out, const char* in, size_t cap) {
  if (cap) { const size_t n = min(strlen(in), cap - 1); memcpy(out, in, n); out[n] = 0; }
  return strlen(in);
}
class String {
  std::string value;
 public:
  String() = default;
  String(const char* s) : value(s) {}
  template <typename T, typename std::enable_if<std::is_arithmetic<T>::value, int>::type = 0>
  String(T n) : value(std::to_string(n)) {}
  String(float n, int places) { char b[64]; snprintf(b, sizeof(b), "%.*f", places, double(n)); value = b; }
  const char* c_str() const { return value.c_str(); }
  size_t length() const { return value.size(); }
  void reserve(size_t n) { value.reserve(n); }
  String& operator+=(const String& s) { value += s.value; return *this; }
  String& operator+=(char c) { value += c; return *this; }
  template <typename T, typename std::enable_if<std::is_arithmetic<T>::value, int>::type = 0>
  String& operator+=(T n) { value += std::to_string(n); return *this; }
  String operator+(const String& s) const { String r = *this; r += s; return r; }
  bool operator!=(const char* s) const { return value != s; }
};
