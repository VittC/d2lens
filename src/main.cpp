// SPDX-License-Identifier: GPL-3.0-only
// Application entry point: initialize K-line transport, the diagnostic task,
// WiFi and HTTP (including firmware updates). The optional IMU owns GPIO1/GPIO3, so its saved setting
// must be read before starting the serial console.
// Automatic sleep is optional. Since sessions start only on user request,
// a timer wake normally returns to sleep unless a WiFi client is present.
#include <Arduino.h>
#include <esp_sleep.h>
#include <driver/gpio.h>
#include "config.h"
#include "i18n.h"
#include "kline.h"
#include "td5.h"
#include "web.h"
#include "imu.h"

#if USE_AUTO_SLEEP

static uint32_t lastActivityMs = 0;

// Release K-line, hold the transceiver asleep, then allow timer/BOOT wake.
static void goToSleep() {
  Serial.println(i18n::translate("Deep sleep").c_str());
  td5::command(Td5Cmd::DISCONNECT);
  delay(100);
  kline::transceiverEnable(false);
  gpio_hold_en((gpio_num_t)PIN_KL_SLP);
  gpio_deep_sleep_hold_en();
  digitalWrite(PIN_LED, LOW);
  esp_sleep_enable_timer_wakeup((uint64_t)WAKE_INTERVAL_S * 1000000ULL);
  esp_sleep_enable_ext0_wakeup((gpio_num_t)PIN_BOOT, 0);
  esp_deep_sleep_start();
}

static void sleepCheck() {

  if (td5::ecuAliveRecently(5000) || web::clients() > 0) {
    lastActivityMs = millis();
    return;
  }

  const bool timerWake = esp_sleep_get_wakeup_cause() == ESP_SLEEP_WAKEUP_TIMER;
  const uint32_t limit = timerWake ? 8000 : SLEEP_AFTER_MS;
  if (millis() - lastActivityMs > limit) goToSleep();
}
#endif

// Read the IMU preference before any serial output and release deep-sleep holds.
void setup() {

  imu::loadPrefs();
  if (imu::enabledPref()) {
    imu::begin();
  } else {
    Serial.begin(115200);
    Serial.println(i18n::translate("\nK-line: starting").c_str());
  }

  gpio_hold_dis((gpio_num_t)PIN_KL_SLP);
  gpio_deep_sleep_hold_dis();

  kline::begin();
  td5::begin();
  web::begin();

#if USE_AUTO_SLEEP
  lastActivityMs = millis();
#endif
}

void loop() {
  web::loop();
#if USE_AUTO_SLEEP
  sleepCheck();
#endif
  delay(2);
}
