// SPDX-License-Identifier: GPL-3.0-only
// Diagnostic sessions and polling for the Discovery 2 Td5.
// ECU: fast init, StartCommunication, session A0, SecurityAccess, then 21 reads.
// SLABS: fast init, confirmation 1A 8A, then one polling cycle per second.
// SLABS requires a stationary vehicle; after movement it may remain silent
// until the ignition is cycled. Failed attempts require 28 seconds of silence.
// BCU: 5-baud slow init, identification 1A 80, keepalive 3E 01 every 2 seconds.
// Developer mode gates BCU SecurityAccess and all actuator/clear operations;
// the BCU itself can be read without it.
// BCU connects read-only and unauthenticated: many reads answer without
// SecurityAccess. BCU SecurityAccess is optional and runs only on an explicit
// request, one attempt each. Unknown byte mappings and all-zero replies remain raw.
// Stop and module changes cancel queued work before one bounded 82 exchange.
// Protocol-data attribution and licensing are documented in NOTICE.md.
#include "td5.h"
#include "kline.h"
#include "config.h"
#include "td5_security.h"
#include "bcu_reads.h"
#include "bcu_protocol.h"
#include <freertos/FreeRTOS.h>
#include <freertos/queue.h>

#ifndef BCU_DISABLE_LOCAL_KEYGEN
#  include "bcu_keygen.h"
#endif
#ifdef BCU_KEYGEN_AVAILABLE
#  include <mbedtls/sha256.h>
#endif
#include <freertos/semphr.h>

// Offsets follow 61 <LID>. Candidate flags preserve uncertainty in the UI.
const Td5Signal TD5_SIGNALS[] = {

  {0x09,  0, SigKind::U16, 0,  0, 1.0f,    0.0f,   false, "rpm",        "Engine speed",            "rpm",  "Engine", Module::ECU},
  {0x21,  0, SigKind::S16, 0,  0, 1.0f,    0.0f,   false, "rpm_err",    "Idle speed error",   "rpm",  "Engine", Module::ECU},
  {0x0D,  0, SigKind::U8,  0,  0, 1.0f,    0.0f,   false, "speed",      "Speed",              "km/h", "Engine", Module::ECU},
  {0x1C,  4, SigKind::U16, 0,  0, 0.1f,    0.0f,   false, "maf",        "Air flow (measured)","kg/h", "Engine", Module::ECU},
  {0x1C,  6, SigKind::U16, 0,  0, 0.001f,  0.0f,   true,  "maf_v",      "Air flow sensor voltage",     "V",    "Engine", Module::ECU},
  {0x1D,  4, SigKind::U16, 0,  0, 0.1f, -515.0f,   true,  "maf_calc",   "Air flow (calculated)","kg/h","Engine", Module::ECU},
  {0x1D, 15, SigKind::U8,  0,  0, 0.392157f, 0.0f, true,  "egr_mod",    "EGR modulator",         "%",    "Engine", Module::ECU},
  {0x1D, 17, SigKind::U8,  0,  0, 0.392157f, 0.0f, true,  "wg_mod",     "Wastegate modulator",   "%",    "Engine", Module::ECU},
  {0x37,  0, SigKind::U16, 0,  0, 0.01f,   0.0f,   true,  "egr_pos",    "EGR position",          "%",    "Engine", Module::ECU},
  {0x38,  0, SigKind::U16, 0,  0, 0.01f,   0.0f,   true,  "wg_pos",     "Wastegate position",    "%",    "Engine", Module::ECU},
  {0x45,  0, SigKind::U16, 0,  0, 0.01f,   0.0f,   true,  "egr_inlet",  "EGR throttle",           "%",    "Engine", Module::ECU},

  {0x1C,  0, SigKind::U16, 0,  0, 0.0001f, 0.0f,   false, "map",        "Manifold pressure",   "bar",  "Pressures", Module::ECU},
  {0x23,  0, SigKind::U16, 0,  0, 0.0001f, 0.0f,   false, "amb",        "Ambient pressure",     "bar",  "Pressures", Module::ECU},
  {0x23,  2, SigKind::U16, 0,  0, 0.0001f, 0.0f,   false, "Ambient pressure 2",       "Pressione ambiente 2",   "bar",  "Pressures", Module::ECU},

  {0x1A,  0, SigKind::U16, 0,  0, 0.1f, -273.2f,   false, "ect",        "Coolant", "°C",   "Temperatures", Module::ECU},
  {0x1A,  4, SigKind::U16, 0,  0, 0.1f, -273.2f,   false, "iat",        "Intake air",          "°C",   "Temperatures", Module::ECU},
  {0x1A, 12, SigKind::U16, 0,  0, 0.1f, -273.2f,   false, "fuel_t",     "Diesel fuel",                "°C",   "Temperatures", Module::ECU},
  {0x1A,  8, SigKind::U16, 0,  0, 0.1f, -273.2f,   true,  "ext_t",      "Outside",                "°C",   "Temperatures", Module::ECU},
  {0x1A,  2, SigKind::U16, 0,  0, 0.001f,  0.0f,   true,  "ect_v",      "Coolant sensor voltage","V",   "Temperatures", Module::ECU},
  {0x1A,  6, SigKind::U16, 0,  0, 0.001f,  0.0f,   true,  "iat_v",      "Air sensor voltage",  "V",    "Temperatures", Module::ECU},
  {0x1A, 14, SigKind::U16, 0,  0, 0.001f,  0.0f,   true,  "fuel_v",     "Fuel sensor voltage","V",   "Temperatures", Module::ECU},

  {0x10,  0, SigKind::U16, 0,  0, 0.001f,  0.0f,   false, "batt",       "Battery",               "V",    "Electrical", Module::ECU},
  {0x10,  2, SigKind::U16, 0,  0, 0.001f,  0.0f,   true,  "batt2",      "Battery (direct)",     "V",    "Electrical", Module::ECU},

  {0x1B,  0, SigKind::U16, 0,  0, 0.001f,  0.0f,   false, "ped1",       "Pedal track 1",         "V",    "Accelerator", Module::ECU},
  {0x1B,  2, SigKind::U16, 0,  0, 0.001f,  0.0f,   false, "ped2",       "Pedal track 2",         "V",    "Accelerator", Module::ECU},
  {0x1B,  4, SigKind::U16, 0, 10, 0.001f,  0.0f,   false, "ped3",       "Pedal track 3",         "V",    "Accelerator", Module::ECU},
  {0x1B,  6, SigKind::U16, 0, 10, 0.01f,   0.0f,   false, "ped_pct",    "Pedal",                 "%",    "Accelerator", Module::ECU},
  {0x1B,  8, SigKind::U16, 0, 10, 0.001f,  0.0f,   false, "ped_sup",    "Pedal supply",   "V",    "Accelerator", Module::ECU},
  {0x1B,  4, SigKind::U16, 0,  8, 0.01f,   0.0f,   true,  "ped_pct",    "Pedal",                 "%",    "Accelerator", Module::ECU},
  {0x1B,  6, SigKind::U16, 0,  8, 0.001f,  0.0f,   false, "ped_sup",    "Pedal supply",   "V",    "Accelerator", Module::ECU},

  {0x1D,  6, SigKind::U16, 0,  0, 0.01f,   0.0f,   false, "inj",        "Injected quantity",    "mg",   "Injection", Module::ECU},
  {0x1D,  0, SigKind::U16, 0,  0, 0.01f,   0.0f,   true,  "demand",     "Driver demand",   "mg",   "Injection", Module::ECU},
  {0x1D, 10, SigKind::U16, 0,  0, 0.01f,   0.0f,   true,  "smoke",      "Smoke limit",       "mg",   "Injection", Module::ECU},
  {0x1D, 12, SigKind::U16, 0,  0, 0.01f,   0.0f,   true,  "torque",     "Torque limit",          "mg",   "Injection", Module::ECU},
  {0x40,  0, SigKind::S16, 0,  0, 1.0f,    0.0f,   false, "bal1",       "Cylinder 1 balance",   "",     "Injection", Module::ECU},
  {0x40,  2, SigKind::S16, 0,  0, 1.0f,    0.0f,   false, "bal2",       "Cylinder 2 balance",   "",     "Injection", Module::ECU},
  {0x40,  4, SigKind::S16, 0,  0, 1.0f,    0.0f,   false, "bal3",       "Cylinder 3 balance",   "",     "Injection", Module::ECU},
  {0x40,  6, SigKind::S16, 0,  0, 1.0f,    0.0f,   false, "bal4",       "Cylinder 4 balance",   "",     "Injection", Module::ECU},
  {0x40,  8, SigKind::S16, 0,  0, 1.0f,    0.0f,   false, "bal5",       "Cylinder 5 balance",   "",     "Injection", Module::ECU},

  {0x1E,  1, SigKind::BIT, 7,  0, 1.0f,    0.0f,   false, "brake",      "Brake (primary)",     "",     "Inputs", Module::ECU},
  {0x1E,  0, SigKind::BIT, 0,  0, 1.0f,    0.0f,   false, "brake2",     "Brake (secondary)",     "",     "Inputs", Module::ECU},
  {0x1E,  0, SigKind::BIT, 2,  0, 1.0f,    0.0f,   false, "cruise",     "Cruise: switch",   "",     "Inputs", Module::ECU},
  {0x1E,  0, SigKind::BIT, 3,  0, 1.0f,    0.0f,   false, "cruise_set", "Cruise: SET",            "",     "Inputs", Module::ECU},
  {0x1E,  0, SigKind::BIT, 4,  0, 1.0f,    0.0f,   false, "cruise_res", "Cruise: RESUME",         "",     "Inputs", Module::ECU},
  {0x36,  1, SigKind::BIT, 2,  0, 1.0f,    0.0f,   false, "fuel_pump",  "Fuel pump relay",    "",     "Inputs", Module::ECU},

  {0x54,  0, SigKind::U8,  0,  0, 1.0f,    0.0f,   false, "sl_h_l",     "Rear left height", "",     "SLABS: suspension", Module::SLABS},
  {0x54,  1, SigKind::U8,  0,  0, 1.0f,    0.0f,   false, "sl_h_r",     "Rear right height",   "",     "SLABS: suspension", Module::SLABS},
  {0x56,  0, SigKind::BIT, 0,  0, 1.0f,    0.0f,   false, "sl_door",    "Doors",                  "",     "SLABS: inputs",    Module::SLABS},
  {0x42,  0, SigKind::BIT, 3,  0, 1.0f,    0.0f,   false, "sl_rev",     "Reverse",            "",     "SLABS: inputs",    Module::SLABS},
  {0x42,  0, SigKind::BIT, 0,  0, 1.0f,    0.0f,   false, "sl_neutral", "Neutral",                  "",     "SLABS: inputs",    Module::SLABS},
  {0x42,  0, SigKind::BIT, 4,  0, 1.0f,    0.0f,   false, "sl_cdl",     "Differential lock",   "",     "SLABS: inputs",    Module::SLABS},
  {0x42,  0, SigKind::BIT, 2,  0, 1.0f,    0.0f,   true,  "sl_low",     "Low range",                "",     "SLABS: inputs",    Module::SLABS},
  {0x48,  0, SigKind::U16, 0,  0, 1.0f,    0.0f,   true,  "sl_brake",   "Brake (raw)",         "",     "SLABS: inputs",    Module::SLABS},
  {0x44, 12, SigKind::U8,  0,  0, 0.0625f, 0.0f,   false, "sl_batt",    "Battery",               "V",    "SLABS: electrical",   Module::SLABS},
  {0x44, 13, SigKind::U8,  0,  0, 0.0625f, 0.0f,   false, "sl_supply",  "Control unit supply","V",   "SLABS: electrical",   Module::SLABS},
};
const size_t TD5_SIGNAL_COUNT = sizeof(TD5_SIGNALS) / sizeof(TD5_SIGNALS[0]);

// ECU StartRoutine identifiers and payloads; not BCU action frames.
const Td5Actuator TD5_ACTUATORS[] = {
  {"fuel_pump",   "Fuel pump",        0xA1, {0xFF},                    1},
  {"mil_lamp",    "MIL indicator",             0xA2, {0xFF},                    1},
  {"ac_clutch",   "AC clutch",          0xA3, {0xFF},                    1},
  {"ac_fan",      "AC fan",           0xA4, {0xFF},                    1},
  {"glow_plugs",  "Glow plugs",           0xB3, {0xFF},                    1},
  {"rev_counter", "Tachometer",            0xB7, {0xFF},                    1},
  {"temp_gauge",  "Temperature gauge", 0xBA, {0xFF},                    1},
  {"egr",         "EGR throttle",         0xBD, {0xFF,0x00,0xFA,0x13,0x88},5},
  {"wastegate",   "Turbo wastegate",      0xBE, {0xFF,0x00,0x0A,0x13,0x88},5},
  {"inj1",        "Injector 1",          0xC2, {0x01},                    1},
  {"inj2",        "Injector 2",          0xC2, {0x02},                    1},
  {"inj3",        "Injector 3",          0xC2, {0x03},                    1},
  {"inj4",        "Injector 4",          0xC2, {0x04},                    1},
  {"inj5",        "Injector 5",          0xC2, {0x05},                    1},
};
const size_t TD5_ACTUATOR_COUNT = sizeof(TD5_ACTUATORS) / sizeof(TD5_ACTUATORS[0]);
constexpr uint8_t ROUTINE_CLEAR_FAULTS = 0xDD;
constexpr uint8_t ROUTINE_IMMO_START   = 0xC0;

static const uint8_t POLL_LIDS[] = {0x0D, 0x10, 0x1A, 0x1B, 0x1C, 0x1D, 0x21, 0x23,
                                    0x40, 0x1E, 0x36, 0x37, 0x38, 0x45};
constexpr size_t POLL_COUNT = sizeof(POLL_LIDS);
constexpr uint8_t LID_FAULTS = 0x3B;
constexpr size_t FAULT_LEN = 35;

constexpr uint8_t SLABS_LID_HEIGHTS = 0x54;
static const uint8_t SLABS_EXTRA_LIDS[] = {0x42, 0x44, 0x56, 0x48};
constexpr size_t SLABS_EXTRA_COUNT = sizeof(SLABS_EXTRA_LIDS);
constexpr uint8_t SLABS_LID_LOGGED  = 0x11;
constexpr uint8_t SLABS_LID_CURRENT = 0x47;
constexpr size_t SLABS_FAULT_LEN = 16;

namespace td5 {

struct Shared {
  Td5State state = Td5State::STOPPED;
  Module module = Module::ECU;
  char msg[192] = "Starting";
  uint8_t kw1 = 0, kw2 = 0;
  bool security = false;
  uint32_t okCount = 0, errCount = 0;
  float value[64];
  uint32_t stamp[64];
  uint8_t faults[FAULT_LEN];
  uint32_t faultStamp = 0;
  uint32_t lastEcuOk = 0;

  bool idRead = false;
  char vin[20] = "";
  char build[12] = "";
  char sw[14] = "";
  char part[16] = "";
  int immob = -1;

  bool devMode = false;

  char secFail[160] = "";
  uint16_t secFailCount = 0;

  bool bcuUnlockPending = false;
  int bcuActionPending = -1;
  bool bcuActionBusy = false;
  int bcuLastAction = -1;
  char bcuActionReply[200] = "";
  char bcuActionStatus[64] = "";
  bool bcuSeedSwap = false;

  char slabsId[52] = "";
  uint8_t slLogged[SLABS_FAULT_LEN];
  uint8_t slCurrent[SLABS_FAULT_LEN];
  uint32_t slFaultStamp = 0;

  char bcuInit[112] = "";
  char bcuId[64] = "";
  char bcuFaults[112] = "";
  uint32_t bcuFaultStamp = 0;

  char bcuPages[3][100] = {"", "", ""};
  uint32_t bcuPagesStamp = 0;
  bcu::Scan bcuScan;
};
static Shared S;
static SemaphoreHandle_t mtx;
static QueueHandle_t cmdQueue;

static uint8_t attempt = 0;
static uint32_t waitUntil = 0;
static uint8_t consecErr = 0;
static size_t pollIdx = 0;
static bool pollRpmNext = true;
static uint32_t lidDisabled = 0;
static bool faultRequest = false;
static bool secRetryReq = false;
static bool pagesRequest = false;
static QueueHandle_t actQueue;
static int8_t clearReq = 0;
static uint32_t slabsNextPoll = 0;
static size_t slabsExtraIdx = 0;
static uint32_t bcuNextPoll = 0;

static bool closeNeedsStop = false;
static Td5Cmd afterClose = Td5Cmd::DISCONNECT;

static_assert(sizeof(TD5_SIGNALS) / sizeof(TD5_SIGNALS[0]) <= 64, "increase value[]/stamp[]");

static void lock()   { xSemaphoreTake(mtx, portMAX_DELAY); }
static void unlock() { xSemaphoreGive(mtx); }

static bool sessionClosing() {
  lock(); const bool closing = S.state == Td5State::CLOSING; unlock();
  return closing;
}

// Accept Stop/module changes even with full queues. Discard old session work.
static bool requestSessionClose(Td5Cmd c) {
  lock();
  if (S.module == Module::SLABS || S.state == Td5State::STOPPED || S.state == Td5State::SNIFFING) {
    unlock(); return false;
  }
  const bool transition = c == Td5Cmd::DISCONNECT || c == Td5Cmd::CONNECT ||
    c == Td5Cmd::CONNECT_SLABS || c == Td5Cmd::CONNECT_BCU ||
    c == Td5Cmd::SNIFF_ON || c == Td5Cmd::SNIFF_OFF;
  if (S.state == Td5State::CLOSING) {
    if (transition && c != Td5Cmd::DISCONNECT && c != Td5Cmd::SNIFF_OFF) afterClose = c;
    unlock(); return true;
  }
  if (!transition) {
    unlock(); return false;
  }
  closeNeedsStop = closeNeedsStop || S.state == Td5State::CONNECTED;
  afterClose = c == Td5Cmd::SNIFF_OFF ? Td5Cmd::DISCONNECT : c;
  S.state = Td5State::CLOSING;
  S.security = false;
  S.bcuUnlockPending = false;
  S.bcuActionPending = -1;
  S.bcuScan.stop();
  const bool bcu = S.module == Module::BCU;
  strlcpy(S.msg, bcu ? "BCU closing" : "ECU closing", sizeof(S.msg));
  if (cmdQueue) xQueueReset(cmdQueue);
  if (actQueue) xQueueReset(actQueue);
  unlock();
  digitalWrite(PIN_LED, LOW);
  kline::logText(bcu ? "BCU closing: no new requests"
                     : "ECU closing: no new requests");
  return true;
}

// Check cancellation before every request, including multi-request operations.
static KStatus sessionRequest(const uint8_t* p, uint8_t n, KResponse& r) {
  if (sessionClosing()) { r = KResponse{}; return KStatus::CANCELLED; }
  return kline::request(p, n, r, 0, sessionClosing);
}

static const char* statusText(KStatus st, Module m) {
  if (st == KStatus::TIMEOUT)
    return m == Module::BCU ? "no BCU response" : m == Module::SLABS ? "no SLABS response"
                                                                          : "no ECU response";
  return kline::statusText(st);
}

// Record a failed attempt once; the UI must explicitly request the next one.
static void setSecFail(const char* why) {
  lock();
  if (S.state == Td5State::CLOSING) { unlock(); return; }
  strlcpy(S.secFail, why ? why : "", sizeof(S.secFail));
  if (S.secFail[0]) S.secFailCount++;
  unlock();
}
static bool secFailed() { lock(); const bool f = S.secFail[0] != '\0'; unlock(); return f; }

// Clear session authorization and pending actions when leaving CONNECTED.
static void setState(Td5State st, const char* msg) {
  lock();
  if (S.state == Td5State::CLOSING) { unlock(); return; }
  S.state = st;
  if (st != Td5State::CONNECTED) {
    S.security = false;
    S.bcuUnlockPending = S.bcuActionBusy = false;
    S.bcuActionPending = -1;
    S.bcuLastAction = -1;
    S.bcuActionReply[0] = S.bcuActionStatus[0] = 0;
    if (actQueue) xQueueReset(actQueue);
    clearReq = 0;
  }
  if (msg) strlcpy(S.msg, msg, sizeof(S.msg));
  unlock();
  if (msg) kline::logText(msg);
  digitalWrite(PIN_LED, st == Td5State::CONNECTED ? HIGH : LOW);
}

static void setMsg(const char* msg) {
  lock();
  if (S.state == Td5State::CLOSING) { unlock(); return; }
  strlcpy(S.msg, msg, sizeof(S.msg)); unlock();
  kline::logText(msg);
}

// Match module, LID and payload variant; reject unavailable byte offsets.
static void decodeLid(Module mod, uint8_t lid, const uint8_t* d, uint8_t n) {
  const uint32_t now = millis();
  lock();
  for (size_t i = 0; i < TD5_SIGNAL_COUNT; i++) {
    const Td5Signal& s = TD5_SIGNALS[i];
    if (s.module != mod || s.lid != lid) continue;
    if (s.needLen && s.needLen != n) continue;
    float raw;
    switch (s.kind) {
      case SigKind::U8:
        if (s.offset + 1 > n) continue;
        raw = d[s.offset];
        break;
      case SigKind::U16:
        if (s.offset + 2 > n) continue;
        raw = (uint16_t)((d[s.offset] << 8) | d[s.offset + 1]);
        break;
      case SigKind::S16:
        if (s.offset + 2 > n) continue;
        raw = (int16_t)((d[s.offset] << 8) | d[s.offset + 1]);
        break;
      case SigKind::BIT:
        if (s.offset + 1 > n) continue;
        raw = (d[s.offset] >> s.bit) & 1;
        break;
      default: continue;
    }
    S.value[i] = raw * s.scale + s.bias;
    S.stamp[i] = now;
  }
  unlock();
}

static void countResult(bool ok) {
  lock();
  if (ok) { S.okCount++; S.lastEcuOk = millis(); } else S.errCount++;
  unlock();
}

static void bcd(const uint8_t* d, uint8_t n, char* out, size_t cap) {
  size_t p = 0;
  for (uint8_t i = 0; i < n && p + 2 < cap; i++) {
    out[p++] = '0' + (d[i] >> 4);
    out[p++] = '0' + (d[i] & 0x0F);
  }
  out[p] = 0;
}

static void ascii(const uint8_t* d, uint8_t n, char* out, size_t cap) {
  size_t p = 0;
  for (uint8_t i = 0; i < n && p + 1 < cap; i++)
    out[p++] = (d[i] >= 0x20 && d[i] < 0x7F) ? (char)d[i] : ' ';
  out[p] = 0;
}

static void readIdentity() {
  KResponse r;
  char vin[20] = "", build[12] = "", sw[14] = "", part[16] = "";

  const uint8_t req87[] = {0x1A, 0x87};
  if (sessionRequest(req87, sizeof(req87), r) == KStatus::OK && r.len >= 2) {
    const uint8_t* d = r.data + 2;
    const uint8_t n = r.len - 2;
    char serial[16] = "";
    if (n >= 11) ascii(d, 11, vin, sizeof(vin));
    if (n >= 14) { bcd(d + 11, 3, serial, sizeof(serial)); strlcat(vin, serial, sizeof(vin)); }
    if (n >= 19) {
      char dmy[12]; bcd(d + 15, 4, dmy, sizeof(dmy));
      if (strlen(dmy) == 8)
        snprintf(build, sizeof(build), "%.4s-%.2s-%.2s", dmy + 4, dmy + 2, dmy);
    }
    if (n >= 26) {
      char a[4], b[8]; ascii(d + 20, 3, a, sizeof(a)); bcd(d + 23, 3, b, sizeof(b));
      snprintf(sw, sizeof(sw), "%s%s", a, b);
    }
  }

  const uint8_t req9A[] = {0x1A, 0x9A};
  if (sessionRequest(req9A, sizeof(req9A), r) == KStatus::OK && r.len >= 8) {
    const uint8_t* d = r.data + 2;
    char a[4], b[8]; ascii(d, 3, a, sizeof(a)); bcd(d + 3, 3, b, sizeof(b));
    snprintf(part, sizeof(part), "%s%s", a, b);
  }

  lock();
  strlcpy(S.vin, vin, sizeof(S.vin));
  strlcpy(S.build, build, sizeof(S.build));
  strlcpy(S.sw, sw, sizeof(S.sw));
  strlcpy(S.part, part, sizeof(S.part));
  S.idRead = true;
  unlock();
}

static void readImmobiliser() {
  KResponse r;
  const uint8_t start[] = {0x31, ROUTINE_IMMO_START};
  sessionRequest(start, sizeof(start), r);
  const uint8_t result[] = {0x33, ROUTINE_IMMO_START};
  if (sessionRequest(result, sizeof(result), r) == KStatus::OK && r.len >= 3) {
    lock(); S.immob = r.data[2]; unlock();
  }
}

static Module curModule() {
  lock(); Module m = S.module; unlock();
  return m;
}

static bool ecuSecurityAccess() {
  char m[192];
  KResponse r;
  const uint8_t seedReq[] = {0x27, 0x01};
  KStatus st = sessionRequest(seedReq, sizeof(seedReq), r);
  if (sessionClosing()) return false;
  bool secOk = false;
  if (st == KStatus::OK && r.len >= 4) {
    const uint16_t seed = (r.data[2] << 8) | r.data[3];
    uint16_t key;
    if (td5ComputeKey(seed, key)) {
      const uint8_t keyMsg[] = {0x27, 0x02, (uint8_t)(key >> 8), (uint8_t)(key & 0xFF)};
      st = sessionRequest(keyMsg, sizeof(keyMsg), r);
      secOk = (st == KStatus::OK);
      if (!secOk) {
        if (st == KStatus::NEGATIVE) snprintf(m, sizeof(m), "ECU: key rejected (NRC %02X)", r.nrc);
        else snprintf(m, sizeof(m), "ECU 27 02: %s", kline::statusText(st));
      }
    } else {
      snprintf(m, sizeof(m), "ECU: cannot calculate a key for this seed");
    }
  } else if (st == KStatus::NEGATIVE) {
    snprintf(m, sizeof(m), "ECU: seed rejected (NRC %02X)", r.nrc);
  } else {
    snprintf(m, sizeof(m), "ECU 27 01: %s", kline::statusText(st));
  }
  lock();
  if (S.state == Td5State::CLOSING) { unlock(); return false; }
  S.security = secOk; unlock();
  setSecFail(secOk ? "" : m);
  setMsg(secOk ? "ECU: SecurityAccess confirmed" : m);
  countResult(secOk);
  return secOk;
}

static bool openEcuSession() {
  if (sessionClosing()) return false;
  KResponse r;
  KStatus st;
  char m[192];

  kline::fastInit(attempt == 0 ? T_IDLE_FIRST_MS : T_IDLE_RETRY_MS);

  if (sessionClosing()) return false;

  const uint8_t startComm[] = {0x81};
  st = kline::requestAddressed(ECU_ADDR, TESTER_ADDR, startComm, sizeof(startComm), r);
  lock();
  if ((st == KStatus::OK && r.len >= 3) || st == KStatus::NEGATIVE) closeNeedsStop = true;
  const bool closing = S.state == Td5State::CLOSING;
  unlock();
  if (closing) return false;
  if (st == KStatus::OK && r.len >= 3) {
    lock(); S.kw1 = r.data[1]; S.kw2 = r.data[2]; unlock();
  } else if (st == KStatus::NEGATIVE) {

    setMsg("StartCommunication rejected: trying to continue");
  } else {
    snprintf(m, sizeof(m), "StartCommunication: %s", kline::statusText(st));
    setMsg(m);
    countResult(false);
    return false;
  }
  countResult(true);

  const uint8_t diag[] = {0x10, DIAG_SESSION_TD5};
  st = sessionRequest(diag, sizeof(diag), r);
  if (sessionClosing()) return false;
  if (st != KStatus::OK) {
    snprintf(m, sizeof(m), "StartDiagnosticSession: %s (NRC %02X)", kline::statusText(st), r.nrc);
    setMsg(m);
    countResult(false);
    return false;
  }
  countResult(true);

  if (!secFailed()) ecuSecurityAccess();
  else {
    lock(); S.security = false; unlock();
    setMsg("ECU connected without SecurityAccess: confirm a retry on the page");
  }

  consecErr = 0;
  return true;
}

static KStatus readLid(uint8_t lid, KResponse& r) {
  const uint8_t req[] = {0x21, lid};
  KStatus st = sessionRequest(req, sizeof(req), r);
  if (st == KStatus::OK && (r.len < 2 || r.data[1] != lid)) st = KStatus::BAD_FORMAT;
  return st;
}

static void handleResult(uint8_t lid, KStatus st, const KResponse& r, int pollSlot) {
  if (sessionClosing()) return;
  if (st == KStatus::OK) {
    consecErr = 0;
    countResult(true);
    return;
  }
  if (st == KStatus::NEGATIVE) {

    countResult(true);
    consecErr = 0;
    char m[192];
    if (r.nrc == 0x33) {
      snprintf(m, sizeof(m), "21 %02X: access denied (SecurityAccess required)", lid);
    } else {
      snprintf(m, sizeof(m), "21 %02X unsupported (NRC %02X): excluded", lid, r.nrc);
      if (pollSlot >= 0) lidDisabled |= (1UL << pollSlot);
    }
    setMsg(m);
    return;
  }
  countResult(false);
  consecErr++;
}

static void runRoutine(uint8_t routine, const uint8_t* params, uint8_t nparams, const char* label) {
  uint8_t req[24];
  size_t n = 0;
  req[n++] = 0x31;
  req[n++] = routine;
  for (uint8_t i = 0; i < nparams && n < sizeof(req); i++) req[n++] = params[i];
  KResponse r;
  KStatus st = sessionRequest(req, n, r);
  char m[192];
  if (st == KStatus::OK) snprintf(m, sizeof(m), "%s: executed", label);
  else if (st == KStatus::NEGATIVE) snprintf(m, sizeof(m), "%s: rejected (NRC %02X)", label, r.nrc);
  else snprintf(m, sizeof(m), "%s: %s", label, kline::statusText(st));
  setMsg(m);
  countResult(st == KStatus::OK || st == KStatus::NEGATIVE);
}

static void pollEcu() {
  lock(); const bool connected = S.module == Module::ECU && S.state == Td5State::CONNECTED; unlock();
  if (!connected) return;
  KResponse r;

  if (secRetryReq) {
    secRetryReq = false;
    ecuSecurityAccess();
    return;
  }

  int8_t actIdx;
  if (actQueue && xQueueReceive(actQueue, &actIdx, 0) == pdTRUE &&
      actIdx >= 0 && (size_t)actIdx < TD5_ACTUATOR_COUNT) {
    lock();
    const bool allowed = S.devMode;
    unlock();
    if (!allowed) { setMsg("ECU action cancelled: developer mode off"); return; }
    const Td5Actuator& a = TD5_ACTUATORS[actIdx];
    runRoutine(a.routine, a.params, a.nparams, a.label);
    return;
  }

  if (clearReq) {
    clearReq = 0;
    lock(); const bool dev = S.devMode; unlock();
    if (!dev) { setMsg("Clear cancelled: developer mode off"); return; }
    uint8_t zeros[18] = {0};
    runRoutine(ROUTINE_CLEAR_FAULTS, zeros, sizeof(zeros), "Clear faults");
    return;
  }

  if (faultRequest) {
    faultRequest = false;
    KStatus st = readLid(LID_FAULTS, r);
    if (st == KStatus::OK) {
      lock();
      memset(S.faults, 0, sizeof(S.faults));

      memcpy(S.faults, r.data + 2, min((size_t)(r.len - 2), FAULT_LEN));
      S.faultStamp = millis();
      unlock();
      setMsg("Faults read");
    }
    handleResult(LID_FAULTS, st, r, -1);
    return;
  }

  uint8_t lid;
  int slot = -1;
  if (pollRpmNext) {
    lid = 0x09;
  } else {

    for (size_t k = 0; k < POLL_COUNT; k++) {
      size_t i = (pollIdx + k) % POLL_COUNT;
      if (!(lidDisabled & (1UL << i))) { pollIdx = i; break; }
    }
    slot = (int)pollIdx;
    lid = POLL_LIDS[pollIdx];
    pollIdx = (pollIdx + 1) % POLL_COUNT;
  }
  pollRpmNext = !pollRpmNext;

  KStatus st = readLid(lid, r);
  if (st == KStatus::OK) decodeLid(Module::ECU, lid, r.data + 2, r.len - 2);
  handleResult(lid, st, r, slot);
}

static bool openSlabsSession() {
  KResponse r;
  char m[192];

  kline::fastInit(attempt == 0 ? T_IDLE_RETRY_MS : T_IDLE_FIRST_MS);

  const uint8_t startComm[] = {0x81};
  KStatus st = kline::requestAddressed(SLABS_ADDR, TESTER_ADDR, startComm, sizeof(startComm), r);
  const bool c1 = (st == KStatus::OK && r.len >= 3);
  if (c1) {
    lock(); S.kw1 = r.data[1]; S.kw2 = r.data[2]; unlock();
  } else if (st == KStatus::NEGATIVE) {

    setMsg("SLABS: StartCommunication rejected, trying confirmation");
  } else {
    snprintf(m, sizeof(m), "SLABS StartCommunication: %s", statusText(st, Module::SLABS));
    setMsg(m);
    countResult(false);
    return false;
  }
  countResult(true);

  vTaskDelay(pdMS_TO_TICKS(SLABS_CONFIRM_DELAY_MS));
  const uint8_t confirm[] = {0x1A, 0x8A};
  st = kline::request(confirm, sizeof(confirm), r);
  if (st == KStatus::OK && r.len >= 2) {
    char id[sizeof(S.slabsId)];
    size_t p = 0;
    for (uint8_t i = 2; i < r.len && p + 4 < sizeof(id); i++)
      p += snprintf(id + p, sizeof(id) - p, i > 2 ? " %02X" : "%02X", r.data[i]);
    id[p] = 0;
    lock(); strlcpy(S.slabsId, id, sizeof(S.slabsId)); S.security = false; unlock();
    countResult(true);
  } else {
    snprintf(m, sizeof(m), "SLABS confirmation 1A 8A: %s (NRC %02X)", statusText(st, Module::SLABS), r.nrc);
    setMsg(m);
    countResult(st == KStatus::NEGATIVE);
    if (!c1) return false;
  }
  consecErr = 0;
  return true;
}

static void readSlabsFaults() {
  KResponse r;
  uint8_t logged[SLABS_FAULT_LEN] = {0}, current[SLABS_FAULT_LEN] = {0};

  KStatus st1 = readLid(SLABS_LID_LOGGED, r);
  if (st1 == KStatus::OK) memcpy(logged, r.data + 2, min((size_t)(r.len - 2), SLABS_FAULT_LEN));
  handleResult(SLABS_LID_LOGGED, st1, r, -1);

  KStatus st2 = readLid(SLABS_LID_CURRENT, r);
  if (st2 == KStatus::OK) memcpy(current, r.data + 2, min((size_t)(r.len - 2), SLABS_FAULT_LEN));
  handleResult(SLABS_LID_CURRENT, st2, r, -1);

  if (st1 == KStatus::OK && st2 == KStatus::OK) {
    lock();
    memcpy(S.slLogged, logged, sizeof(logged));
    memcpy(S.slCurrent, current, sizeof(current));
    S.slFaultStamp = millis();
    unlock();
    setMsg("SLABS faults read");
  } else {
    setMsg("SLABS faults: read failed");
  }
}

static void pollSlabs() {
  if ((int32_t)(millis() - slabsNextPoll) < 0) { vTaskDelay(pdMS_TO_TICKS(20)); return; }
  slabsNextPoll = millis() + SLABS_POLL_PERIOD_MS;
  KResponse r;

  if (clearReq) {
    clearReq = 0;
    lock(); const bool dev = S.devMode; unlock();
    if (!dev) { setMsg("Clear cancelled: developer mode off"); return; }
    const uint8_t req[] = {0x14, 0xFF, 0xFF};
    KStatus st = kline::request(req, sizeof(req), r, SLABS_CLEAR_TIMEOUT_MS);
    char m[192];
    if (st == KStatus::OK) snprintf(m, sizeof(m), "SLABS faults cleared");
    else if (st == KStatus::NEGATIVE) snprintf(m, sizeof(m), "SLABS clear rejected (NRC %02X)", r.nrc);
    else snprintf(m, sizeof(m), "SLABS clear: %s", statusText(st, Module::SLABS));
    setMsg(m);
    countResult(st == KStatus::OK || st == KStatus::NEGATIVE);
    if (st == KStatus::OK) faultRequest = true;
    return;
  }
  if (faultRequest) {
    faultRequest = false;
    readSlabsFaults();
    return;
  }

  const uint8_t tp[] = {0x3E};
  kline::request(tp, sizeof(tp), r);

  KStatus st = readLid(SLABS_LID_HEIGHTS, r);
  if (st == KStatus::OK) decodeLid(Module::SLABS, SLABS_LID_HEIGHTS, r.data + 2, r.len - 2);
  handleResult(SLABS_LID_HEIGHTS, st, r, -1);

  for (size_t k = 0; k < SLABS_EXTRA_COUNT; k++) {
    size_t i = (slabsExtraIdx + k) % SLABS_EXTRA_COUNT;
    if (!(lidDisabled & (1UL << i))) { slabsExtraIdx = i; break; }
  }
  const size_t slot = slabsExtraIdx;
  if (lidDisabled & (1UL << slot)) return;
  slabsExtraIdx = (slabsExtraIdx + 1) % SLABS_EXTRA_COUNT;
  const uint8_t lid = SLABS_EXTRA_LIDS[slot];
  st = readLid(lid, r);
  if (st == KStatus::OK) { decodeLid(Module::SLABS, lid, r.data + 2, r.len - 2); countResult(true); }
  else if (st == KStatus::NEGATIVE) handleResult(lid, st, r, (int)slot);
  else countResult(false);
}

static void hexData(const KResponse& r, uint8_t from, char* out, size_t cap) {
  size_t p = 0;
  out[0] = 0;
  for (uint8_t i = from; i < r.len; i++) {
    const size_t chars = i > from ? 3 : 2;
    if (p + chars >= cap) break;
    p += snprintf(out + p, cap - p, i > from ? " %02X" : "%02X", r.data[i]);
  }
}

#ifdef BCU_KEYGEN_AVAILABLE

static bool bcuSecurityAccess() {
  lock(); const bool swap = S.bcuSeedSwap; unlock();
  const auto result = bcu::securityAccess(
    [](const uint8_t* p, uint8_t n, KResponse& r) { return sessionRequest(p, n, r); },
    bcuComputeKey, swap);
  lock();
  if (S.state == Td5State::CLOSING) { unlock(); return false; }
  S.security = result.unlocked;
  S.bcuUnlockPending = false;
  S.secFail[0] = '\0';
  // Earlier reads are kept: each row records whether it was authenticated.
  unlock();
  char msg[192];
  if (result.unlocked) {
    snprintf(msg, sizeof(msg), "BCU SecurityAccess confirmed, byte order %s", swap ? "swapped" : "normal");
  } else if (result.status == KStatus::NEGATIVE) {
    snprintf(msg, sizeof(msg), "BCU 27 %02X rejected (NRC %02X); no automatic retry",
             result.phase, result.reply.nrc);
  } else {
    snprintf(msg, sizeof(msg), "BCU 27 %02X: %s; unlock not confirmed",
             result.phase, statusText(result.status, Module::BCU));
  }
  setMsg(msg);
  if (!result.unlocked) setSecFail(msg);
  countResult(result.unlocked);
  return result.unlocked;
}
#endif

// Validate slow init and identification before any automatic unlock.
static bool openBcuSession() {
  if (sessionClosing()) return false;
  char m[192];
  kline::SlowInitReport rep;

  KStatus st = kline::slowInit(BCU_ADDR, attempt == 0 ? T_IDLE_RETRY_MS : T_IDLE_FIRST_MS, rep);

  lock();
  if (st == KStatus::OK) closeNeedsStop = true;
  const bool closing = S.state == Td5State::CLOSING;
  unlock();
  if (closing) return false;

  const char* line;
  if (rep.samples == 0)                         line = "line not checked";
  else if (rep.lowSamples && rep.riseInLow == rep.lowSamples)
                                                line = "LINE NEVER LOW: TJA1021 without 12 V or TXD not driven";
  else if (rep.riseInLow * 20 > rep.samples)    line = "LINE RISES during low bits (TJA1021 timeout)";
  else if (rep.lowInHigh * 20 > rep.samples)    line = "line low during high bits (other traffic?)";
  else                                          line = "5-baud bits valid";
  char got[40] = "";
  int p = 0;
  const int16_t rx[] = {rep.sync, rep.kw1, rep.kw2, rep.inv};
  for (int16_t v : rx) if (v >= 0) p += snprintf(got + p, sizeof(got) - p, "%02X ", v);
  snprintf(m, sizeof(m), "%s; received: %s", line, p ? got : "nothing");
  lock(); strlcpy(S.bcuInit, m, sizeof(S.bcuInit)); unlock();

  if (st != KStatus::OK) {
    snprintf(m, sizeof(m), "BCU slow init: %s", statusText(st, Module::BCU));
    setMsg(m);
    countResult(false);
    return false;
  }
  lock(); S.kw1 = rep.kw1; S.kw2 = rep.kw2; S.security = false; unlock();
  countResult(true);

  KResponse r;
  const uint8_t id[] = {0x1A, 0x80};
  st = sessionRequest(id, sizeof(id), r);
  if (sessionClosing()) return false;
  if (st == KStatus::OK) {
    char h[sizeof(S.bcuId)];
    hexData(r, 2, h, sizeof(h));
    lock(); strlcpy(S.bcuId, h, sizeof(S.bcuId)); unlock();
  } else {
    snprintf(m, sizeof(m), "BCU 1A 80: %s (NRC %02X)", statusText(st, Module::BCU), r.nrc);
    setMsg(m);
  }
  countResult(st == KStatus::OK || st == KStatus::NEGATIVE);
  consecErr = 0;
  return true;
}

// Send at most one scan block per polling interval and preserve keepalive.
static void pollBcu() {
  lock(); const bool connected = S.module == Module::BCU && S.state == Td5State::CONNECTED; unlock();
  if (!connected) return;
  if ((int32_t)(millis() - bcuNextPoll) < 0) { vTaskDelay(pdMS_TO_TICKS(20)); return; }
  bcuNextPoll = millis() + BCU_POLL_PERIOD_MS;
  KResponse r;

  const uint8_t tp[] = {0x3E, 0x01};
  KStatus st = sessionRequest(tp, sizeof(tp), r);
  if (sessionClosing()) return;
  const bool alive = (st == KStatus::OK || st == KStatus::NEGATIVE);
  countResult(alive);
  if (!alive) { consecErr++; return; }
  consecErr = 0;

#ifdef BCU_KEYGEN_AVAILABLE
  lock();
  const bool unlockPending = (S.bcuUnlockPending || secRetryReq) && S.devMode;
  unlock();
  secRetryReq = false;
  if (unlockPending) {
    bcuSecurityAccess();
    return;
  }
#endif

  lock();
  const int action = S.bcuActionPending;
  const bool allowed = bcu::actionAllowed(S.module == Module::BCU && S.state == Td5State::CONNECTED,
                                         S.security, S.devMode);
  S.bcuActionPending = -1;
  if (action >= 0) S.bcuActionBusy = true;
  unlock();
  if (action >= 0) {
    uint8_t req[6];
    if (allowed && bcu::actionPayload(action, req)) {

      r = KResponse{};
      st = sessionRequest(req, sizeof(req), r);
      if (sessionClosing()) return;
      char raw[200] = "";
      if (st == KStatus::OK || st == KStatus::NEGATIVE) hexData(r, 0, raw, sizeof(raw));

      if (st == KStatus::OK && (r.len < 1 || r.data[0] != 0x7B)) st = KStatus::BAD_FORMAT;
      if (st == KStatus::NEGATIVE && (r.len != 3 || r.data[1] != 0x3B)) st = KStatus::BAD_FORMAT;
      lock();
      S.bcuLastAction = action;
      strlcpy(S.bcuActionReply, raw, sizeof(S.bcuActionReply));
      strlcpy(S.bcuActionStatus, statusText(st, Module::BCU), sizeof(S.bcuActionStatus));
      if (st == KStatus::NEGATIVE && (r.nrc == 0x33 || r.nrc == 0x35)) S.security = false;
      unlock();
      countResult(st == KStatus::OK || st == KStatus::NEGATIVE);
      setMsg(st == KStatus::OK ? "BCU action: response received, check effect and raw response" :
                               "BCU action: outcome unconfirmed; no automatic retry");
    } else setMsg("BCU action cancelled: session or permission expired");
    lock(); S.bcuActionBusy = false; unlock();
    return;
  }

  if (faultRequest) {
    faultRequest = false;

    const uint8_t req[] = {0x18, 0x00, 0xFF, 0x00};
    KStatus st = sessionRequest(req, sizeof(req), r);
    if (sessionClosing()) return;
    char h[sizeof(S.bcuFaults)];
    if (st == KStatus::OK) hexData(r, 1, h, sizeof(h));
    else if (st == KStatus::NEGATIVE) snprintf(h, sizeof(h), "rejected: 7F 18 %02X", r.nrc);
    else snprintf(h, sizeof(h), "%s", statusText(st, Module::BCU));
    lock(); strlcpy(S.bcuFaults, h, sizeof(S.bcuFaults)); S.bcuFaultStamp = millis(); unlock();
    setMsg(st == KStatus::OK ? "BCU faults read (raw response)" : "BCU faults: see response");
    countResult(st == KStatus::OK || st == KStatus::NEGATIVE);
    if (st == KStatus::OK || st == KStatus::NEGATIVE) consecErr = 0; else consecErr++;
    return;
  }

  if (pagesRequest) {
    pagesRequest = false;

    static const uint8_t pageId[3][2] = {{0x08, 0x01}, {0x08, 0x02}, {0x08, 0x03}};
    bool anyOk = false;
    for (uint8_t p = 0; p < 3; ++p) {
      const uint8_t req[] = {0x22, pageId[p][0], pageId[p][1]};
      KResponse pr{};
      KStatus ps = sessionRequest(req, sizeof(req), pr);
      if (sessionClosing()) return;
      char h[sizeof(S.bcuPages[0])];
      if (ps == KStatus::OK)            hexData(pr, 0, h, sizeof(h));
      else if (ps == KStatus::NEGATIVE) snprintf(h, sizeof(h), "rejected: 7F 22 %02X", pr.nrc);
      else                              snprintf(h, sizeof(h), "%s", statusText(ps, Module::BCU));
      lock(); strlcpy(S.bcuPages[p], h, sizeof(S.bcuPages[p])); unlock();
      anyOk |= (ps == KStatus::OK || ps == KStatus::NEGATIVE);
      vTaskDelay(pdMS_TO_TICKS(P3_MIN_MS));
    }
    lock(); S.bcuPagesStamp = millis(); unlock();
    setMsg(anyOk ? "BCU pages read (raw response, unverified)"
                 : "BCU pages: no response");
    countResult(anyOk);
    if (anyOk) consecErr = 0; else consecErr++;
    return;
  }

  lock();
  const bool reading = S.bcuScan.state == bcu::ScanState::RUNNING;
  const uint8_t idx = S.bcuScan.next;
  unlock();
  if (!reading) return;
  const uint8_t req[] = {0x21, bcu::READ_LIDS[idx]};
  r = KResponse{};
  st = sessionRequest(req, sizeof(req), r);
  if (sessionClosing()) return;
  lock();
  S.bcuScan.accept(st, r, millis(), S.security);
  const KStatus result = S.bcuScan.rows[idx].status;
  const bool complete = S.bcuScan.state == bcu::ScanState::COMPLETE;
  unlock();
  countResult(result == KStatus::OK || result == KStatus::NEGATIVE);
  if (complete) setMsg("BCU read complete: results in Overview");
}

static void closeSession() {
  lock(); const bool open = S.state == Td5State::CONNECTED; unlock();
  if (!open) return;
  const uint8_t stop[] = {0x82};
  KResponse r;
  const KStatus st = kline::request(stop, sizeof(stop), r);
  kline::logText(st == KStatus::OK && r.len >= 1 && r.data[0] == 0xC2
                     ? "StopCommunication confirmed"
                     : "StopCommunication unconfirmed: session will expire");
}

static void finishSessionClose() {
  lock();
  if (S.state != Td5State::CLOSING) { unlock(); return; }
  const bool bcu = S.module == Module::BCU;
  const bool sendStop = closeNeedsStop;
  closeNeedsStop = false;
  unlock();
  faultRequest = secRetryReq = pagesRequest = false;
  clearReq = 0;
  bcuNextPoll = 0;

  char outcome[40] = "";
  if (sendStop) {
    KResponse r;
    const KStatus st = kline::stopCommunication(r, SESSION_CLOSE_TIMEOUT_MS);
    char detail[64];
    if (st == KStatus::OK) {
      strlcpy(detail, "confirmed (01 C2 C3)", sizeof(detail));
      strlcpy(outcome, "Stop confirmed", sizeof(outcome));
    } else if (st == KStatus::NEGATIVE) {
      snprintf(detail, sizeof(detail), "rejected (7F 82 %02X)", r.nrc);
      snprintf(outcome, sizeof(outcome), "Stop rejected (NRC %02X)", r.nrc);
    } else if (st == KStatus::TIMEOUT) {
      strlcpy(detail, "no response", sizeof(detail));
      strlcpy(outcome, "Stop without response", sizeof(outcome));
    } else {
      snprintf(detail, sizeof(detail), "invalid response (%s)", kline::statusText(st));
      strlcpy(outcome, "Stop with invalid response", sizeof(outcome));
    }
    char msg[192];
    snprintf(msg, sizeof(msg), "%s StopCommunication %s; closing complete", bcu ? "BCU" : "ECU", detail);
    kline::logText(msg);
  }
  kline::transceiverEnable(false);
  lock();
  S.security = false;
  S.bcuUnlockPending = S.bcuActionBusy = false;
  S.bcuActionPending = -1;
  S.bcuScan.stop();
  S.state = Td5State::STOPPED;
  if (outcome[0]) snprintf(S.msg, sizeof(S.msg), "%s disconnected: %s", bcu ? "BCU" : "ECU", outcome);
  else strlcpy(S.msg, bcu ? "BCU disconnected" : "ECU disconnected", sizeof(S.msg));
  const Td5Cmd next = afterClose;
  afterClose = Td5Cmd::DISCONNECT;
  if (next != Td5Cmd::DISCONNECT) xQueueSend(cmdQueue, &next, 0);
  unlock();
  digitalWrite(PIN_LED, LOW);
  kline::logText(bcu ? "BCU disconnected; K-line released" : "ECU disconnected; K-line released");
}

static void handleCommands() {
  finishSessionClose();
  Td5Cmd c;
  while (xQueueReceive(cmdQueue, &c, 0) == pdTRUE) {
    if (requestSessionClose(c)) { finishSessionClose(); continue; }
    switch (c) {
      case Td5Cmd::CONNECT:
      case Td5Cmd::CONNECT_SLABS:
      case Td5Cmd::CONNECT_BCU: {
        const Module m = (c == Td5Cmd::CONNECT_SLABS) ? Module::SLABS
                       : (c == Td5Cmd::CONNECT_BCU)   ? Module::BCU : Module::ECU;
        closeSession();
        lock();
        const Module prev = S.module;
        closeNeedsStop = false;
        S.bcuScan.stop();
        if (m == Module::BCU) {
          S.bcuScan = bcu::Scan{};
          S.bcuId[0] = S.bcuInit[0] = S.bcuFaults[0] = '\0';
          S.bcuFaultStamp = 0;
          S.bcuPages[0][0] = S.bcuPages[1][0] = S.bcuPages[2][0] = '\0';
          S.bcuPagesStamp = 0;
        }
        S.module = m; S.kw1 = S.kw2 = 0; S.security = false;
        S.secFail[0] = '\0';
        unlock();
        kline::transceiverEnable(true);
        secRetryReq = false;
        faultRequest = pagesRequest = false;

        attempt = (m == Module::ECU && prev != Module::ECU) ? 1 : 0;
        setState(Td5State::CONNECTING, m == Module::SLABS ? "SLABS connection requested"
                                     : m == Module::BCU   ? "BCU connection requested"
                                                          : "ECU connection requested");
        break;
      }
      case Td5Cmd::DISCONNECT:
        lock(); S.bcuScan.stop(); unlock();
        closeSession();
        setState(Td5State::STOPPED, "Disconnected");
        break;
      case Td5Cmd::BCU_INPUTS:
      case Td5Cmd::BCU_SETTINGS: {
        lock();
        const bool connected = S.module == Module::BCU && S.state == Td5State::CONNECTED;
        const bool started = connected && S.bcuScan.begin(c == Td5Cmd::BCU_SETTINGS);
        unlock();
        if (started) {
          bcuNextPoll = millis();
          setMsg("BCU read started: one block every 2 seconds");
        } else setMsg(connected ? "BCU read already running" : "Connect the BCU before reading");
        break;
      }
      case Td5Cmd::SEC_RETRY: {

        lock();
        const bool ok = S.state == Td5State::CONNECTED && S.module != Module::SLABS &&
                        S.secFail[0] != '\0';
        unlock();
        if (ok) {
          secRetryReq = true;
          bcuNextPoll = millis();
          setMsg("Retrying SecurityAccess");
        }
        break;
      }
      case Td5Cmd::BCU_SEC: {
        // Optional BCU SecurityAccess: only on request, with the BCU connected,
        // not yet authenticated and no read or action running.
#ifdef BCU_KEYGEN_AVAILABLE
        lock();
        const bool ok = S.state == Td5State::CONNECTED && S.module == Module::BCU && S.devMode &&
                        !S.security && !S.bcuUnlockPending && !S.bcuActionBusy &&
                        S.bcuActionPending < 0 && S.bcuScan.state != bcu::ScanState::RUNNING;
        if (ok) S.bcuUnlockPending = true;
        unlock();
        if (ok) {
          bcuNextPoll = millis();
          setMsg("BCU: SecurityAccess requested");
        } else setMsg("BCU SecurityAccess needs a connected, unauthenticated BCU with no read running");
#else
        setMsg("BCU SecurityAccess not available in this build: reads only");
#endif
        break;
      }
      case Td5Cmd::BCU_STOP:
        lock(); S.bcuScan.stop(); unlock();
        setMsg("BCU read stopped; partial results retained");
        break;
      case Td5Cmd::BCU_PAGES: {
        lock();
        const bool connected = S.module == Module::BCU && S.state == Td5State::CONNECTED;
        unlock();
        if (connected) { pagesRequest = true; bcuNextPoll = millis(); }
        else setMsg("Connect the BCU before reading pages");
        break;
      }
      case Td5Cmd::READ_FAULTS:
        faultRequest = true;
        break;
      case Td5Cmd::SNIFF_ON:
        lock(); S.bcuScan.stop(); unlock();
        closeSession();
        kline::transceiverEnable(true);
        setState(Td5State::SNIFFING, "Passive listening: no transmission");
        break;
      case Td5Cmd::SNIFF_OFF:
        lock(); S.bcuScan.stop(); unlock();
        setState(Td5State::STOPPED, "Listening stopped");
        break;
    }
  }
}

static void task(void*) {
  for (;;) {
    handleCommands();
    Td5State st;
    lock(); st = S.state; unlock();

    switch (st) {
      case Td5State::CLOSING:
        finishSessionClose();
        break;
      case Td5State::STOPPED:
        vTaskDelay(pdMS_TO_TICKS(50));
        break;

      case Td5State::SNIFFING:
        kline::sniffPoll();
        vTaskDelay(1);
        break;

      case Td5State::CONNECTING: {
        char m[192];
        const Module mod = curModule();
        if (mod == Module::SLABS) {
          snprintf(m, sizeof(m), "SLABS: attempt %u", attempt + 1);
          setMsg(m);
          if (openSlabsSession()) {
            lidDisabled = 0;
            slabsExtraIdx = 0;
            slabsNextPoll = millis();
            faultRequest = true;
            setState(Td5State::CONNECTED, "Connected to SLABS");
          } else {

            attempt++;
            waitUntil = millis() + SLABS_RETRY_SILENCE_MS;
            setState(Td5State::WAITING, "SLABS silent: wait 28 s before retrying "
                                        "(stationary vehicle, ignition on)");
          }
          break;
        }
        if (mod == Module::BCU) {
          snprintf(m, sizeof(m), "BCU: 5-baud slow init, attempt %u", attempt + 1);
          setMsg(m);
          const bool opened = openBcuSession();
          if (sessionClosing()) break;
          if (opened) {
            bcuNextPoll = millis() + BCU_POLL_PERIOD_MS;
            setState(Td5State::CONNECTED, "Connected to BCU");
            // No automatic unlock: SecurityAccess is optional and requested from the page.
            lock(); S.bcuSeedSwap = BCU_SEED_SWAP_DEFAULT; unlock();
            setMsg("BCU connected read-only: SecurityAccess is optional, start it from the page");
          } else {
            attempt++;
            waitUntil = millis() + BCU_RETRY_SILENCE_MS;
            setState(Td5State::WAITING, "BCU silent: retrying shortly. Try switching the ignition off and "
                                        "on again before connecting");
          }
          break;
        }
        snprintf(m, sizeof(m), "Attempt %u of %u", attempt + 1, INIT_ATTEMPTS);
        setMsg(m);
        const bool opened = openEcuSession();
        if (sessionClosing()) break;
        if (opened) {
          lidDisabled = 0;
          readIdentity();
          readImmobiliser();
          setState(Td5State::CONNECTED, "Connected to ECU");
        } else if (++attempt >= INIT_ATTEMPTS) {
          waitUntil = millis() + RETRY_PAUSE_MS;
          setState(Td5State::WAITING, "ECU unreachable: new cycle shortly");
        }
        break;
      }

      case Td5State::WAITING:
        if ((int32_t)(millis() - waitUntil) >= 0) {
          if (curModule() == Module::ECU) attempt = 0;
          setState(Td5State::CONNECTING, nullptr);
        } else {
          vTaskDelay(pdMS_TO_TICKS(100));
        }
        break;

      case Td5State::CONNECTED:
        if (curModule() == Module::SLABS) {
          pollSlabs();
          if (consecErr >= MAX_CONSEC_ERR) {
            attempt = 1;
            waitUntil = millis() + SLABS_RETRY_SILENCE_MS;
            setState(Td5State::WAITING, "SLABS session lost: if the vehicle moved, "
                                        "it responds only after cycling the ignition");
          }
          break;
        }
        if (curModule() == Module::BCU) {
          pollBcu();
          if (consecErr >= MAX_CONSEC_ERR) {
            lock(); S.bcuScan.stop(); unlock();
            attempt = 1;
            waitUntil = millis() + BCU_RETRY_SILENCE_MS;
            setState(Td5State::WAITING, "BCU session lost: reconnecting");
          }
          break;
        }
        pollEcu();
        if (consecErr >= MAX_CONSEC_ERR) {
          attempt = 1;
          setState(Td5State::CONNECTING, "Session lost: reconnecting");
        }
        break;
    }
  }
}

// Disabling developer mode disconnects an active BCU session.
void setDevMode(bool on) {
  // Turning it off keeps a BCU session open read-only; SecurityAccess and
  // actions check developer mode on every request.
  lock();
  S.devMode = on;
  if (!on) { S.bcuUnlockPending = false; S.bcuActionPending = -1; }
  unlock();
  setMsg(on ? "Developer mode on: writes and potentially harmful operations enabled"
            : "Developer mode off");
}

bool devMode() { lock(); bool d = S.devMode; unlock(); return d; }

void runActuator(int idx) {
  if (idx < 0 || (size_t)idx >= TD5_ACTUATOR_COUNT) return;
  if (!devMode()) { setMsg("Actuators blocked: enable developer mode"); return; }
  Td5State st; Module mod; lock(); st = S.state; mod = S.module; unlock();
  if (st != Td5State::CONNECTED) { setMsg("Actuators require a connected session"); return; }
  if (mod != Module::ECU) { setMsg("Actuators: currently engine ECU only"); return; }
  int8_t i = (int8_t)idx;
  lock();
  if (actQueue && S.state == Td5State::CONNECTED && S.module == Module::ECU && S.devMode)
    xQueueSend(actQueue, &i, 0);
  unlock();
}

// Validate session and permissions again before queuing a single action.
bool runBcuActuator(int idx) {
  if (idx < 0 || size_t(idx) >= bcu::ACTION_COUNT) return false;
  lock();
  const bool allowed = bcu::actionAllowed(S.module == Module::BCU && S.state == Td5State::CONNECTED,
                                         S.security, S.devMode);
  if (!allowed || S.bcuUnlockPending || S.bcuActionPending >= 0 || S.bcuActionBusy) {
    unlock();
    setMsg("BCU action requires BCU connection, SecurityAccess, developer mode and no running action");
    return false;
  }
  S.bcuActionPending = idx;
  S.bcuScan.stop();
  unlock();
  setMsg("BCU action awaiting single transmission");
  return true;
}

void clearFaults() {
  if (curModule() == Module::BCU) { setMsg("BCU: clearing faults is not supported"); return; }
  if (!devMode()) { setMsg("Clear blocked: enable developer mode"); return; }
  Td5State st; lock(); st = S.state; unlock();
  if (st != Td5State::CONNECTED) { setMsg("Clearing requires a connected session"); return; }
  lock();
  if (S.state == Td5State::CONNECTED && S.module != Module::BCU && S.devMode) clearReq = 1;
  unlock();
}

// K-line task priority 3 exceeds the Arduino loop priority; start disconnected.
void begin() {
  mtx = xSemaphoreCreateMutex();
  cmdQueue = xQueueCreate(8, sizeof(Td5Cmd));
  actQueue = xQueueCreate(8, sizeof(int8_t));
  memset(S.stamp, 0, sizeof(S.stamp));
  pinMode(PIN_LED, OUTPUT);

  xTaskCreatePinnedToCore(task, "kline", 8192, nullptr, 3, nullptr, 1);

  setMsg("Choose a control unit to begin");
}

void command(Td5Cmd c) {
  if (requestSessionClose(c)) return;
  lock();
  if (S.state != Td5State::CLOSING) xQueueSend(cmdQueue, &c, 0);
  unlock();
}

bool ecuAliveRecently(uint32_t withinMs) {
  lock();
  bool alive = S.lastEcuOk && (millis() - S.lastEcuOk < withinMs);
  unlock();
  return alive;
}

static const char* stateName(Td5State s) {
  switch (s) {
    case Td5State::STOPPED:    return "STOPPED";
    case Td5State::CONNECTING: return "CONNECTING";
    case Td5State::CONNECTED:  return "CONNECTED";
    case Td5State::CLOSING:    return "CLOSING";
    case Td5State::WAITING:    return "WAITING";
    case Td5State::SNIFFING:   return "SNIFFING";
  }
  return "?";
}

// Copy shared state under the mutex, then serialize without blocking transport.
String stateJson() {

  Shared c;
  lock(); memcpy(&c, &S, sizeof(Shared)); unlock();
  const uint32_t now = millis();

  String j;
  j.reserve(c.module == Module::BCU ? 9000 : 2800);
  j += "{\"state\":\""; j += stateName(c.state);
  j += "\",\"mod\":\"";
  j += (c.module == Module::SLABS) ? "SLABS" : (c.module == Module::BCU) ? "BCU" : "ECU";
  j += "\",\"msg\":\""; j += c.msg;
  char kw[8]; snprintf(kw, sizeof(kw), "%02X %02X", c.kw1, c.kw2);
  j += "\",\"kw\":\""; j += kw;
  j += "\",\"sec\":"; j += c.security ? "true" : "false";
  j += ",\"secFail\":\""; j += c.secFail; j += "\"";
  j += ",\"secFailN\":"; j += c.secFailCount;
  j += ",\"ok\":"; j += c.okCount;
  j += ",\"err\":"; j += c.errCount;
  j += ",\"up\":"; j += now / 1000;

  j += ",\"vin\":\"";   j += c.vin;
  j += "\",\"build\":\""; j += c.build;
  j += "\",\"sw\":\"";    j += c.sw;
  j += "\",\"part\":\"";  j += c.part;
  j += "\",\"immob\":";   j += (c.immob < 0) ? String("null") : String(c.immob);

  j += ",\"dev\":";
  j += c.devMode ? "true" : "false";

  j += ",\"bcuKeygen\":";
#ifdef BCU_KEYGEN_AVAILABLE
  j += "true";
#else
  j += "false";
#endif
  j += ",\"bcuBusy\":";
  j += (c.bcuUnlockPending || c.bcuActionBusy || c.bcuActionPending >= 0) ? "true" : "false";
  j += ",\"bcuLastAction\":"; j += c.bcuLastAction;
  j += ",\"bcuActionReply\":\""; j += c.bcuActionReply;
  j += "\",\"bcuActionStatus\":\""; j += c.bcuActionStatus; j += '"';

  j += ",\"v\":[";
  for (size_t i = 0; i < TD5_SIGNAL_COUNT; i++) {
    if (i) j += ',';
    if (c.stamp[i] == 0 || now - c.stamp[i] > 10000) { j += "null"; continue; }
    j += String(c.value[i], 4);
  }
  j += "]";

  j += ",\"faultAge\":";
  j += c.faultStamp ? String((now - c.faultStamp) / 1000) : String("null");
  j += ",\"faults\":\"";
  for (size_t i = 0; i < FAULT_LEN; i++) {
    char h[3]; snprintf(h, sizeof(h), "%02X", c.faults[i]); j += h;
  }

  j += "\",\"slId\":\""; j += c.slabsId;
  j += "\",\"bcuInit\":\""; j += c.bcuInit;
  j += "\",\"bcuId\":\"";   j += c.bcuId;
  j += "\",\"bcuFaults\":\""; j += c.bcuFaults;
  j += "\",\"bcuFaultAge\":";
  j += c.bcuFaultStamp ? String((now - c.bcuFaultStamp) / 1000) : String("null");
  j += ",\"bcuPages\":[\""; j += c.bcuPages[0];
  j += "\",\""; j += c.bcuPages[1];
  j += "\",\""; j += c.bcuPages[2];
  j += "\"],\"bcuPagesAge\":";
  j += c.bcuPagesStamp ? String((now - c.bcuPagesStamp) / 1000) : String("null");
  j += ",\"bcuScan\":{\"state\":\"";
  switch (c.bcuScan.state) {
    case bcu::ScanState::IDLE:     j += "idle"; break;
    case bcu::ScanState::RUNNING:  j += "running"; break;
    case bcu::ScanState::COMPLETE: j += "complete"; break;
    case bcu::ScanState::STOPPED:  j += "stopped"; break;
  }
  j += "\",\"done\":"; j += c.bcuScan.next - c.bcuScan.first;
  j += ",\"total\":"; j += c.bcuScan.end - c.bcuScan.first;
  j += ",\"rows\":[";
  for (uint8_t i = 0; i < bcu::READ_COUNT; ++i) {
    if (i) j += ',';
    const bcu::Reading& row = c.bcuScan.rows[i];
    char lid[3]; snprintf(lid, sizeof(lid), "%02X", bcu::READ_LIDS[i]);
    j += "{\"lid\":\""; j += lid;
    j += "\",\"group\":\""; j += i < bcu::INPUT_COUNT ? "inputs" : "settings";
    j += "\",\"status\":\""; j += row.seen ? statusText(row.status, Module::BCU) : "not read";
    j += "\",\"ok\":"; j += row.seen && row.status == KStatus::OK ? "true" : "false";
    j += ",\"authenticated\":"; j += row.seen ? (row.authenticated ? "true" : "false") : "null";
    j += ",\"possibleEcho\":"; j += row.possibleEcho ? "true" : "false";
    j += ",\"authRequired\":"; j += row.authRequired ? "true" : "false";
    j += ",\"zero\":"; j += row.allZero() ? "true" : "false";
    j += ",\"age\":"; j += row.seen ? String((now - row.stamp) / 1000) : String("null");
    j += ",\"ms\":"; j += row.seen ? String(row.stamp) : String("null");
    j += ",\"raw\":\"";
    char raw[sizeof(row.reply.data) * 3];
    hexData(row.reply, 0, raw, sizeof(raw)); j += raw;
    j += "\"}";
  }
  j += "]}";
  j += ",\"slFaultAge\":";
  j += c.slFaultStamp ? String((now - c.slFaultStamp) / 1000) : String("null");
  j += ",\"slLogged\":\"";
  for (size_t i = 0; i < SLABS_FAULT_LEN; i++) {
    char h[3]; snprintf(h, sizeof(h), "%02X", c.slLogged[i]); j += h;
  }
  j += "\",\"slCurrent\":\"";
  for (size_t i = 0; i < SLABS_FAULT_LEN; i++) {
    char h[3]; snprintf(h, sizeof(h), "%02X", c.slCurrent[i]); j += h;
  }
  j += "\"}";
  return j;
}

}
