// SPDX-License-Identifier: GPL-3.0-only
// Adaptive complementary filter for the optional MPU-6050.
// Gyroscope integration tracks short-term motion. Accelerometer correction
// is reduced during acceleration and rapid rotation to avoid false tilt.
// Slow bias tracking runs only near 1 g and at low angular speed. Yaw is a
// rate, not a compass heading. Keep the vehicle stationary during startup
// calibration. Display thresholds are indicators, not safe driving limits.
#include "imu.h"
#include "config.h"
#include <Wire.h>
#include <Preferences.h>
#include <math.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>

namespace imu {

static Preferences prefs;
static bool s_enabledPref = false;
static bool s_running = false;
static bool s_ok = false;

static float s_pitch0 = 0, s_roll0 = 0;

static float s_pitch = 0, s_roll = 0, s_yawRate = 0;
static float s_ax = 0, s_ay = 0, s_az = 0;
static float s_q = 0;
static float s_maxP = 0, s_maxR = 0;

static const float RAD2DEG = 57.29578f;

static bool writeReg(uint8_t reg, uint8_t val) {
  Wire.beginTransmission(IMU_ADDR);
  Wire.write(reg); Wire.write(val);
  return Wire.endTransmission() == 0;
}
static bool readRegs(uint8_t reg, uint8_t* buf, uint8_t n) {
  Wire.beginTransmission(IMU_ADDR);
  Wire.write(reg);
  if (Wire.endTransmission(false) != 0) return false;
  if (Wire.requestFrom((int)IMU_ADDR, (int)n) != n) return false;
  for (uint8_t i = 0; i < n; i++) buf[i] = Wire.read();
  return true;
}

// PLL clock, ~44 Hz low-pass filter, 100 Hz samples, +/-500 deg/s and +/-4 g.
static bool initSensor() {

  if (!writeReg(0x6B, 0x01)) return false;
  delay(10);
  writeReg(0x1A, 0x03);
  writeReg(0x19, 0x09);
  writeReg(0x1B, 0x08);
  writeReg(0x1C, 0x08);
  return true;
}

// Read 14 bytes from ACCEL_XOUT_H; skip temperature and scale signed sensor words.
static bool readRaw(float& ax, float& ay, float& az,
                    float& gx, float& gy, float& gz) {
  uint8_t b[14];
  if (!readRegs(0x3B, b, 14)) return false;
  int16_t rax = (b[0] << 8) | b[1], ray = (b[2] << 8) | b[3], raz = (b[4] << 8) | b[5];

  int16_t rgx = (b[8] << 8) | b[9], rgy = (b[10] << 8) | b[11], rgz = (b[12] << 8) | b[13];
  ax = rax / 8192.0f; ay = ray / 8192.0f; az = raz / 8192.0f;
  gx = rgx / 65.5f;   gy = rgy / 65.5f;   gz = rgz / 65.5f;
  return true;
}

// Estimate startup gyro bias from 200 samples, then update at a fixed period.
static void task(void*) {

  float bx = 0, by = 0, bz = 0; int nb = 0;
  for (int i = 0; i < 200; i++) {
    float ax, ay, az, gx, gy, gz;
    if (readRaw(ax, ay, az, gx, gy, gz)) { bx += gx; by += gy; bz += gz; nb++; }
    delay(5);
  }
  if (nb) { bx /= nb; by /= nb; bz /= nb; }

  float pitch = 0, roll = 0;
  bool primed = false;
  uint32_t lastUs = micros();
  const TickType_t period = pdMS_TO_TICKS(1000 / IMU_SAMPLE_HZ);
  TickType_t last = xTaskGetTickCount();

  for (;;) {
    float ax, ay, az, gx, gy, gz;
    if (readRaw(ax, ay, az, gx, gy, gz)) {
      s_ok = true;
      gx -= bx; gy -= by; gz -= bz;

      uint32_t now = micros();
      float dt = (uint32_t)(now - lastUs) * 1e-6f;
      lastUs = now;
      if (dt <= 0.0f || dt > 0.1f) dt = 1.0f / IMU_SAMPLE_HZ;

      float pitchAcc = atan2f(-ax, sqrtf(ay * ay + az * az)) * RAD2DEG;
      float rollAcc  = atan2f(ay, az) * RAD2DEG;
      if (!primed) { pitch = pitchAcc; roll = rollAcc; primed = true; }

      pitch += gy * dt;
      roll  += gx * dt;

      float amag  = sqrtf(ax * ax + ay * ay + az * az);
      float magErr = fabsf(amag - 1.0f);
      float gmag  = sqrtf(gx * gx + gy * gy + gz * gz);

      if (magErr < IMU_MAG_LO && gmag < IMU_STILL_GYRO) {
        bx += IMU_BIAS_TRACK * gx;
        by += IMU_BIAS_TRACK * gy;
        bz += IMU_BIAS_TRACK * gz;
      }

      float tMag  = 1.0f - (magErr - IMU_MAG_LO) / (IMU_MAG_HI - IMU_MAG_LO);
      float tGyro = 1.0f - (gmag  - IMU_GYRO_LO) / (IMU_GYRO_HI - IMU_GYRO_LO);
      if (tMag  < 0) tMag  = 0; else if (tMag  > 1) tMag  = 1;
      if (tGyro < 0) tGyro = 0; else if (tGyro > 1) tGyro = 1;
      float trust = tMag * tGyro;

      float k = IMU_BASE_K * trust;
      pitch += k * (pitchAcc - pitch);
      roll  += k * (rollAcc  - roll);

      float dispP = IMU_SIGN_PITCH * pitch - s_pitch0;
      float dispR = IMU_SIGN_ROLL  * roll  - s_roll0;
      s_pitch = dispP;
      s_roll  = dispR;
      float yr = (fabsf(gz) < IMU_YAW_DEADBAND) ? 0.0f : gz;
      s_yawRate = s_yawRate * 0.7f + yr * 0.3f;
      s_q = s_q * 0.9f + trust * 0.1f;
      s_ax = ax; s_ay = ay; s_az = az;

      if (fabsf(dispP) > s_maxP) s_maxP = fabsf(dispP);
      if (fabsf(dispR) > s_maxR) s_maxR = fabsf(dispR);
    } else {
      s_ok = false;
    }
    vTaskDelayUntil(&last, period ? period : 1);
  }
}

// Read NVS before choosing whether the serial console or I2C owns GPIO1/GPIO3.
void loadPrefs() {
  prefs.begin("imu", true);
  s_enabledPref = prefs.getBool("en", false);
  s_pitch0 = prefs.getFloat("p0", 0);
  s_roll0  = prefs.getFloat("r0", 0);
  prefs.end();
}

bool enabledPref() { return s_enabledPref; }

// Release UART0 before starting I2C. This does not affect K-line UART2.
void begin() {
  Serial.end();
  Wire.begin(PIN_IMU_SDA, PIN_IMU_SCL, IMU_I2C_HZ);
  s_ok = initSensor();
  s_running = true;

  xTaskCreatePinnedToCore(task, "imu", 4096, nullptr, 1, nullptr, 1);
}

// Save the preference; the HTTP handler restarts to reassign the pins.
void setEnabledPref(bool on) {
  prefs.begin("imu", false);
  prefs.putBool("en", on);
  prefs.end();
  s_enabledPref = on;
}

// Add the displayed offsets to the mounting zero and persist them in NVS.
void zero() {

  s_pitch0 += s_pitch;
  s_roll0  += s_roll;
  prefs.begin("imu", false);
  prefs.putFloat("p0", s_pitch0);
  prefs.putFloat("r0", s_roll0);
  prefs.end();
  s_maxP = 0; s_maxR = 0;
}

void resetMax() { s_maxP = 0; s_maxR = 0; }

// Report sensor availability separately from whether the task is running.
void appendObj(String& j) {
  j += "{\"on\":";
  j += s_running ? "true" : "false";
  j += ",\"pref\":";
  j += s_enabledPref ? "true" : "false";
  if (s_running) {
    j += ",\"ok\":"; j += s_ok ? "true" : "false";
    j += ",\"pitch\":"; j += String(s_pitch, 1);
    j += ",\"roll\":";  j += String(s_roll, 1);
    j += ",\"yaw\":";   j += String(s_yawRate, 1);
    j += ",\"ax\":"; j += String(s_ax, 2);
    j += ",\"ay\":"; j += String(s_ay, 2);
    j += ",\"az\":"; j += String(s_az, 2);
    j += ",\"q\":";    j += String(s_q, 2);
    j += ",\"maxp\":"; j += String(s_maxP, 1);
    j += ",\"maxr\":"; j += String(s_maxR, 1);
  }
  j += "}";
}

void appendJson(String& j) {
  j += ",\"imu\":";
  appendObj(j);
}

}
