// SPDX-License-Identifier: GPL-3.0-only
// BCU Valeo 16-bit seed-to-key model for SecurityAccess (service 0x27).
// Algorithm identified by Vittorio Colao. Currently under testing.
// Detailed description: docs/BCU_SEED_KEY.md.
// This header is part of the diagnostic firmware.
//
// Purpose and interface
// ---------------------
// The tester requests a seed with 27 01, receives 67 01 <seed>, and sends
// 27 02 <key>. This file computes numeric values only: it performs no I/O,
// session handling or response validation. bcuComputeKey writes the result
// to its output argument and always returns true. Acceptance by the BCU
// still requires a valid 67 02 response.
//
// The following describes the implemented model and its constants. It does
// not establish validation against every hardware or firmware variant.
//
// Notation and seed fields
// ------------------------
// Seed and key are unsigned 16-bit values. Bit 0 is the least significant;
// bit 15 is the most significant. ^ denotes bitwise XOR and & denotes AND.
// Contributions are combined with XOR, not addition: there are no carries.
//   u = seed & 0x003F         bits 0..5, range 0..63
//   n = u >> 1               bits 1..5, range 0..31
//   v = (seed >> 7) & 0xFF   bits 7..14, range 0..255
//   h = seed >> 7            bits 7..15, range 0..511
// Bit 0 selects the odd-seed contribution. Bit 6 is used by the final
// correction. Bit 15 is excluded from v but included in h. The code uses
// seed >> 7 directly rather than declaring h.
//
// 1. Special cases take precedence
// --------------------------------
// Seeds 0x6BBE and 0x6BBF return 0xFFFF; 0xFFBF and 0xFFFF return 0xCCF5.
// These returns bypass every subsequent contribution and correction.
//
// 2. Base key selected by n
// ------------------------
// For n = 0..6, use even_small[n]:
//   n:       0      1      2      3      4      5      6
//   base:   AA77   E8F7   DE8E   62A2   66EE   9017   C6BA  (hex)
// For n = 7..31, start at 0x145F and XOR even_linear[i] for each set bit i
// of n. The masks for i = 0..4 are FEFD, A850, FAF5, A040 and EAD5.
// Example: n = 21 = 0b10101 gives
//   0x145F ^ 0xFEFD ^ 0xFAF5 ^ 0xEAD5 = 0xFA82.
// The name even describes the base before the odd-seed contribution; the
// base is calculated for both even and odd seeds.
//
// 3. Rotation and accumulation A(start, n)
// ---------------------------------------
// bcu_rotl16(x, r) rotates left by r modulo 16. Bits leaving the top wrap
// into the low positions. ROL16(0x8001, 2) is 0x0006. Intermediate 32-bit
// values retain shifted bits; the final cast limits the result to 16 bits.
// A zero-position rotation returns x directly.
//
// A(start, n), implemented by bcu_accumulating_rotations, is:
//   acc = 0; t = start;
//   repeat at most n times:
//     acc ^= t & 0xFEFF;
//     if bit 15 of t is set, stop;
//     otherwise t = ROL16(t, 2).
// The mask clears only bit 8 of the accumulated term. It does not change t:
// the next rotation uses the original term, including its bit 8. The term
// with bit 15 set IS accumulated, since the stop check follows the XOR.
// For n = 0 the result is zero. For example, A(0x0204, 21) stops after:
//   0x0204 ^ 0x0810 ^ 0x2040 ^ 0x8000 = 0xAA54.
//
// 4. Seed-selected contributions
// -----------------------------
// If u is odd, XOR A(0x0204, n) into the key. Then for each set bit i of v,
// i = 0..7, XOR A(ROL16(0x0201, i), n). Each accumulation has the same
// maximum n but starts independently and may stop early. Unset bits add
// nothing. The order of these XOR operations does not affect the result.
//
// 5. Final key-bit correction
// --------------------------
// XOR the key with 0x8000 only when ALL conditions hold:
//   seed bit 6 is set; u >= 2; 54 <= h <= 387 (decimal, inclusive).
// This toggles bit 15; it does not force that bit to one. The range check
// uses all nine bits of h. Substituting eight-bit v would change results.
//
// Worked example: numeric seed 0x892B
// ----------------------------------
// Not a special case. u = 0x2B, n = 21, v = 0x12, h = 274.
// Base = 0xFA82; u is odd; v has bits 1 and 4 set:
//   odd contribution: A(0x0204, 21) = 0xAA54
//   bit 1 contribution: A(0x0402, 21) = 0xFEFF
//   bit 4 contribution: A(0x2010, 21) = 0xA050
//   key = 0xFA82 ^ 0xAA54 ^ 0xFEFF ^ 0xA050 = 0x0E79.
// Seed bit 6 is zero, so the final correction is not applied.
//
// Byte order belongs to the caller. Low-byte-first payloads for this example
// are RX 67 01 2B 89 and TX 27 02 79 0E. High-byte-first payloads would be
// RX 67 01 89 2B and TX 27 02 0E 79. Length and checksum are not shown.
//
// Limits and cost
// ---------------
// For n = 0 all accumulations are zero and u < 2 prevents the correction;
// non-special seeds in that case yield even_small[0] = 0xAA77.
// No persistent state, allocations or randomness are involved. Twelve
// uint16_t table constants and at most nine accumulations of n <= 31 steps
// are used; many accumulations stop earlier.

#ifndef BCU_KEYGEN_H
#define BCU_KEYGEN_H

#include <stdint.h>

#define BCU_KEYGEN_AVAILABLE 1

static inline uint16_t bcu_rotl16(uint16_t x, unsigned n) {
    n &= 15u;
    if (n == 0u) return x;
    return (uint16_t)(((uint32_t)x << n) | ((uint32_t)x >> (16u - n)));
}
static inline uint16_t bcu_accumulating_rotations(uint16_t start, unsigned rounds) {
    uint16_t acc = 0;
    uint16_t t = start;
    for (unsigned k = 0; k < rounds; ++k) {
        acc ^= (uint16_t)(t & 0xFEFFu);
        if (t & 0x8000u) break;
        t = bcu_rotl16(t, 2u);
    }
    return acc;
}
static inline uint16_t bcu_factored_key(uint16_t seed) {
    static const uint16_t even_small[7] = {0xAA77, 0xE8F7, 0xDE8E, 0x62A2, 0x66EE, 0x9017, 0xC6BA};
    static const uint16_t even_linear[5] = {0xFEFD, 0xA850, 0xFAF5, 0xA040, 0xEAD5};
    switch (seed) {
        case 0x6BBE: case 0x6BBF: return 0xFFFF;
        case 0xFFBF: case 0xFFFF: return 0xCCF5;
        default: break;
    }
    unsigned u = seed & 0x3Fu;
    unsigned n = u >> 1u;
    unsigned v = (seed >> 7u) & 0xFFu;
    uint16_t key;
    if (n < 7u) key = even_small[n];
    else {
        key = 0x145Fu;
        for (unsigned i = 0; i < 5u; ++i)
            if (n & (1u << i)) key ^= even_linear[i];
    }
    if (u & 1u) key ^= bcu_accumulating_rotations(0x0204u, n);
    for (unsigned i = 0; i < 8u; ++i)
        if (v & (1u << i))
            key ^= bcu_accumulating_rotations(bcu_rotl16(0x0201u, i), n);
    if ((seed & 0x40u) && (u >= 2u) && (seed >> 7u) >= 54u && (seed >> 7u) <= 387u)
        key ^= 0x8000u;
    return key;
}

static inline bool bcuComputeKey(uint16_t seed, uint16_t& key) {
    key = bcu_factored_key(seed);
    return true;
}

#endif
