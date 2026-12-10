// SPDX-License-Identifier: GPL-3.0-only
// Td5 ECU SecurityAccess (service 0x27) seed-to-key calculation.
// After 27 01 the ECU returns a 16-bit seed; the tester sends 27 02 plus the
// matching key. A missing unlock may cause 21 reads to return NRC 33.
// The bool result means the key was calculated, not that the ECU accepted it.
#pragma once
#include <Arduino.h>

bool td5ComputeKey(uint16_t seed, uint16_t& key);
