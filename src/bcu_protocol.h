// SPDX-License-Identifier: GPL-3.0-only
// BCU protocol helpers. SecurityAccess validates exact positive response
// shapes before accepting a seed or unlock. Byte order is explicit and is
// never retried with automatic swapping. Actuators require a connected,
// authenticated session and developer mode; each command is sent once.
#pragma once
#include "kline.h"
#include "bcu_actions.h"

namespace bcu {

struct SecurityResult {
  bool unlocked = false;
  uint8_t phase = 1;
  KStatus status = KStatus::BAD_FORMAT;
  KResponse reply{};
};

template <typename Request, typename Compute>
SecurityResult securityAccess(Request request, Compute compute, bool swap) {
  SecurityResult result;
  const uint8_t ask[] = {0x27, 0x01};
  result.status = request(ask, sizeof(ask), result.reply);
  if (result.status != KStatus::OK) return result;
  const auto& r = result.reply;
  if (r.len != 4 || r.data[0] != 0x67 || r.data[1] != 0x01) {
    result.status = KStatus::BAD_FORMAT;
    return result;
  }
  const uint16_t seed = swap ? uint16_t(r.data[3] << 8 | r.data[2]) :
                               uint16_t(r.data[2] << 8 | r.data[3]);
  uint16_t key = 0;
  result.phase = 2;
  if (!compute(seed, key)) {
    result.status = KStatus::BAD_FORMAT;
    result.reply = KResponse{};
    return result;
  }
  const uint8_t hi = key >> 8, lo = key & 255;
  const uint8_t send[] = {0x27, 0x02, swap ? lo : hi, swap ? hi : lo};
  result.reply = KResponse{};
  result.status = request(send, sizeof(send), result.reply);
  if (result.status != KStatus::OK) return result;
  result.unlocked = result.reply.len == 2 && result.reply.data[0] == 0x67 && result.reply.data[1] == 0x02;
  if (!result.unlocked) result.status = KStatus::BAD_FORMAT;
  return result;
}

inline bool actionAllowed(bool connected, bool security, bool dev) {
  return connected && security && dev;
}

inline bool actionPayload(int index, uint8_t (&out)[6]) {
  if (index < 0 || size_t(index) >= ACTION_COUNT) return false;
  memcpy(out, ACTIONS[index].frame + 1, sizeof(out));
  return true;
}
}
