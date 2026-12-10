#pragma once
#include <Arduino.h>
#include <functional>

static std::function<void()> hostDelayHook;
constexpr int pdTRUE = 1;
constexpr unsigned portMAX_DELAY = ~0u;
inline uint32_t pdMS_TO_TICKS(uint32_t n) { return n; }
inline void vTaskDelay(uint32_t n) { delay(n); if (hostDelayHook) hostDelayHook(); }
inline void xTaskCreatePinnedToCore(void (*)(void*), const char*, unsigned, void*, unsigned, void*, int) {}
