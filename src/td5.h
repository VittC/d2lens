// SPDX-License-Identifier: GPL-3.0-only
// Diagnostic application layer for Td5 engine ECU (0x13), SLABS (0x29) and
// BCU (0x40). One control unit at a time shares the K-line. A FreeRTOS task
// owns sessions; web requests read a copied snapshot and enqueue commands.
// Signal offsets refer to bytes after 61 <LID>. Physical value = raw * scale
// + bias. A zero needLen accepts any payload length; candidate means the
// interpretation still needs verification on a vehicle.
#pragma once
#include <Arduino.h>

enum class Td5State : uint8_t {
  STOPPED,
  CONNECTING,
  CONNECTED,
  CLOSING,
  WAITING,
  SNIFFING
};

enum class Module : uint8_t { ECU = 0, SLABS = 1, BCU = 2 };

enum class Td5Cmd : uint8_t { CONNECT, CONNECT_SLABS, CONNECT_BCU, DISCONNECT, READ_FAULTS,
                             SNIFF_ON, SNIFF_OFF, BCU_INPUTS, BCU_SETTINGS, BCU_STOP,
                             BCU_PAGES, SEC_RETRY, BCU_SEC };

enum class SigKind : uint8_t { U8, U16, S16, BIT };

struct Td5Signal {
  uint8_t lid;
  uint8_t offset;
  SigKind kind;
  uint8_t bit;
  uint8_t needLen;
  float scale;
  float bias;
  bool candidate;
  const char* id;
  const char* label;
  const char* unit;
  const char* group;
  Module module;
};

extern const size_t TD5_SIGNAL_COUNT;
extern const Td5Signal TD5_SIGNALS[];

struct Td5Actuator {
  const char* id;
  const char* label;
  uint8_t routine;
  uint8_t params[5];
  uint8_t nparams;
};
extern const size_t TD5_ACTUATOR_COUNT;
extern const Td5Actuator TD5_ACTUATORS[];

namespace td5 {

void begin();

void command(Td5Cmd c);

String stateJson();

void setDevMode(bool on);
bool devMode();

void runActuator(int idx);

bool runBcuActuator(int idx);

void clearFaults();

bool ecuAliveRecently(uint32_t withinMs);

}
