// SPDX-License-Identifier: GPL-3.0-only
// K-line physical layer (UART2 and TJA1021) and KWP2000 transport.
// Handles framing, echo verification, checksums and timeouts. Vehicle-specific
// session logic belongs to td5.cpp. KResponse contains payload bytes only,
// including the response SID but excluding addressing, length and checksum.
#pragma once
#include <Arduino.h>

enum class KStatus : uint8_t {
  OK,
  NEGATIVE,
  NO_ECHO,
  BAD_ECHO,
  TIMEOUT,
  BAD_CHECKSUM,
  BAD_FORMAT,
  CANCELLED
};

struct KResponse {
  uint8_t data[64];
  uint8_t len = 0;
  uint8_t nrc = 0;
};

namespace kline {

void begin();

void transceiverEnable(bool on);

void fastInit(uint32_t idleMs);

struct SlowInitReport {
  uint16_t samples = 0;
  uint16_t lowSamples = 0;
  uint16_t riseInLow = 0;
  uint16_t lowInHigh = 0;
  int16_t sync = -1;
  int16_t kw1 = -1, kw2 = -1, inv = -1;
};

KStatus slowInit(uint8_t addr, uint32_t idleMs, SlowInitReport& rep);

KStatus requestAddressed(uint8_t target, uint8_t source,
                         const uint8_t* data, uint8_t len, KResponse& resp);

KStatus request(const uint8_t* data, uint8_t len, KResponse& resp,
                uint32_t firstByteTimeoutMs = 0, bool (*cancelBeforeTx)() = nullptr);

KStatus stopCommunication(KResponse& resp, uint32_t timeoutMs);

void sniffPoll();

const char* statusText(KStatus s);

void logLine(const char* prefix, const uint8_t* bytes, size_t n);
void logText(const char* text);
String logJson();

}
