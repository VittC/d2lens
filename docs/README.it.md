# D2Lens — Italiano

Diagnostica K-line offline per Discovery 2 Td5 con ESP32 e TJA1021. Include ECU motore, SLABS, BCU e sensore inerziale opzionale.

[![Offrimi un caffè con PayPal](https://img.shields.io/badge/Offrimi%20un%20caff%C3%A8-PayPal-00457C?logo=paypal&logoColor=white)](https://paypal.me/VittorioColao)

## Schermate

<p align="center"><img src="screenshots/landscape-ecu.png" alt="Vista orizzontale: contagiri, tachimetro e riquadri motore" width="760"></p>

<p align="center"><img src="screenshots/connect.png" alt="Scheda Connetti" width="160"> <img src="screenshots/gauges-ecu.png" alt="Strumenti motore" width="160"> <img src="screenshots/faults.png" alt="Scheda Guasti" width="160"> <img src="screenshots/diagnostics.png" alt="Scheda Diagnosi" width="160"> <img src="screenshots/attitude.png" alt="Scheda Assetto" width="160"></p>

<p align="center"><sub>Schermate ottenute con dati simulati, non da un veicolo reale.</sub></p>

## Avvio

Installa PlatformIO, apri la cartella e imposta una password WiFi personale in `src/config.h`. Esegui `pio run` per compilare e `pio run --target upload` per caricare via USB. Collegati alla rete **D2LENS** e apri **http://192.168.4.1**. La password distribuita è **change-me-d2lens**: cambiala prima dell'uso.

Seleziona Italiano nel menu Lingua della scheda Connetti. La scelta è salvata nel browser; puoi anche usare `?lang=it`. Pagina, messaggi, stati, guasti e conferme sono tradotti senza internet. Per la console seriale imposta `TD5_LOG_LANGUAGE=1` in `platformio.ini` e ricompila.

## Utilizzo

Accendi il quadro e scegli una centralina alla volta. La SLABS richiede il veicolo fermo e può richiedere un ciclo del quadro dopo uno spostamento. Il Developer mode abilita BCU e comandi che modificano lo stato del veicolo; gli attuatori richiedono conferma, motore spento e quadro acceso. Il Developer mode non è una password aggiuntiva.

Le letture BCU sono grezze. Le impostazioni sono raggruppate per funzione. I loro valori non sono determinabili finché il collegamento ai byte non è verificato. Nomi degli attuatori e interpretazioni dei bit restano candidati. Salva risultati esporta dati originali e una copia dei testi nella lingua scelta. Dopo un SecurityAccess fallito è necessario richiedere esplicitamente un nuovo tentativo.

Le esportazioni della configurazione usano lo schema catalogo versione 2, con identificatori semantici `id` al posto dei numeri di posizione `slot`. Le etichette sono tradotte e raggruppate per funzione; mapping dei byte e valori attuali restano da confermare.

L'IMU usa GPIO1/GPIO3 e disabilita la console seriale; abilitarlo o disabilitarlo riavvia la scheda. Calibralo a veicolo fermo e in piano. I colori della visualizzazione non indicano limiti di guida sicura. La scheda Assetto compare solo quando il sensore risponde; il limite mostrato è 45° sia per il beccheggio sia per il rollio.

La scheda Connetti è sempre disponibile (centralina, Disconnetti, Developer mode). Strumenti mostra due quadranti e quattro riquadri per gruppo; Guasti si accende in ambra con il numero dei guasti letti. In orizzontale i gruppi stanno a sinistra e le schede a destra.

## Sviluppo e licenza

`python3 tools/generate_i18n.py` rigenera le traduzioni incorporate. Verifica con `bash test/host/run.sh`, poi `npm ci` e `npm test`. Il codice originale è GPL-3.0-only; attribuzioni e condizioni dei dati sono in `NOTICE.md`. Pin, aggiornamento del firmware e dettagli tecnici sono nel [README principale](../README.md).

## Algoritmo seed-to-key BCU

D2Lens include l’algoritmo seed-to-key BCU, **attualmente in fase di testing**. Il calcolo della chiave non conferma l’accesso: la BCU deve rispondere con un `67 02` valido. La [guida dettagliata](BCU_SEED_KEY.it.md) spiega costanti, rotazioni, casi speciali, ordine dei byte ed esempi.

## Progetto hardware

Il progetto KiCad è in [hardware/](../hardware/). Copyright hardware: **2026 Vittorio Colao**. La licenza originale **CERN-OHL-S-2.0** è conservata in [hardware/LICENSE](../hardware/LICENSE), separatamente dalla licenza del firmware. [hardware/LEGGIMI.md](../hardware/LEGGIMI.md) contiene la documentazione e l’indicazione della licenza originale CC-BY-SA-4.0 del footprint ESP32.

## Sostieni il progetto

D2Lens è gratuito e sviluppato nel tempo libero. Se ti è stato utile con la tua Discovery, puoi offrirmi un caffè:

[![Offrimi un caffè con PayPal](https://img.shields.io/badge/Offrimi%20un%20caff%C3%A8-PayPal-00457C?logo=paypal&logoColor=white)](https://paypal.me/VittorioColao)
