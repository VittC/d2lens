// SPDX-License-Identifier: GPL-3.0-only
// Td5 ECU seed-to-key transformation using a feedback shift register.
// Adapted from Paul Jacobson's public td5keytool; see NOTICE.md.
// The number of rounds is formed from seed bits 0, 4, 7 and 15 with weights
// 1, 2, 4 and 8, plus one: 1 to 16 rounds. Each round shifts right and feeds
// back XOR of bits 1, 2, 8 and 9 into bit 15. The low bit becomes zero only
// when both bits 3 and 13 of the previous state are one; otherwise it is one.
// For example, seed 0x043A produces key 0xA087.
#include "td5_security.h"

bool td5ComputeKey(uint16_t seed, uint16_t& key) {
  uint16_t s = seed;

  uint8_t count = ((s >> 0xC) & 0x8) + ((s >> 0x5) & 0x4)
                + ((s >> 0x3) & 0x2) + (s & 0x1) + 1;

  for (uint8_t i = 0; i < count; i++) {

    uint8_t tap = ((s >> 1) + (s >> 2) + (s >> 8) + (s >> 9)) & 1;

    uint16_t tmp = (uint16_t)((s >> 1) | ((uint16_t)tap << 0xF));

    if (((s >> 0x3) & 1) && ((s >> 0xD) & 1))
      s = tmp & ~1;
    else
      s = tmp | 1;
  }

  key = s;
  return true;
}
