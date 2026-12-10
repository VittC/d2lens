// SPDX-License-Identifier: GPL-3.0-only
// HTTP endpoints expose canonical English display text and stable protocol
// identifiers. The offline browser bundle localizes display text per client.
// GET /api/signals: metadata; /api/state: session snapshot; /api/log: traffic.
// POST /api/cmd: session commands; /api/dev: developer mode; /api/act and
// /api/bcu_act: actuator commands; /api/update: firmware upload in developer
// mode. IMU preference changes and firmware updates restart the board.
// Mutating requests enqueue work; K-line operations execute on their own task.
#include "web.h"
#include "config.h"
#include "td5.h"
#include "bcu_actions.h"
#include "bcu_settings_catalog.h"
#include "kline.h"
#include "imu.h"
#include "web_page.h"
#include "i18n_web.h"
#include "i18n.h"
#include <WiFi.h>
#include <WebServer.h>
#include <Update.h>

namespace web {

static WebServer server(80);

static void handleRoot() {
  server.send_P(200, "text/html; charset=utf-8", INDEX_HTML);
}

// Metadata order must match the value array returned by /api/state.
static void handleSignals() {
  String j = "[";
  for (size_t i = 0; i < TD5_SIGNAL_COUNT; i++) {
    const Td5Signal& s = TD5_SIGNALS[i];
    if (i) j += ',';
    j += "{\"id\":\"";   j += s.id;
    j += "\",\"label\":\""; j += s.label;
    j += "\",\"unit\":\"";  j += s.unit;
    j += "\",\"group\":\""; j += s.group;
    j += "\",\"bit\":";     j += (s.kind == SigKind::BIT) ? "true" : "false";
    j += ",\"cand\":";      j += s.candidate ? "true" : "false";
    j += ",\"mod\":\"";
    j += (s.module == Module::SLABS) ? "SLABS" : (s.module == Module::BCU) ? "BCU" : "ECU";
    j += '"';

    int dec = s.scale >= 1.0f ? 0 : s.scale >= 0.1f ? 1 : s.scale >= 0.01f ? 2 : 3;
    if (s.scale > 0.2f && s.scale < 1.0f) dec = 1;
    j += ",\"dec\":"; j += dec;
    j += '}';
  }
  j += ']';
  server.send(200, "application/json", j);
}

static void handleState() {
  server.sendHeader("Cache-Control", "no-store");

  String s = td5::stateJson();
  if (s.endsWith("}")) {
    s.remove(s.length() - 1);
    imu::appendJson(s);
    s += "}";
  }
  server.send(200, "application/json", s);
}

static void handleLog() {
  server.sendHeader("Cache-Control", "no-store");
  server.send(200, "application/json", kline::logJson());
}

static void handleCmd() {
  const String c = server.arg("c");
  if      (c == "connect")    td5::command(Td5Cmd::CONNECT);
  else if (c == "connect_slabs") td5::command(Td5Cmd::CONNECT_SLABS);
  else if (c == "connect_bcu")   td5::command(Td5Cmd::CONNECT_BCU);
  else if (c == "disconnect") td5::command(Td5Cmd::DISCONNECT);
  else if (c == "faults")     td5::command(Td5Cmd::READ_FAULTS);
  else if (c == "bcu_inputs")   td5::command(Td5Cmd::BCU_INPUTS);
  else if (c == "bcu_settings") td5::command(Td5Cmd::BCU_SETTINGS);
  else if (c == "bcu_stop")     td5::command(Td5Cmd::BCU_STOP);
  else if (c == "bcu_pages")    td5::command(Td5Cmd::BCU_PAGES);
  else if (c == "sec_retry")    td5::command(Td5Cmd::SEC_RETRY);
  else if (c == "bcu_sec")      td5::command(Td5Cmd::BCU_SEC);   // optional BCU SecurityAccess
  else if (c == "sniff_on")   td5::command(Td5Cmd::SNIFF_ON);
  else if (c == "sniff_off")  td5::command(Td5Cmd::SNIFF_OFF);
  else { server.send(400, "application/json", "{\"ok\":false}"); return; }
  server.send(200, "application/json", "{\"ok\":true}");
}

static void handleActuators() {
  String j = "[";
  for (size_t i = 0; i < TD5_ACTUATOR_COUNT; i++) {
    if (i) j += ',';
    j += "{\"i\":"; j += i;
    j += ",\"id\":\""; j += TD5_ACTUATORS[i].id;
    j += "\",\"label\":\""; j += TD5_ACTUATORS[i].label;
    j += "\"}";
  }
  j += ']';
  server.send(200, "application/json", j);
}

static void handleBcuActuators() {
  String j = "[";
  for (size_t i = 0; i < bcu::ACTION_COUNT; ++i) {
    if (i) j += ',';
    const auto& a = bcu::ACTIONS[i];
    j += "{\"i\":"; j += i;
    j += ",\"label\":\""; j += a.name;
    j += "\",\"group\":\""; j += i < 17 ? "BODY" : "SECURITY";
    j += "\",\"candidate\":true,\"duplicate\":";
    j += (i == 13 || i == 24) ? "true" : "false";
    j += ",\"frame\":\"";
    for (size_t n = 0; n < sizeof(a.frame); ++n) {
      char h[4]; snprintf(h, sizeof(h), n ? " %02X" : "%02X", a.frame[n]); j += h;
    }
    j += "\"}";
  }
  j += ']';
  server.send(200, "application/json", j);
}

// Reject empty, signed, nonnumeric or out-of-range indices.
static bool actuatorIndex(const String& value, size_t count, int& index) {
  if (!value.length() || value.length() > 3) return false;
  for (size_t i = 0; i < value.length(); ++i)
    if (value[i] < '0' || value[i] > '9') return false;
  index = value.toInt();
  return size_t(index) < count;
}

static void handleBcuAct() {
  int index;
  if (!actuatorIndex(server.arg("i"), bcu::ACTION_COUNT, index)) {
    server.send(400, "application/json", "{\"ok\":false}"); return;
  }
  const bool ok = td5::runBcuActuator(index);
  server.send(ok ? 202 : 409, "application/json", ok ? "{\"ok\":true}" : "{\"ok\":false}");
}

static void handleDev() {
  td5::setDevMode(server.arg("en") == "1");
  server.send(200, "application/json", "{\"ok\":true}");
}

static void handleImuState() {
  server.sendHeader("Cache-Control", "no-store");
  String j; imu::appendObj(j);
  server.send(200, "application/json", j);
}

// Allow the HTTP response to leave before restarting the board.
static void handleImu() {
  const bool on = server.arg("en") == "1";
  imu::setEnabledPref(on);
  server.send(200, "application/json", "{\"ok\":true,\"reboot\":true}");
  delay(300);
  ESP.restart();
}

static void handleImuZero() {
  imu::zero();
  server.send(200, "application/json", "{\"ok\":true}");
}

static void handleImuMaxReset() {
  imu::resetMax();
  server.send(200, "application/json", "{\"ok\":true}");
}

static void handleAct() {
  const String a = server.arg("i");
  if (a == "clear") td5::clearFaults();
  else {
    int index;
    if (!actuatorIndex(a, TD5_ACTUATOR_COUNT, index)) {
      server.send(400, "application/json", "{\"ok\":false}"); return;
    }
    td5::runActuator(index);
  }
  server.send(200, "application/json", "{\"ok\":true}");
}

// POST /api/update receives a multipart firmware.bin in developer mode only.
// The K-line session is closed first. Update writes the idle OTA partition and
// validates the image; a rejected or incomplete file keeps the running firmware.
static bool fwStarted = false;
static String fwError;

static void handleFwUpload() {
  HTTPUpload &up = server.upload();
  if (up.status == UPLOAD_FILE_START) {
    fwStarted = true;
    fwError = "";
    if (!td5::devMode()) { fwError = "dev"; return; }
    td5::command(Td5Cmd::DISCONNECT);
    Serial.printf(i18n::translate("Firmware: receiving %s\n").c_str(), up.filename.c_str());
    if (!Update.begin(UPDATE_SIZE_UNKNOWN, U_FLASH)) fwError = Update.errorString();
  } else if (up.status == UPLOAD_FILE_WRITE) {
    if (fwError.length()) return;
    if (Update.write(up.buf, up.currentSize) != up.currentSize) {
      fwError = Update.errorString();
      Update.abort();
    }
  } else if (up.status == UPLOAD_FILE_END) {
    if (fwError.length()) return;
    if (!Update.end(true)) fwError = Update.errorString();
    else Serial.printf(i18n::translate("Firmware: %u bytes written, restarting\n").c_str(), (unsigned)up.totalSize);
  } else if (up.status == UPLOAD_FILE_ABORTED) {
    if (Update.isRunning()) Update.abort();
    fwError = "aborted";
  }
}

static void handleFwDone() {
  if (!fwStarted) fwError = "nofile";
  fwStarted = false;
  if (fwError.length()) {
    String e = fwError;
    e.replace("\"", "'");
    server.send(fwError == "dev" ? 403 : 400, "application/json",
                "{\"ok\":false,\"error\":\"" + e + "\"}");
    fwError = "";
    return;
  }
  server.send(200, "application/json", "{\"ok\":true,\"reboot\":true}");
  delay(300);
  ESP.restart();
}

void begin() {

  WiFi.mode(WIFI_AP);
  WiFi.softAP(WIFI_AP_SSID, WIFI_AP_PASS);
  Serial.printf(i18n::translate("WiFi: network %s, page http://%s\n").c_str(), WIFI_AP_SSID,
                WiFi.softAPIP().toString().c_str());

  server.on("/", HTTP_GET, handleRoot);
  server.on("/i18n.js", HTTP_GET, [] {
    server.sendHeader("Content-Encoding", "gzip");
    server.sendHeader("Cache-Control", "no-cache");
    server.send_P(200, "application/javascript; charset=utf-8", reinterpret_cast<const char*>(I18N_JS_GZ), sizeof(I18N_JS_GZ));
  });
  server.on("/api/signals", HTTP_GET, handleSignals);
  server.on("/api/state", HTTP_GET, handleState);
  server.on("/api/log", HTTP_GET, handleLog);
  server.on("/api/cmd", HTTP_POST, handleCmd);
  server.on("/api/actuators", HTTP_GET, handleActuators);
  server.on("/api/bcu_actuators", HTTP_GET, handleBcuActuators);
  server.on("/api/bcu_settings_catalog", HTTP_GET, [] {
    server.send_P(200, "application/json; charset=utf-8", bcu::SETTINGS_CATALOG_JSON);
  });
  server.on("/api/bcu_act", HTTP_POST, handleBcuAct);
  server.on("/api/dev", HTTP_POST, handleDev);
  server.on("/api/imu", HTTP_POST, handleImu);
  server.on("/api/imu_state", HTTP_GET, handleImuState);
  server.on("/api/imu_zero", HTTP_POST, handleImuZero);
  server.on("/api/imu_maxreset", HTTP_POST, handleImuMaxReset);
  server.on("/api/act", HTTP_POST, handleAct);
  server.on("/api/update", HTTP_POST, handleFwDone, handleFwUpload);
  server.onNotFound([] { server.send(404, "text/plain", "not found"); });
  server.begin();
}

void loop() {
  server.handleClient();
}

int clients() {
  return WiFi.softAPgetStationNum();
}

}
