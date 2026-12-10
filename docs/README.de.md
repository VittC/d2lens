# D2Lens — Deutsch

Offline-K-Line-Diagnose für Discovery 2 Td5 mit ESP32 und TJA1021: Motor-ECU, SLABS, BCU und optionaler Neigungssensor.

[![Spendier mir einen Kaffee mit PayPal](https://img.shields.io/badge/Spendier%20mir%20einen%20Kaffee-PayPal-00457C?logo=paypal&logoColor=white)](https://paypal.me/VittorioColao)

## Bildschirmfotos

<p align="center"><img src="screenshots/landscape-ecu.png" alt="Querformat: Drehzahlmesser, Tachometer und Motorkacheln" width="760"></p>

<p align="center"><img src="screenshots/connect.png" alt="Tab Verbinden" width="160"> <img src="screenshots/gauges-ecu.png" alt="Motoranzeigen" width="160"> <img src="screenshots/faults.png" alt="Tab Fehler" width="160"> <img src="screenshots/diagnostics.png" alt="Tab Diagnose" width="160"> <img src="screenshots/attitude.png" alt="Tab Neigung" width="160"></p>

<p align="center"><sub>Mit simulierten Daten aufgenommen, nicht an einem echten Fahrzeug.</sub></p>

## Start

PlatformIO installieren und ein eigenes WLAN-Passwort in `src/config.h` einstellen. Mit `pio run` kompilieren, mit `pio run --target upload` per USB übertragen. Mit **D2LENS** verbinden und **http://192.168.4.1** öffnen. Das mitgelieferte Passwort **change-me-d2lens** vor Verwendung ändern.

Deutsch im Menü Sprache im Register Verbinden auswählen oder `?lang=de` verwenden. Der Browser speichert die Sprache. Seite, Meldungen, Zustände, Fehler und Bestätigungen funktionieren ohne Internet. Für die serielle Konsole `TD5_LOG_LANGUAGE=3` in `platformio.ini` setzen und neu kompilieren.

## Bedienung

Zündung einschalten und jeweils ein Steuergerät auswählen. SLABS erfordert ein stehendes Fahrzeug; nach einer Bewegung kann erneutes Einschalten der Zündung erforderlich sein. Der Entwicklermodus gibt BCU und Fahrzeugaktionen frei. Aktoren verlangen Bestätigung; Motor ausgeschaltet und Zündung eingeschaltet lassen. Der Modus ist kein zusätzliches Passwort.

BCU-Abfragen liefern Rohdaten. Die Einstellungen sind nach Funktion gruppiert. Ihre Werte bleiben unbestimmt, solange die Bytezuordnung unbekannt ist. Aktornamen und Bitinterpretationen müssen geprüft werden. Der Export enthält Originaldaten und eine übersetzte Textkopie. Nach fehlgeschlagenem SecurityAccess muss ein neuer Versuch ausdrücklich angefordert werden.

Konfigurationsexporte verwenden Katalogschema Version 2 mit semantischen `id`-Werten statt Positionsnummern `slot`. Bezeichnungen sind übersetzt und nach Funktion gruppiert; Bytezuordnung und aktuelle Werte bleiben unbestätigt.

Die IMU verwendet GPIO1/GPIO3 und deaktiviert die serielle Konsole. Ein- oder Ausschalten startet die Platine neu. Bei stehendem Fahrzeug auf ebener Fläche kalibrieren. Die Anzeigefarben sind keine sicheren Fahrgrenzen. Das Register Neigung erscheint nur, wenn der Sensor antwortet; die angezeigte Grenze beträgt 45° für Nick- und Rollwinkel.

Das Register Verbinden ist immer verfügbar (Steuergerät, Trennen, Entwicklermodus). Anzeigen zeigt zwei Rundinstrumente und vier Kacheln pro Gruppe; Fehler leuchtet orange mit der Anzahl gelesener Fehler. Im Querformat stehen die Gruppen links und die Register rechts.

## Entwicklung und Lizenz

Übersetzungen mit `python3 tools/generate_i18n.py` erzeugen. Mit `bash test/host/run.sh`, anschließend `npm ci` und `npm test` prüfen. Originalcode unter GPL-3.0-only; Quellenangaben und Datenbedingungen in `NOTICE.md`. Pinbelegung, Firmware-Update und Details im [Haupt-README](../README.md).

## BCU-Seed-to-Key-Algorithmus

D2Lens enthält den BCU-Seed-to-Key-Algorithmus, der sich **derzeit in der Testphase** befindet. Die Schlüsselberechnung bestätigt keinen Zugang: Die BCU muss eine gültige Antwort `67 02` liefern. Die [ausführliche Beschreibung](BCU_SEED_KEY.de.md) erläutert Konstanten, Rotationen, Sonderfälle, Byte-Reihenfolge und Beispiele.

## Hardwareprojekt

Das KiCad-Projekt befindet sich in [hardware/](../hardware/). Hardware-Copyright: **2026 Vittorio Colao**. Die ursprüngliche Lizenz **CERN-OHL-S-2.0** bleibt in [hardware/LICENSE](../hardware/LICENSE) erhalten, unabhängig von der Firmware-Lizenz. [hardware/LEGGIMI.md](../hardware/LEGGIMI.md) enthält die Dokumentation und die ursprünglichen CC-BY-SA-4.0-Bedingungen des ESP32-Footprints.

## Projekt unterstützen

D2Lens ist kostenlos und entsteht in der Freizeit. Wenn es dir bei deinem Discovery geholfen hat, kannst du mir einen Kaffee spendieren:

[![Spendier mir einen Kaffee mit PayPal](https://img.shields.io/badge/Spendier%20mir%20einen%20Kaffee-PayPal-00457C?logo=paypal&logoColor=white)](https://paypal.me/VittorioColao)
