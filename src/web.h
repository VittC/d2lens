// SPDX-License-Identifier: GPL-3.0-only
// WiFi access point, HTTP JSON API, embedded offline page and firmware upload.
// Call begin() once, then call loop() frequently to serve HTTP.
// clients() reports devices associated with the board access point.
#pragma once
#include <Arduino.h>

namespace web {

void begin();

void loop();

int clients();

}
