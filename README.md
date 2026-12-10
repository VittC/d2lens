# D2Lens

**ESP32 K-line diagnostics for the Td5 engine ECU, the SLABS and the BCU of the Land Rover Discovery 2.**

Offline K-line diagnostics for the Land Rover Discovery 2 Td5, using an ESP32-WROOM-32E and a TJA1021 transceiver. Connect a phone or computer to the board's WiFi access point and use its embedded page.

**Languages:** English · [Italiano](docs/README.it.md) · [Français](docs/README.fr.md) · [Deutsch](docs/README.de.md) · [Español](docs/README.es.md).

[![Buy me a coffee via PayPal](https://img.shields.io/badge/Buy%20me%20a%20coffee-PayPal-00457C?logo=paypal&logoColor=white)](https://paypal.me/VittorioColao)

## Screenshots

<p align="center"><img src="docs/screenshots/landscape-ecu.png" alt="Landscape view: rev counter, speedometer and engine tiles" width="760"></p>

<p align="center"><img src="docs/screenshots/connect.png" alt="Connect tab" width="160"> <img src="docs/screenshots/gauges-ecu.png" alt="Engine gauges" width="160"> <img src="docs/screenshots/faults.png" alt="Faults tab" width="160"> <img src="docs/screenshots/diagnostics.png" alt="Diagnostics tab" width="160"> <img src="docs/screenshots/attitude.png" alt="Attitude tab" width="160"></p>

<p align="center"><sub>Screenshots taken with simulated data, not from a real vehicle.</sub></p>

## Features

- Engine ECU: live values, identification, fault reading/clearing, SecurityAccess and actuator routines.
- SLABS: suspension heights, inputs, supply voltage and fault reading/clearing.
- BCU: raw input/configuration reads, exploratory pages, SecurityAccess, candidate actuator commands and result export. Unknown settings mappings and values remain unknown.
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
4. Enable Developer mode explicitly to use BCU, vehicle-changing commands or the firmware update. The switch is not a separate password. Actuators and fault clearing require confirmation; use actuator tests with the engine stopped and ignition on.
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

## Support the project

D2Lens is free and developed in spare time. If it helped you with your Discovery, you can buy me a coffee:

[![Buy me a coffee via PayPal](https://img.shields.io/badge/Buy%20me%20a%20coffee-PayPal-00457C?logo=paypal&logoColor=white)](https://paypal.me/VittorioColao)
