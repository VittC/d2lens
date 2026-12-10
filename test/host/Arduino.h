#pragma once

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <string>
#include <deque>
#include <vector>
#include <cstdio>

class String;  

constexpr int HIGH = 1, LOW = 0, OUTPUT = 1, INPUT = 0, SERIAL_8N1 = 0;
constexpr float PI = 3.14159265358979323846f;
extern uint64_t fakeMicros;
inline uint32_t millis() { return static_cast<uint32_t>(fakeMicros / 1000); }
inline uint32_t micros() { return static_cast<uint32_t>(fakeMicros++); }
inline int digitalRead(int) { return HIGH; }
inline void delay(uint32_t ms) { fakeMicros += uint64_t(ms) * 1000; }
inline void delayMicroseconds(uint32_t us) { fakeMicros += us; }
inline void pinMode(int, int) {}
static int hostPinLevels[64];
inline void digitalWrite(int pin, int level) { hostPinLevels[pin] = level; }

class HardwareSerial {
 public:
  struct Byte { uint64_t at; uint8_t value; };
  std::deque<Byte> rx;
  std::vector<uint8_t> tx;
  std::string text;
  bool echo = true;
  bool corruptEcho = false;
  void begin(uint32_t, int = 0, int = 0, int = 0) {}
  void end() {}
  void write(uint8_t byte) { write(&byte, 1); }
  void setRxBufferSize(size_t) {}
  void setRxFIFOFull(int) {}
  int available() { return !rx.empty() && rx.front().at <= fakeMicros; }
  int read() {
    if (!available()) return -1;
    uint8_t b = rx.front().value;
    rx.pop_front();
    return b;
  }
  
  void push(uint64_t at, uint8_t value) {
    auto it = rx.begin();
    while (it != rx.end() && it->at <= at) ++it;
    rx.insert(it, {at, value});
  }
  void write(const uint8_t* bytes, size_t n) {
    tx.insert(tx.end(), bytes, bytes + n);
    if (echo) for (size_t i = 0; i < n; ++i)
      push(fakeMicros, uint8_t(bytes[i] ^ ((corruptEcho && i == 0) ? 1 : 0)));
  }
  void flush() {}
  void println(const char* value = "") { text += value; text += '\n'; }
  template <typename... Args> void printf(const char* format, Args... args) {
    const int size = std::snprintf(nullptr, 0, format, args...);
    if (size < 0) return;
    std::vector<char> buffer(size + 1);
    std::snprintf(buffer.data(), buffer.size(), format, args...);
    text.append(buffer.data(), size);
  }
};
extern HardwareSerial Serial, Serial2;
