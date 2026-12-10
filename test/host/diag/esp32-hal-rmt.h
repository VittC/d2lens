#pragma once

struct rmt_data_t { unsigned duration0, level0, duration1, level1; };
constexpr int RMT_TX_MODE = 0, RMT_MEM_NUM_BLOCKS_1 = 1;
inline bool rmtInit(int, int, int, unsigned) { return true; }
inline void rmtSetEOT(int, int) {}
inline void rmtWriteAsync(int, rmt_data_t*, size_t) {}
inline bool rmtTransmitCompleted(int) { return true; }
inline void rmtDeinit(int) {}
