# D2Lens

**ESP32 K-line diagnostics for the Td5 engine ECU, the SLABS and the BCU of the Land Rover Discovery 2.**

Offline K-line diagnostics for the Land Rover Discovery 2 Td5, using an ESP32-WROOM-32E and a TJA1021 transceiver. Connect a phone or computer to the board's WiFi access point and use its embedded page.

**Languages:** English · [Italiano](docs/README.it.md) · [Français](docs/README.fr.md) · [Deutsch](docs/README.de.md) · [Español](docs/README.es.md).

A hobby project with no intention of making money from it, shared in the hope it is useful to the community. If you really want to, you can buy me a coffee:

[![Buy me a coffee via PayPal](https://img.shields.io/badge/Buy%20me%20a%20coffee-PayPal-00457C?logo=paypal&logoColor=white)](https://paypal.me/VittorioColao)

## Screenshots

<p align="center"><img src="docs/screenshots/landscape-ecu.png" alt="Landscape view: rev counter, speedometer and engine tiles" width="760"></p>

<p align="center"><img src="docs/screenshots/connect.png" alt="Connect tab" width="160"> <img src="docs/screenshots/gauges-ecu.png" alt="Engine gauges" width="160"> <img src="docs/screenshots/faults.png" alt="Faults tab" width="160"> <img src="docs/screenshots/diagnostics.png" alt="Diagnostics tab" width="160"> <img src="docs/screenshots/attitude.png" alt="Attitude tab" width="160"></p>

## Features

- Engine ECU: live values, identification, fault reading/clearing, SecurityAccess and actuator routines.
- SLABS: suspension heights, inputs, supply voltage and fault reading/clearing.
- BCU: raw input/configuration reads (read-only connection; many reads answer without SecurityAccess), exploratory pages, optional on-request SecurityAccess, candidate actuator commands and result export. Unknown settings mappings and values remain unknown.
- Passive K-line monitoring, bounded session shutdown and explicit retry after a failed SecurityAccess attempt.
- Optional MPU-6050 attitude display with vehicle and bubble views, a 45° pitch and roll limit, mounting-zero calibration and peak readings. Its tab appears only when the sensor responds.
- Instrument-cluster style page: two large analog dials and four tiles per reading group. In portrait the tabs are at the bottom; in landscape the reading groups run down the left side and the tabs down the right.
- English, Italian, French, German and Spanish for page text, messages, state labels, fault descriptions, signal names, settings and confirmations. No internet connection or translation service is required.

This repository contains the diagnostic firmware only.

## Hardware

Use the intended ESP32/TJA1021 interface board, with a suitable supply and common ground. The vehicle K-line connects through the transceiver; never connect it directly to an ESP32 GPIO.

| Connection | ESP32 pin |
| --- | --- |
| TJA1021 RXD | GPIO16 |
| TJA1021 TXD | GPIO17 |
| TJA1021 SLP_N | GPIO4 |
| Status LED, active high | GPIO23 |
| BOOT / optional wake | GPIO0 |
| Optional IMU SDA | GPIO1 |
| Optional IMU SCL | GPIO3 |

An enabled IMU takes over the UART0 console pins. Changing that setting restarts the board; K-line UART2 remains available. Keep the vehicle still during startup calibration. The attitude display is an estimate, and its colour thresholds are not vehicle operating limits.

## Build and flash

Install PlatformIO Core, open this folder, and edit `src/config.h`. Set your own `WIFI_AP_PASS` before use. The distributed access point defaults are **D2LENS** / **change-me-d2lens**.

```sh
pio run
pio run --target upload
pio device monitor
```

The platform is pinned to Espressif32 8.0.0, using the Arduino-ESP32 3.x RMT API. The firmware was built with Arduino-ESP32 3.3.12. Dependencies are downloaded on the first build. Generated translation assets are checked in, so Python and Node.js are not needed just to compile the firmware.

After flashing, join the board's WiFi network and open **http://192.168.4.1**. The language selector is on the Connect tab. English is the default; the selection is remembered by each browser. A `?lang=it`, `fr`, `de`, `es` or `en` URL also selects a language when browser storage is unavailable. Changing language reloads the page without issuing a diagnostic command.

Later updates need no cable: build with PlatformIO, join the board's network, enable Developer mode on the Connect tab and upload `.pio/build/d2lens/firmware.bin` in Diagnostics → Firmware update. The page checks that the file is an ESP32 image and asks for confirmation. The board closes the K-line session, writes the idle firmware slot and restarts; an incomplete or invalid file keeps the running firmware. The update is protected by the WiFi password and Developer mode. PlatformIO `espota` OTA is not enabled.

## Operating the diagnostics

1. Switch on the ignition and choose ECU, SLABS or BCU on the Connect tab, which is always available and also holds Disconnect and the Developer mode switch. Only one unit is connected at a time.
2. Gauges shows the reading groups of the connected unit (ECU: Engine, Turbo, Temperatures, Injection, All; SLABS: Suspension, Inputs, Electrical, All; BCU: Readings, Pages 08, Settings). Faults reads fault codes and lights amber with the count when faults are found. Commands groups actuator tests by type. Diagnostics shows identification, the IMU switch, firmware update and traffic. About shows the license and credits.
3. SLABS requires a stationary vehicle. After movement it may need an ignition cycle; reconnection enforces a silence interval.
4. The BCU can be read without Developer mode. Enable Developer mode explicitly for BCU SecurityAccess, vehicle-changing commands or the firmware update. The switch is not a separate password. Actuators and fault clearing require confirmation; use actuator tests with the engine stopped and ignition on.
5. BCU input and configuration scans run once per request. Keepalive continues during the scan; Stop retains partial results. A failed unlock requires an explicit retry.
6. Save results exports canonical data plus a localized `display` copy and the selected `language`. Raw bytes, timestamps, state identifiers and field keys remain stable.

BCU configuration mappings are incomplete: the configuration topics, grouped by function, do not establish a field's address or current value. All-zero input data may be masked. Exploratory bit labels and actuator names need verification; two actuator entries intentionally share the same command. Configuration writes are not implemented.

Configuration exports use catalog schema version 2 with semantic `id` values instead of positional `slot` numbers. Labels are translated and grouped by function; byte mappings and current values remain unconfirmed.

## Localization and development

Editable catalogs are in `locales/{en,it,fr,de,es}.json`. English messages are stable translation keys. Keep placeholders such as `%02X`, `%u` and `%s` in their original order. `web/i18n.js` translates display text and formatted diagnostic messages; protocol identifiers and raw frames are excluded.

```sh
python3 tools/generate_i18n.py
python3 tools/generate_i18n.py --check
bash test/host/run.sh
npm ci
npm test
```

The generator validates matching keys and format placeholders and creates the compressed browser asset and serial tables. The host suite checks authorization, session shutdown, request cancellation and serial translations in all five languages. The Node suite uses a full DOM to check the page, fault rendering, confirmations, escaping and exports in each language. Node.js 18 or newer is required for these development tests.

Serial output is configured independently with `TD5_LOG_LANGUAGE` in `platformio.ini`: `0` English, `1` Italian, `2` French, `3` German, `4` Spanish. HTTP snapshots remain canonical English so several browsers can use different languages simultaneously. Firmware/framework diagnostic output outside the application's own messages is controlled by its upstream libraries.

`BCU_DISABLE_LOCAL_KEYGEN` is an explicit test/build override for unauthenticated BCU operation. Normal builds include `src/bcu_keygen.h`, whose opening comment documents the model. The project is self-contained and does not require external reference material to build or test.

## License and credits

Original D2Lens code is licensed under **GPL-3.0-only**; see [LICENSE](LICENSE). Protocol-data attribution and separately applicable data terms are preserved in [NOTICE.md](NOTICE.md). Hardware execution has not been validated as part of this software-only release preparation.

## BCU seed-to-key algorithm

D2Lens includes the BCU seed-to-key algorithm, which is **currently under testing**. Computing a key does not confirm access: the BCU must return a valid `67 02` response. See the [detailed algorithm description](docs/BCU_SEED_KEY.md), including constants, rotations, special cases, byte order and worked examples.

## Hardware project

The KiCad project is in [hardware/](hardware/). Hardware copyright: **2026 Vittorio Colao**. Its original **CERN-OHL-S-2.0** license is preserved in [hardware/LICENSE](hardware/LICENSE), separately from the firmware license. See [hardware/LEGGIMI.md](hardware/LEGGIMI.md) for the project documentation and the ESP32 footprint’s original CC-BY-SA-4.0 terms.


### BCU observations — 2026-12-05

Source: [discovery2-diag contributors, car test 2026-11-29](https://github.com/Leijoma/discovery2-diag/blob/5fa31d8ae01c800848da69299b72d01eb7e5a966/references/valeo_bcu_capabilities.md), data CC BY-SA 4.0. The implementation is original; upstream code was not copied.

Input scans now include 21 20–2A (four data bytes), followed by D8–E9 and 2C/2D: 31 reads, approximately 62 seconds plus response delays. Authentication is recorded per reading. Equal adjacent scan blocks are only a possible-echo warning, not proof: keepalives intervene and real signals can match. Without unlock, 2B–BF, D4–FF and CC are unverified based on upstream observations. CC remains excluded from the scan. Configuration reads are unchanged; there is no new verified settings-write or seed/key algorithm.

Candidate observations, not confirmed mappings on our car (byte offsets exclude SID/LID):

| Request | Observation |
|---|---|
| 21 21 byte 0 bit 0 | Driver door: 1 open, 0 closed; shown as candidate only for a valid four-byte block without a possible-echo warning |
| 21 20 byte 0 bit 5; 21 24 byte 0 bits 6/7 | Left indicator stalk, not flashing-lamp state |
| 21 21 bytes 1/2, 21 22 bytes 2/3, 21 23 bytes 0/2, 21 24 bytes 1/3, 21 25 byte 1 | Correlations with key position II versus I; no unique ignition decoder |
| 21 27 bytes 0/2; 21 29 byte 0 | Always-fed supply candidates; raw counts, no calibrated voltage scale |
| 21 28 byte 1; 21 29 byte 2 | Supply candidates fed in key position II |
| 21 2A | Constant block so far; meaning unknown |

BCU sessions must be performed with the engine OFF and the vehicle stationary. Upstream observed temporary loss of the instrument cluster and indicators even during reads. The connection dialog asks for confirmation; this is an operator check, not an engine-state interlock. Their observed ~3-second bus-rest requirement after leaving the Td5 is already covered by our initial 5-second rest. Our transport already removes and validates the checksum; no upstream tolerant-parser workaround is needed. Their snapshot tool's unconditional last-byte removal must not be copied.
