// SPDX-License-Identifier: GPL-3.0-only
// Firmware configuration: board pins, protocol timing, WiFi and optional IMU.
// Timing constants are in milliseconds unless their name ends in _US or _S.
// The access point password protects diagnostics and the web firmware update.
// Developer mode is an operation gate, not a separate authentication mechanism.
#pragma once
#include <Arduino.h>

constexpr int PIN_KL_RX  = 16; // IO16 <- TJA1021 RXD; external pull-up to 3.3 V.
constexpr int PIN_KL_TX  = 17; // IO17 -> TJA1021 TXD.
constexpr int PIN_KL_SLP = 4; // IO4 -> SLP_N; high enables the transceiver.
constexpr int PIN_LED    = 23; // Active-high status LED.
constexpr int PIN_BOOT   = 0; // Active-low BOOT button; optional manual wake.

constexpr uint32_t KL_BAUD = 10400; // ISO 14230 baud rate used by the Td5.

constexpr uint32_t T_IDLE_FIRST_MS = 300; // Minimum idle time before the first fast-init attempt.
constexpr uint32_t T_IDLE_RETRY_MS = 5000; // Long idle period lets an earlier session expire.

constexpr uint32_t T_INIL_MS = 25; // Fast-init low pulse duration.
constexpr uint32_t T_WUP_MS  = 50; // Total low + high wake-up duration.

constexpr uint32_t P1_MAX_MS = 25; // Maximum gap between bytes in one ECU response.
constexpr uint32_t P2_MAX_MS = 150; // Maximum wait for the first response byte.
constexpr uint32_t P3_MIN_MS = 60; // Minimum gap from response end to the next request.
constexpr uint32_t P4_MS     = 5; // Inter-byte gap in a tester transmission.
constexpr uint32_t ECHO_TIMEOUT_MS = 5; // Maximum wait for each transmitted byte echo.
constexpr uint32_t PENDING_MAX_MS  = 5000; // Overall wait when the ECU returns NRC 78 (pending).

constexpr uint8_t ECU_ADDR    = 0x13; // Td5 engine ECU address.
constexpr uint8_t TESTER_ADDR = 0xF7; // Diagnostic tester address.
constexpr uint8_t DIAG_SESSION_TD5 = 0xA0; // Td5 diagnostic session identifier.
constexpr uint8_t INIT_ATTEMPTS    = 6; // Connection attempts per retry cycle.
constexpr uint32_t RETRY_PAUSE_MS  = 8000; // Pause after an unsuccessful attempt cycle.
constexpr uint8_t  MAX_CONSEC_ERR  = 3; // Consecutive errors before declaring a lost session.

constexpr uint8_t  SLABS_ADDR = 0x29; // ABS and self-levelling suspension control unit.
constexpr uint32_t SLABS_CONFIRM_DELAY_MS = 150; // Delay between StartCommunication and 1A 8A.
constexpr uint32_t SLABS_POLL_PERIOD_MS = 1000; // One read cycle per second; faster polling can lose the session.
constexpr uint32_t SLABS_RETRY_SILENCE_MS = 28000; // Any init during this interval restarts the required silence.

constexpr uint32_t SLABS_CLEAR_TIMEOUT_MS = 1000; // EEPROM fault clearing takes about 300 ms before a response.

constexpr uint8_t  BCU_ADDR = 0x40; // Body control unit; slow-init keywords 55 E5 8F, reply BF.
constexpr uint32_t BCU_POLL_PERIOD_MS = 2000; // 3E 01 keepalive interval; session expiry is about 5 seconds.
constexpr uint32_t BCU_RETRY_SILENCE_MS = 2000; // Pause between connection attempts.

constexpr uint32_t SI_BIT_US       = 200000; // One 5-baud bit lasts 200 ms.
constexpr uint32_t SI_LOW_CHUNK_US = 15000; // Low segment between transceiver timeout refresh pulses.
constexpr uint32_t SI_GLITCH_US    = 2; // Short high pulse resets the dominant timeout.
constexpr uint32_t SI_SYNC_TIMEOUT_MS = 600; // Stop bit 200 ms + W1 up to 300 ms + margin.
constexpr uint32_t SI_KW_TIMEOUT_MS   = 50; // Keyword-byte timeout: W2/W3 up to 20 ms + margin.
constexpr uint32_t SI_W4_MS           = 30; // Wait before transmitting inverted KW2 (25-50 ms).
constexpr uint32_t SI_INV_TIMEOUT_MS  = 100; // Inverted-address response timeout with margin.

constexpr bool BCU_SEED_SWAP_DEFAULT = true; // True = low byte first for both seed and key; no automatic retry.
constexpr uint32_t SESSION_CLOSE_TIMEOUT_MS = 300; // Total RX deadline after the single StopCommunication request.

#define WIFI_AP_SSID  "D2LENS" // Access point name.
#define WIFI_AP_PASS  "change-me-d2lens" // Public default; replace with a private password of at least 8 characters.

#define USE_AUTO_SLEEP 0 // 0: ignition-switched supply; 1: permanent supply with periodic wake.
constexpr uint32_t SLEEP_AFTER_MS   = 120000; // No ECU response and no WiFi clients for two minutes -> sleep.
constexpr uint32_t WAKE_INTERVAL_S  = 60; // Periodic timer wake interval.

constexpr int PIN_IMU_SDA = 1; // UART0 TX pin reassigned to I2C SDA when IMU is enabled.
constexpr int PIN_IMU_SCL = 3; // UART0 RX pin reassigned to I2C SCL when IMU is enabled.
constexpr uint8_t  IMU_ADDR = 0x68; // MPU-6050 I2C address with AD0 grounded.
constexpr uint32_t IMU_I2C_HZ = 400000; // I2C bus clock.
constexpr uint32_t IMU_SAMPLE_HZ = 100; // Sensor read frequency.

constexpr float IMU_BASE_K  = 0.02f; // Accelerometer correction per stable sample (~alpha 0.98).
constexpr float IMU_MAG_LO  = 0.02f; // Acceleration magnitude error from 1 g: full trust below this.
constexpr float IMU_MAG_HI  = 0.10f; // Zero accelerometer trust above this magnitude error (g).
constexpr float IMU_GYRO_LO = 4.0f; // Below this angular rate, treat motion as stable (deg/s).
constexpr float IMU_GYRO_HI = 35.0f; // Above this rate, prefer gyro integration (deg/s).
constexpr float IMU_SIGN_PITCH = 1.0f; // Set to -1 if the installed pitch direction is reversed.
constexpr float IMU_SIGN_ROLL  = 1.0f; // Set to -1 if the installed roll direction is reversed.

constexpr float IMU_STILL_GYRO  = 1.5f; // Update gyro bias below this rate while acceleration is near 1 g.
constexpr float IMU_BIAS_TRACK   = 0.002f; // Slow bias adaptation, approximately five seconds.
constexpr float IMU_YAW_DEADBAND = 0.5f; // Yaw rates below this threshold are displayed as zero (deg/s).

constexpr size_t LOG_LINES = 40; // Number of traffic-log entries retained in RAM.
