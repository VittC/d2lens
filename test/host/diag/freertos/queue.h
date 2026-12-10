#pragma once
#include "FreeRTOS.h"
struct FakeQueue { size_t capacity, itemSize; std::deque<std::vector<uint8_t>> items; };
using QueueHandle_t = FakeQueue*;
inline QueueHandle_t xQueueCreate(size_t capacity, size_t itemSize) {
  return new FakeQueue{capacity, itemSize, {}};
}
inline int xQueueSend(QueueHandle_t q, const void* item, unsigned) {
  if (q->items.size() >= q->capacity) return 0;
  const auto* bytes = static_cast<const uint8_t*>(item);
  q->items.emplace_back(bytes, bytes + q->itemSize); return pdTRUE;
}
inline int xQueueReceive(QueueHandle_t q, void* item, unsigned) {
  if (q->items.empty()) return 0;
  memcpy(item, q->items.front().data(), q->itemSize); q->items.pop_front(); return pdTRUE;
}
inline void xQueueReset(QueueHandle_t q) { q->items.clear(); }
