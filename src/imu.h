// SPDX-License-Identifier: GPL-3.0-only
// Optional MPU-6050 / GY-521 inertial sensor on I2C, independent of K-line.
// Reports pitch and roll in degrees, yaw rate in degrees/second and sensor-axis
// acceleration in g, including gravity. No absolute heading is provided.
// GPIO1/GPIO3 are shared with the serial console. Enabling or disabling the
// sensor requires a restart. Preferences and mounting offsets are saved in NVS.
#pragma once
#include <Arduino.h>

namespace imu {

void loadPrefs();

bool enabledPref();

void begin();

void setEnabledPref(bool on);

void zero();

void resetMax();

void appendJson(String& j);

void appendObj(String& j);

}
