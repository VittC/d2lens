// SPDX-License-Identifier: GPL-3.0-only
// K-line is a half-duplex single-wire bus. Each transmitted byte is echoed
// on RX; verify and consume this echo before exposing replies to the caller.
// A dedicated task owns transport operations. The web task reads a mutex-
// protected log snapshot. API logs remain English; serial output can be localized.
// Fast init uses 25 ms low followed by 25 ms high. Slow init uses RMT pulses
// to avoid the transceiver dominant timeout while sending 200 ms bits.
#include "kline.h"
#include "config.h"
#include "i18n.h"
#include <freertos/FreeRTOS.h>
#include <freertos/semphr.h>
#include <esp32-hal-rmt.h>

namespace kline {

static HardwareSerial& K = Serial2;
static uint32_t lastRxEndMs = 0;

static char logBuf[LOG_LINES][256];
static size_t logHead = 0;
static size_t logCount = 0;
static SemaphoreHandle_t logMutex = nullptr;

static uint8_t sniffBuf[64];
static size_t sniffLen = 0;
static uint32_t sniffLastByteMs = 0;

static uint8_t checksum(const uint8_t* b, size_t n) {
  uint8_t s = 0;
  for (size_t i = 0; i < n; i++) s += b[i];
  return s;
}

// Report RX bytes immediately; batching would corrupt echo timing.
static void uartOpen() {
  K.setRxBufferSize(256);
  K.begin(KL_BAUD, SERIAL_8N1, PIN_KL_RX, PIN_KL_TX);
  K.setRxFIFOFull(1);
}

static void drainRx() {
  while (K.available()) K.read();
}

// Yield while waiting, so HTTP remains responsive during transport timeouts.
static bool readByte(uint8_t& b, uint32_t timeoutMs) {
  const uint32_t t0 = millis();
  while (!K.available()) {
    if (millis() - t0 >= timeoutMs) return false;
    vTaskDelay(1);
  }
  b = (uint8_t)K.read();
  return true;
}

void begin() {
  logMutex = xSemaphoreCreateMutex();
  pinMode(PIN_KL_SLP, OUTPUT);
  transceiverEnable(true);
  uartOpen();
}

void transceiverEnable(bool on) {
  if (on) {

    digitalWrite(PIN_KL_SLP, LOW);
    delay(2);
    digitalWrite(PIN_KL_SLP, HIGH);
    delay(1);
  } else {
    digitalWrite(PIN_KL_SLP, LOW);
  }
}

// Every received byte restarts the required idle interval.
static void waitIdle(uint32_t idleMs) {
  drainRx();
  uint32_t quietSince = millis();
  while (millis() - quietSince < idleMs) {
    if (K.available()) { drainRx(); quietSince = millis(); }
    vTaskDelay(5);
  }
}

// Detach UART for the low pulse; reattach during the timed high phase.
void fastInit(uint32_t idleMs) {

  waitIdle(idleMs);

  K.end();
  pinMode(PIN_KL_TX, OUTPUT);
  digitalWrite(PIN_KL_TX, LOW);
  uint32_t t0 = micros();
  while (micros() - t0 < T_INIL_MS * 1000UL) {}
  digitalWrite(PIN_KL_TX, HIGH);
  t0 = micros();

  uartOpen();
  drainRx();
  while (micros() - t0 < (T_WUP_MS - T_INIL_MS) * 1000UL) {}
  const uint32_t highUs = micros() - t0;

  if (K.available()) {
    uint8_t spur[8];
    size_t ns = 0;
    while (K.available() && ns < sizeof(spur)) spur[ns++] = (uint8_t)K.read();
    drainRx();
    logLine("-- fast init: spurious pulse during high phase, received as", spur, ns);
  }
  lastRxEndMs = 0;
  char m[48];
  snprintf(m, sizeof(m), "-- fast init (high %lu.%01lu ms)",
           (unsigned long)(highUs / 1000), (unsigned long)(highUs % 1000) / 100);
  logText(m);
}

// One RMT tick is 1 us. Low-bit refresh pulses reset the dominant timeout.
static size_t addBit5(rmt_data_t* it, size_t n, bool one) {
  if (one) {
    for (uint32_t i = 0; i < SI_BIT_US / 25000; i++) {
      it[n].duration0 = 12500; it[n].level0 = 1;
      it[n].duration1 = 12500; it[n].level1 = 1;
      n++;
    }
    return n;
  }
  uint32_t left = SI_BIT_US;
  while (left > 0) {
    uint32_t lo = (left > SI_LOW_CHUNK_US + SI_GLITCH_US) ? SI_LOW_CHUNK_US : left - SI_GLITCH_US;
    if (lo < 1) lo = 1;
    it[n].duration0 = lo;           it[n].level0 = 0;
    it[n].duration1 = SI_GLITCH_US; it[n].level1 = 1;
    n++;
    left -= (left > lo + SI_GLITCH_US) ? lo + SI_GLITCH_US : left;
  }
  return n;
}

// Send the address at 5 baud, then validate 55, keyword bytes and inverted address.
KStatus slowInit(uint8_t addr, uint32_t idleMs, SlowInitReport& rep) {
  rep = SlowInitReport();

  waitIdle(idleMs);

  static rmt_data_t sym[180];
  size_t n = addBit5(sym, 0, false);
  for (int i = 0; i < 8; i++) n = addBit5(sym, n, (addr >> i) & 1);

  K.end();
  pinMode(PIN_KL_RX, INPUT);
  if (!rmtInit(PIN_KL_TX, RMT_TX_MODE, RMT_MEM_NUM_BLOCKS_1, 1000000)) {
    logText("-- slow init: RMT unavailable");
    uartOpen();
    return KStatus::NO_ECHO;
  }
  rmtSetEOT(PIN_KL_TX, HIGH);
  char m[96];
  snprintf(m, sizeof(m), "-- slow init 5 baud: address %02X (%u RMT symbols)", addr, (unsigned)n);
  logText(m);

  const uint32_t t0 = micros();
  rmtWriteAsync(PIN_KL_TX, sym, n);
  while (!rmtTransmitCompleted(PIN_KL_TX) && micros() - t0 < 10 * SI_BIT_US) {
    const uint32_t el = micros() - t0;
    const uint32_t bit = el / SI_BIT_US, inBit = el % SI_BIT_US;
    if (bit < 9 && inBit > 3000 && inBit < SI_BIT_US - 3000) {
      const bool expectHigh = bit == 0 ? false : ((addr >> (bit - 1)) & 1);
      const bool high = digitalRead(PIN_KL_RX);
      rep.samples++;
      if (!expectHigh) rep.lowSamples++;
      if (!expectHigh && high) rep.riseInLow++;
      if (expectHigh && !high) rep.lowInHigh++;
    }
    vTaskDelay(1);
  }
  rmtDeinit(PIN_KL_TX);
  uartOpen();
  drainRx();
  const uint32_t tOpen = millis();
  snprintf(m, sizeof(m), "-- 5 baud: %u samples, %u high in low bits, %u low in high bits",
           rep.samples, rep.riseInLow, rep.lowInHigh);
  logText(m);

  if (rep.lowSamples && rep.riseInLow == rep.lowSamples)
    logText("-- 5 baud: line NEVER low. TJA1021 has no 12 V or IO17 is not driving TXD");

  uint8_t b, rx[3];
  size_t nrx = 0;
  for (;;) {
    const uint32_t el = millis() - tOpen;
    if (el >= SI_SYNC_TIMEOUT_MS || !readByte(b, SI_SYNC_TIMEOUT_MS - el)) {
      logText("<< 5 baud: no 0x55");
      return KStatus::TIMEOUT;
    }
    if (b == 0x55) break;
    snprintf(m, sizeof(m), "<< 5 baud: discarded %02X received after %lu ms", b,
             (unsigned long)(millis() - tOpen));
    logText(m);
  }
  rx[nrx++] = b; rep.sync = b;
  snprintf(m, sizeof(m), "<< 5 baud: 55 after %lu ms (expected 260-500: stop 200 + W1 60-300)",
           (unsigned long)(millis() - tOpen));
  logText(m);
  if (readByte(b, SI_KW_TIMEOUT_MS)) { rx[nrx++] = b; rep.kw1 = b; }
  if (rep.kw1 >= 0 && readByte(b, SI_KW_TIMEOUT_MS)) { rx[nrx++] = b; rep.kw2 = b; }
  logLine("<< 5 baud", rx, nrx);
  if (rep.sync != 0x55 || rep.kw2 < 0) return KStatus::BAD_FORMAT;

  delay(SI_W4_MS);
  const uint8_t inv = ~(uint8_t)rep.kw2;
  logLine(">>", &inv, 1);
  K.write(inv);
  uint8_t echo;
  if (!readByte(echo, ECHO_TIMEOUT_MS + 2)) return KStatus::NO_ECHO;
  if (echo != inv) return KStatus::BAD_ECHO;

  if (!readByte(b, SI_INV_TIMEOUT_MS)) { logText("<< no ~address"); return KStatus::TIMEOUT; }
  rep.inv = b;
  logLine("<<", &b, 1);
  lastRxEndMs = millis();
  return b == (uint8_t)~addr ? KStatus::OK : KStatus::BAD_FORMAT;
}

static KStatus sendFrame(const uint8_t* frame, size_t n, bool (*cancelBeforeTx)() = nullptr) {

  while (lastRxEndMs && millis() - lastRxEndMs < P3_MIN_MS) vTaskDelay(1);

  if (cancelBeforeTx && cancelBeforeTx()) return KStatus::CANCELLED;
  drainRx();
  logLine(">>", frame, n);

  for (size_t i = 0; i < n; i++) {
    K.write(frame[i]);
    uint8_t echo;
    if (!readByte(echo, ECHO_TIMEOUT_MS + 2)) {

      return i == 0 ? KStatus::NO_ECHO : KStatus::BAD_ECHO;
    }
    if (echo != frame[i]) return KStatus::BAD_ECHO;
    if (i + 1 < n) delay(P4_MS);
  }
  return KStatus::OK;
}

static KStatus receiveFrame(KResponse& r, uint32_t firstByteTimeoutMs,
                            const uint32_t* deadline = nullptr) {
  uint8_t raw[72];
  size_t p = 0;
  uint8_t b;
  const auto read = [deadline](uint8_t& byte, uint32_t timeout) {
    if (deadline) {
      const int32_t remaining = int32_t(*deadline - millis());
      if (remaining <= 0) return false;
      if (timeout > uint32_t(remaining)) timeout = uint32_t(remaining);
    }
    return readByte(byte, timeout);
  };

  if (!read(b, firstByteTimeoutMs)) return KStatus::TIMEOUT;
  raw[p++] = b;

  const uint8_t mode = b & 0xC0;
  uint8_t len = b & 0x3F;
  const bool hasAddr = (mode == 0x80 || mode == 0xC0);

  if (hasAddr) {
    for (int i = 0; i < 2; i++) {
      if (!read(b, P1_MAX_MS)) return KStatus::BAD_FORMAT;
      raw[p++] = b;
    }
  }
  if (len == 0) {
    if (!read(b, P1_MAX_MS)) return KStatus::BAD_FORMAT;
    raw[p++] = b;
    len = b;
  }
  if (len == 0 || len > sizeof(r.data) || p + len + 1 > sizeof(raw)) return KStatus::BAD_FORMAT;

  for (uint8_t i = 0; i < len; i++) {
    if (!read(b, P1_MAX_MS)) { logLine("<< (truncated)", raw, p); return KStatus::BAD_FORMAT; }
    raw[p++] = b;
    r.data[i] = b;
  }

  if (!read(b, P1_MAX_MS)) return KStatus::BAD_FORMAT;
  raw[p++] = b;
  lastRxEndMs = millis();
  logLine("<<", raw, p);

  if (checksum(raw, p - 1) != b) return KStatus::BAD_CHECKSUM;
  r.len = len;
  return KStatus::OK;
}

static KStatus transact(const uint8_t* frame, size_t n, uint8_t sid, KResponse& r,
                       uint32_t firstByteTimeoutMs = P2_MAX_MS, bool (*cancelBeforeTx)() = nullptr) {
  r.len = 0; r.nrc = 0;
  KStatus s = sendFrame(frame, n, cancelBeforeTx);
  if (s != KStatus::OK) return s;

  uint32_t timeout = firstByteTimeoutMs;
  const uint32_t t0 = millis();
  for (;;) {
    s = receiveFrame(r, timeout);
    if (s != KStatus::OK) return s;
    if (r.data[0] == 0x7F && r.len >= 3) {
      r.nrc = r.data[2];
      if (r.nrc == 0x78 && millis() - t0 < PENDING_MAX_MS) {
        timeout = PENDING_MAX_MS;
        continue;
      }
      return KStatus::NEGATIVE;
    }
    if (r.data[0] != (uint8_t)(sid + 0x40)) return KStatus::BAD_FORMAT;
    return KStatus::OK;
  }
}

KStatus requestAddressed(uint8_t target, uint8_t source,
                         const uint8_t* data, uint8_t len, KResponse& resp) {
  uint8_t f[72];
  size_t n = 0;
  f[n++] = 0x80 | (len & 0x3F);
  f[n++] = target;
  f[n++] = source;
  memcpy(f + n, data, len); n += len;
  f[n] = checksum(f, n); n++;
  return transact(f, n, data[0], resp);
}

KStatus request(const uint8_t* data, uint8_t len, KResponse& resp, uint32_t firstByteTimeoutMs, bool (*cancelBeforeTx)()) {
  uint8_t f[72];
  size_t n = 0;
  f[n++] = len & 0x3F;
  memcpy(f + n, data, len); n += len;
  f[n] = checksum(f, n); n++;
  return transact(f, n, data[0], resp, firstByteTimeoutMs ? firstByteTimeoutMs : P2_MAX_MS, cancelBeforeTx);
}

// One stop frame and a bounded total receive window, including NRC 78.
KStatus stopCommunication(KResponse& resp, uint32_t timeoutMs) {

  static const uint8_t frame[] = {0x01, 0x82, 0x83};
  resp = KResponse{};
  const KStatus sent = sendFrame(frame, sizeof(frame));
  if (sent != KStatus::OK) return sent;
  const uint32_t deadline = millis() + timeoutMs;
  const KStatus received = receiveFrame(resp, timeoutMs, &deadline);
  if (received != KStatus::OK) return received;
  if (resp.len == 3 && resp.data[0] == 0x7F && resp.data[1] == 0x82) {
    resp.nrc = resp.data[2];
    return KStatus::NEGATIVE;
  }
  return resp.len == 1 && resp.data[0] == 0xC2 ? KStatus::OK : KStatus::BAD_FORMAT;
}

// Passive receive only; gaps separate captured frames.
void sniffPoll() {
  while (K.available()) {
    if (sniffLen < sizeof(sniffBuf)) sniffBuf[sniffLen++] = (uint8_t)K.read();
    else K.read();
    sniffLastByteMs = millis();
  }

  if (sniffLen && millis() - sniffLastByteMs > 10) {
    logLine("..", sniffBuf, sniffLen);
    sniffLen = 0;
  }
}

const char* statusText(KStatus s) {
  switch (s) {
    case KStatus::OK:           return "ok";
    case KStatus::NEGATIVE:     return "negative response";
    case KStatus::NO_ECHO:      return "no echo (transceiver or line)";
    case KStatus::BAD_ECHO:     return "incorrect echo (collision)";
    case KStatus::TIMEOUT:      return "no ECU response";
    case KStatus::BAD_CHECKSUM: return "incorrect checksum";
    case KStatus::BAD_FORMAT:   return "invalid response";
    case KStatus::CANCELLED:    return "request cancelled (closing)";
  }
  return "?";
}

static void pushLog(const char* line) {
  if (!logMutex) return;
  xSemaphoreTake(logMutex, portMAX_DELAY);
  strlcpy(logBuf[logHead], line, sizeof(logBuf[0]));
  logHead = (logHead + 1) % LOG_LINES;
  if (logCount < LOG_LINES) logCount++;
  xSemaphoreGive(logMutex);
}

// Store canonical text with timestamp; translate only the serial copy.
void logLine(const char* prefix, const uint8_t* bytes, size_t n) {
  char line[sizeof(logBuf[0])];

  int p = snprintf(line, sizeof(line), "%lu.%03lu %s",
                   (unsigned long)(millis() / 1000), (unsigned long)(millis() % 1000), prefix);
  for (size_t i = 0; i < n && p < (int)sizeof(line) - 4; i++)
    p += snprintf(line + p, sizeof(line) - p, " %02X", bytes[i]);
  pushLog(line);
  Serial.println(i18n::translate(line).c_str());
}

void logText(const char* text) {
  char line[sizeof(logBuf[0])];
  snprintf(line, sizeof(line), "%lu.%03lu %s",
           (unsigned long)(millis() / 1000), (unsigned long)(millis() % 1000), text);
  pushLog(line);
  Serial.println(i18n::translate(line).c_str());
}

// Return oldest-to-newest entries under the log mutex.
String logJson() {
  String out = "[";
  if (!logMutex) return "[]";
  xSemaphoreTake(logMutex, portMAX_DELAY);

  for (size_t i = 0; i < logCount; i++) {
    size_t idx = (logHead + LOG_LINES - logCount + i) % LOG_LINES;
    if (i) out += ',';
    out += '"'; out += logBuf[idx]; out += '"';
  }
  xSemaphoreGive(logMutex);
  out += ']';
  return out;
}

}
