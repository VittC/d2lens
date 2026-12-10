# Interfaccia K-line TD5 (ESP32-WROOM-32E + TJA1021)

Progetto KiCad (versione 8 o successiva). Il TJA1021 è montato direttamente sulla scheda, quindi niente modulo cinese, niente zener e niente partitore: l'uscita RXD open-drain è tirata a 3,3 V da R1.

## Contenuto

- `kline-td5.kicad_pro`, `kline-td5.kicad_sch`: progetto e schema
- `kline.kicad_sym`, `kline.pretty/`: simboli e footprint del progetto (il footprint ESP32-WROOM-32E viene dalla libreria ufficiale Espressif, licenza CC-BY-SA 4.0)
- `kline-std.pretty/`: footprint standard (resistenze, condensatori, diodi, SOIC-8, connettori, pulsanti) copiati nel progetto per renderlo autonomo
- `sym-lib-table`, `fp-lib-table`: tabelle locali, KiCad trova da solo le librerie del progetto
- `BOM_JLCPCB.csv`: lista componenti SMD con codici LCSC, formato JLCPCB
- `da_saldare_a_mano.csv`: morsettiera, connettore di programmazione e pulsanti (through-hole)
- `netlist.txt`: elenco delle connessioni, utile per un controllo a colpo d'occhio

## Lo schema

I componenti sono collegati tramite etichette di net (stesso nome = stesso filo), non con fili lunghi. Blocchi:

1. **Ingresso auto**: J1 (OBD 16 = +12 V, 7 = K-line, 4/5 = GND), D1 SS34 contro l'inversione di polarità, D2 SMAJ24A TVS, C1 e C2.
2. **Transceiver**: U1 TJA1021. RXD su IO16 con pull-up R1 a 3,3 V, TXD da IO17, SLP_N da IO4, WAKE_N a VBAT (non usato, come da datasheet). Pull-up master della K-line: D3 + R2 1 kΩ verso VBAT. C3 220 pF sulla linea.
3. **Alimentazione**: U2 AP63203 (buck a 3,3 V fisso, ingresso fino a 32 V), C4, C5 bootstrap, L1 3,6 µH, C6 e C7 22 µF.
4. **ESP32**: U3 WROOM-32E, C8 e C9 di disaccoppiamento, EN con R3, C10 e pulsante RESET, IO0 con R4 e pulsante BOOT, LED di stato su IO23.
5. **Programmazione**: J2 (GND, TX0, RX0, 3V3).

## Pin ESP32

| Funzione | GPIO |
|---|---|
| K-line RX (UART2) | IO16 |
| K-line TX (UART2) | IO17 |
| SLP_N transceiver | IO4 |
| LED | IO23 |
| Programmazione | IO1 (TX0), IO3 (RX0) |

IO4 ha un pull-down interno al reset: il transceiver resta in sleep finché il firmware non porta IO4 alto. Il timeout di TXD del TJA1021 è minimo 27 ms, quindi i 25 ms del fast init passano.

## Come programmarlo

Adattatore USB-seriale **a 3,3 V** su J2: GND con GND, TX dell'adattatore su pin 3 (RX0), RX dell'adattatore su pin 2 (TX0). Tieni premuto BOOT, premi e rilascia RESET, rilascia BOOT, poi carica. Dopo il primo caricamento conviene l'aggiornamento via WiFi (OTA).

Alimentazione al banco: o 12 V su J1 (alimentatore da banco), oppure 3,3 V sul pin 4 di J2 se l'adattatore regge circa 500 mA. Mai le due cose insieme.

## Dalla scheda allo schema PCB

1. Apri il progetto, controlla lo schema, lancia la verifica ERC.
2. Strumenti > Aggiorna PCB dallo schema.
3. Disponi i componenti: la parte d'antenna del WROOM sul bordo scheda, senza rame sotto (vedi indicazioni Espressif). Buck compatto: C4, U2, L1, C6, C7 vicini, anello di commutazione corto. TJA1021 vicino a J1.
4. Sbroglia (a mano o con un autorouter), piano di massa sul lato inferiore.
5. File > Fabbricazione: Gerber, file di foratura e file di posizionamento per JLCPCB, più `BOM_JLCPCB.csv`.

## Da verificare prima dell'ordine

- **Codici LCSC**: verificati online TJA1021 (C128810), AP63203 (C780769), ESP32-WROOM-32E-N4 (C701341), SMAJ24A (C90510), condensatore 10 µF 50 V 1206 (C13585), induttanza SWPA4020S3R6MT (C142483). Gli altri sono codici "basic" comuni di JLCPCB: l'importazione BOM sul loro sito mostra subito se qualcosa non corrisponde.
- **Footprint di L1**: ho usato quello Bourns SRN4018 (4 x 4 mm), compatibile come ingombro con la Sunlord SWPA4020. Confronta le piazzole con il datasheet Sunlord.
- **Protezione**: SMAJ24A taglia intorno ai 39 V sui picchi, sopra il massimo continuo dell'AP63203 (35 V, 40 V per 400 ms). Per i transitori normali va bene; per un load dump completo serve una protezione più robusta.

## Licenza

Copyright 2026 Vittorio Colao.

Questa cartella corrisponde a `hardware/` nel repository d2lens; il firmware ha una licenza propria. Il progetto hardware (schema, PCB, simboli, footprint, BOM e file di fabbricazione) è rilasciato sotto la **CERN Open Hardware Licence Version 2 - Strongly Reciprocal** (SPDX: `CERN-OHL-S-2.0`). Il testo completo è nel file `LICENSE`; la versione ufficiale è su https://cern-ohl.web.cern.ch/ .

Puoi studiare, modificare, produrre e distribuire la scheda; se distribuisci il progetto modificato o schede basate su di esso, devi rendere disponibili i sorgenti completi sotto la stessa licenza. Il progetto è fornito senza alcuna garanzia.

Eccezione: il footprint ESP32-WROOM-32E proviene dalla libreria ufficiale Espressif e resta sotto la sua licenza originale (CC-BY-SA 4.0).

Source Location: https://github.com/VittC/d2lens (cartella `hardware/`)
