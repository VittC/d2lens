// SPDX-License-Identifier: GPL-3.0-only
// Read-only BCU scan state. Advance one request per scheduler turn so
// keepalive, cancellation and module changes remain responsive. Each LID
// has an independent result. Preserve only validated response frames;
// failed reads must not present old values as new observations.
#pragma once
#include "kline.h"
#include "bcu_read_lids.h"

namespace bcu {
constexpr uint8_t READ_COUNT = sizeof(READ_LIDS);
enum class ScanState : uint8_t { IDLE, RUNNING, COMPLETE, STOPPED };

struct Reading {
  bool seen = false;
  bool authenticated = false;
  bool possibleEcho = false;
  bool authRequired = false;
  KStatus status = KStatus::OK;
  uint32_t stamp = 0;
  KResponse reply;

  bool allZero() const {
    if (!seen || status != KStatus::OK || reply.len <= 2) return false;
    for (uint8_t i = 2; i < reply.len; ++i) if (reply.data[i]) return false;
    return true;
  }
};

struct Scan {
  Reading rows[READ_COUNT];
  ScanState state = ScanState::IDLE;
  uint8_t first = 0, next = 0, end = 0;

  bool begin(bool settings) {
    if (state == ScanState::RUNNING) return false;
    first = next = settings ? INPUT_COUNT : 0;
    end = settings ? READ_COUNT : INPUT_COUNT;
    for (uint8_t i = first; i < end; ++i) rows[i] = Reading{};
    state = ScanState::RUNNING;
    return true;
  }

  void stop() {
    if (state == ScanState::RUNNING) state = ScanState::STOPPED;
  }

  void accept(KStatus status, const KResponse& reply, uint32_t now, bool authenticated = false) {
    if (state != ScanState::RUNNING) return;
    Reading& row = rows[next];
    row.seen = true;
    row.authenticated = authenticated;
    const uint8_t lid = READ_LIDS[next];
    // Observed without auth on the reference car; not a universal ECU contract.
    row.authRequired = !authenticated && ((lid >= 0x2B && lid <= 0xBF) || lid >= 0xD4 || lid == 0xCC);
    row.stamp = now;
    row.status = status;

    if (status == KStatus::OK || status == KStatus::NEGATIVE) {
      if (reply.len > sizeof(reply.data)) {
        row.status = KStatus::BAD_FORMAT;
      } else {
        row.reply = reply;
        if (status == KStatus::OK &&
            (reply.len < 2 || reply.data[0] != 0x61 || reply.data[1] != READ_LIDS[next]))
          row.status = KStatus::BAD_FORMAT;
        if (status == KStatus::NEGATIVE &&
            (reply.len != 3 || reply.data[0] != 0x7F || reply.data[1] != 0x21))
          row.status = KStatus::BAD_FORMAT;
      }
    }
    if (row.status == KStatus::OK && lid >= 0x20 && lid <= 0x2A && row.reply.len != 6)
      row.status = KStatus::BAD_FORMAT;
    // Compare adjacent successful scan reads only. Keepalives intervene on the
    // wire, so equality is a warning, never proof of a replay or an invalid frame.
    if (row.status == KStatus::OK && row.reply.len > 2 && next > first) {
      const Reading& prev = rows[next - 1];
      row.possibleEcho = prev.seen && prev.status == KStatus::OK &&
        prev.authenticated == authenticated && prev.reply.len == row.reply.len &&
        memcmp(prev.reply.data + 2, row.reply.data + 2, row.reply.len - 2) == 0;
    }
    if (++next == end) state = ScanState::COMPLETE;
  }
};
}
