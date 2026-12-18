# D2Lens: notes for Claude

Read `README.md` and `NOTICE.md` before changing anything. This is a **public** repository: nothing private (passwords, keys, the owner's car data, personal paths) goes into commits.

## What it is

Offline K-line diagnostics for the Land Rover Discovery 2 Td5 (engine ECU, SLABS and BCU) on an ESP32-WROOM-32E with a TJA1021 transceiver. The board runs a WiFi access point and serves a web page (http://192.168.4.1) used from a phone or computer.

## Layout

- `src/`: Arduino-ESP32 firmware built with PlatformIO. `kline.*` (bus and timing), `td5.*` and `td5_security.*` (engine ECU, seed-to-key credited to Paul Jacobson's td5keytool), `bcu_*.h` (BCU protocol, reads, settings catalog, key generation under test), `web.*` and `web_page.h` (embedded page), `imu.*` (optional attitude sensor), `i18n*.h` (generated), `config.h` (AP name and password).
- `web/`, `locales/{en,it,fr,de,es}.json`, `tools/generate_i18n.py`: translations. English strings are the stable keys.
- `test/host/`: host test suite (C++) and Node DOM tests.
- `hardware/`: KiCad project (`kline-td5.*`), BOM for JLCPCB. Hardware license CERN-OHL-S-2.0, separate from the firmware (GPL-3.0-only).
- `docs/`: translated READMEs, `BCU_SEED_KEY.md` (BCU algorithm, under testing), `VALIDATION.md`.

## Commands

```sh
pio run                          # build
pio run --target upload          # USB flash (first time only)
pio device monitor
python3 tools/generate_i18n.py   # after editing locales
python3 tools/generate_i18n.py --check
bash test/host/run.sh
npm ci && npm test               # Node 18+
```

Later updates go over WiFi: Developer mode on the Connect tab, then upload `.pio/build/d2lens/firmware.bin` in Diagnostics. PlatformIO espota OTA is not used.

## Hardware facts that the code depends on

- K-line UART2: RXD GPIO16, TXD GPIO17; TJA1021 SLP_N GPIO4; status LED GPIO23 (active high); optional IMU on GPIO1/GPIO3 (takes over the UART0 console).
- The TJA1021 cannot do the 5-baud slow init on its own (TXD dominant timeout of about 27 ms). Slow init for the BCU works with short RMT pulses on TXD during low bits, so **no external transistor is needed**.
- The platform is pinned to `espressif32@8.0.0` (Arduino-ESP32 3.x RMT API). Do not bump it without retesting slow init on the car.

## Rules

- **Vehicle safety first.** Actuator tests and fault clearing require confirmation; SLABS needs a stationary vehicle. Any command that changes the vehicle stays behind Developer mode.
- **BCU mappings are candidates.** Bit labels and settings in the BCU catalog are unconfirmed unless tested on the car. Mark new findings as candidates with their source and date, as in the README. Configuration writes are not implemented and should not be added without explicit request.
- **Attribution.** Protocol data from Ekaitza_Itzali and discovery2-diag keep their credits and CC BY-SA 4.0 terms (`NOTICE.md`, `LICENSES/`). Write original code; do not copy upstream implementations.
- **Translations.** Every user-visible string goes through the locales; keep `%02X`, `%u`, `%s` placeholders in the same order; regenerate and run the checks.
- Keep the five READMEs in step when user-facing behaviour changes.

## Related work (not in this repo)

- Owner's local KiCad project: `~/Scaricati/kline-td5`; older firmware TD5diag: `~/Documenti/TD5diag/src`.
- Planned in a separate branch: a tracker mode (Apple and Google networks) with every anti-stalking measure in one file and no fixed BLE identity; WiFi kept off until the owner's phone is recognised over BLE.
- The same K-line module will feed the home-made car radio project (smartcar).
