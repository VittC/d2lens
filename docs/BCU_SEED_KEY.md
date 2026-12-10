# BCU seed-to-key algorithm

[English](BCU_SEED_KEY.md) · [Italiano](BCU_SEED_KEY.it.md) · [Français](BCU_SEED_KEY.fr.md) · [Deutsch](BCU_SEED_KEY.de.md) · [Español](BCU_SEED_KEY.es.md)

**Identification: Vittorio Colao. Status: currently under testing.** D2Lens includes a deterministic algorithm that computes a 16-bit key from a 16-bit BCU seed for SecurityAccess, service `0x27`. This document describes the implemented calculation; it does not claim validation on every BCU variant.

## Protocol and implementation

The implementation is [src/bcu_keygen.h](../src/bcu_keygen.h), with session validation in [src/bcu_protocol.h](../src/bcu_protocol.h). Request `27 01`; accept exactly `67 01` followed by two seed bytes; calculate the numeric key; send `27 02` followed by two key bytes. Access is confirmed only by the exact reply `67 02`. The function `bcuComputeKey(seed, key)` returns true when it has computed a value, not when access has been granted. A rejected exchange is not automatically repeated. Normal builds include the algorithm; `BCU_DISABLE_LOCAL_KEYGEN` disables it for testing.


## Bit fields and arithmetic

All values are unsigned. Bit 0 is the least significant bit. Seed and key are 16 bits; XOR combines contributions without carry. The fields below have ranges u = 0–63, n = 0–31, v = 0–255 and h = 0–511. Bit 15 is excluded from v but included in h. Bit 6 is used by the final correction.

```text
u = seed & 0x003F
n = u >> 1
v = (seed >> 7) & 0xFF
h = seed >> 7
```

## Special cases and base value

Before any other calculation, seeds `0x6BBE` and `0x6BBF` return `0xFFFF`; seeds `0xFFBF` and `0xFFFF` return `0xCCF5`. These results bypass the final correction. Otherwise, for n from 0 to 6 use the following hexadecimal table. For n from 7 to 31, start at `0x145F` and XOR mask M[i] for each set bit i of n (i = 0–4).

| n | 0 | 1 | 2 | 3 | 4 | 5 | 6 |
|---|---|---|---|---|---|---|---|
| B(n) | AA77 | E8F7 | DE8E | 62A2 | 66EE | 9017 | C6BA |

```text
M = [0xFEFD, 0xA850, 0xFAF5, 0xA040, 0xEAD5]
B(n) = 0x145F XOR M[i] for each set bit i in n    (n >= 7)
```

## Rotation accumulator

ROL16 rotates a 16-bit value left, wrapping the high bits into the low positions. The rotation count is modulo 16; a zero rotation leaves the value unchanged. For example, ROL16(0x8001, 2) = 0x0006. A(start, n) performs at most n iterations:

```text
A(start, n):
    acc = 0
    t = start
    repeat n times:
        acc = acc XOR (t AND 0xFEFF)
        if (t AND 0x8000) != 0: break
        t = ROL16(t, 2)
    return acc
```

The mask `0xFEFF` clears bit 8 only in the accumulated term, not in t. The term whose bit 15 is set is included before stopping. With n = 0 the accumulator is zero. For example, A(0x0204, 21) stops after the terms 0204, 0810, 2040 and 8000, yielding AA54.

## Contributions and correction

An odd u adds the XOR contribution A(0x0204, n). Each set bit of v contributes an independent accumulator. The final correction toggles bit 15 only if all three conditions hold; the bounds 54 and 387 are decimal and inclusive. Use the full nine-bit h, not v.

```text
key = B(n)
if (u AND 1) != 0:
    key = key XOR A(0x0204, n)
for i = 0 .. 7:
    if (v AND (1 << i)) != 0:
        key = key XOR A(ROL16(0x0201, i), n)
if (seed AND 0x0040) != 0 AND u >= 2 AND 54 <= h <= 387:
    key = key XOR 0x8000
```

## Worked example and byte order

For seed `0x892B`, v has bits 1 and 4 set. Bit 6 of the seed is zero, so no final correction applies:

```text
seed = 0x892B
u = 43, n = 21, v = 0x12, h = 274
B(21) = 0x145F XOR 0xFEFD XOR 0xFAF5 XOR 0xEAD5 = 0xFA82
A(0x0204, 21) = 0xAA54
A(0x0402, 21) = 0xFEFF
A(0x2010, 21) = 0xA050
key = 0xFA82 XOR 0xAA54 XOR 0xFEFF XOR 0xA050 = 0x0E79
```

The numeric result is independent of serialization. Low-byte-first exchange: receive `67 01 2B 89`, send `27 02 79 0E`. High-byte-first exchange: receive `67 01 89 2B`, send `27 02 0E 79`. These are payloads without framing or checksum. The caller selects byte order consistently for seed and key.

## Checks and limits

These regression vectors describe the implementation, not hardware acceptance. For `1B42`, n = 1 gives base E8F7 and combined high-field contributions 6C36; h = 54 and bit 6 enable the correction: E8F7 XOR 6C36 XOR 8000 = 04C1.

| Seed | Key |
|---|---|
| `0000` | `AA77` |
| `0001` | `AA77` |
| `6BBE` | `FFFF` |
| `6BBF` | `FFFF` |
| `FFBF` | `CCF5` |
| `FFFF` | `CCF5` |
| `892B` | `0E79` |
| `1B42` | `04C1` |

The algorithm allocates no memory and keeps no persistent state. It uses twelve 16-bit table constants and at most nine accumulators of at most 31 steps. The test suite checks the calculation and protocol handling; vehicle testing remains in progress. A valid calculated key does not establish configuration-field mappings or enable configuration writes.

