# Algoritmo seed-to-key BCU

[English](BCU_SEED_KEY.md) · [Italiano](BCU_SEED_KEY.it.md) · [Français](BCU_SEED_KEY.fr.md) · [Deutsch](BCU_SEED_KEY.de.md) · [Español](BCU_SEED_KEY.es.md)

**Identificazione: Vittorio Colao. Stato: attualmente in fase di testing.** D2Lens include un algoritmo deterministico che calcola una chiave a 16 bit dal seed BCU a 16 bit per SecurityAccess, servizio `0x27`. Questa guida descrive il calcolo implementato; non dichiara una validazione su tutte le varianti BCU.

## Protocollo e implementazione

L’implementazione è in [src/bcu_keygen.h](../src/bcu_keygen.h); la validazione della sessione è in [src/bcu_protocol.h](../src/bcu_protocol.h). Si richiede `27 01`, si accetta esattamente `67 01` seguito da due byte seed, si calcola la chiave numerica e si invia `27 02` seguito da due byte key. Solo la risposta esatta `67 02` conferma l’accesso. `bcuComputeKey(seed, key)` restituisce true quando ha calcolato un valore, non quando l’accesso è stato accordato. Uno scambio rifiutato non viene ripetuto automaticamente. Le build normali includono l’algoritmo; `BCU_DISABLE_LOCAL_KEYGEN` lo disabilita per i test.


## Campi del seed e aritmetica

Tutti i valori sono senza segno. Il bit 0 è il meno significativo. Seed e chiave hanno 16 bit; XOR combina i contributi senza riporto. I campi seguenti hanno intervalli u = 0–63, n = 0–31, v = 0–255 e h = 0–511. Il bit 15 è escluso da v ma incluso in h. Il bit 6 interviene nella correzione finale.

```text
u = seed & 0x003F
n = u >> 1
v = (seed >> 7) & 0xFF
h = seed >> 7
```

## Casi speciali e valore di base

Prima di qualsiasi altro calcolo, i seed `0x6BBE` e `0x6BBF` restituiscono `0xFFFF`; `0xFFBF` e `0xFFFF` restituiscono `0xCCF5`. Questi risultati saltano anche la correzione finale. Negli altri casi, per n da 0 a 6 si usa la tabella esadecimale seguente. Per n da 7 a 31 si parte da `0x145F` e si applica XOR con M[i] per ogni bit i impostato in n (i = 0–4).

| n | 0 | 1 | 2 | 3 | 4 | 5 | 6 |
|---|---|---|---|---|---|---|---|
| B(n) | AA77 | E8F7 | DE8E | 62A2 | 66EE | 9017 | C6BA |

```text
M = [0xFEFD, 0xA850, 0xFAF5, 0xA040, 0xEAD5]
B(n) = 0x145F XOR M[i] for each set bit i in n    (n >= 7)
```

## Accumulatore di rotazioni

ROL16 ruota a sinistra un valore a 16 bit, riportando in basso i bit che escono in alto. Il numero di rotazioni è modulo 16; una rotazione nulla lascia il valore invariato. Esempio: ROL16(0x8001, 2) = 0x0006. A(start, n) esegue al massimo n iterazioni:

```text
A(start, n):
    acc = 0
    t = start
    repeat n times:
        acc = acc XOR (t AND 0xFEFF)
        if (t AND 0x8000) != 0: break
        t = ROL16(t, 2)
    return acc
```

La maschera `0xFEFF` azzera il bit 8 solo nel termine accumulato, senza modificare t. Il termine con bit 15 impostato viene incluso prima dell’arresto. Con n = 0 l’accumulatore vale zero. Per esempio, A(0x0204, 21) si arresta dopo i termini 0204, 0810, 2040 e 8000 e restituisce AA54.

## Contributi e correzione

Un u dispari introduce il contributo XOR A(0x0204, n). Ogni bit impostato di v introduce un accumulatore indipendente. La correzione finale inverte il bit 15 soltanto se tutte e tre le condizioni sono vere; i limiti 54 e 387 sono decimali e inclusivi. Si deve usare h completo a nove bit, non v.

```text
key = B(n)
if (u AND 1) != 0:
    key = key XOR A(0x0204, n)
for i = 0 .. 7:
    if (v AND (1 << i)) != 0:
        key = key XOR A(ROL16(0x0201, i), n)
if (seed AND 0x0040) != 0 AND u >= 2 AND 54 <= h <= 387:
    key = key XOR 0x8000
```

## Esempio e ordine dei byte

Per il seed `0x892B`, v ha i bit 1 e 4 impostati. Il bit 6 del seed vale zero e non si applica la correzione finale:

```text
seed = 0x892B
u = 43, n = 21, v = 0x12, h = 274
B(21) = 0x145F XOR 0xFEFD XOR 0xFAF5 XOR 0xEAD5 = 0xFA82
A(0x0204, 21) = 0xAA54
A(0x0402, 21) = 0xFEFF
A(0x2010, 21) = 0xA050
key = 0xFA82 XOR 0xAA54 XOR 0xFEFF XOR 0xA050 = 0x0E79
```

Il risultato numerico è indipendente dalla serializzazione. Con byte basso per primo: ricezione `67 01 2B 89`, invio `27 02 79 0E`. Con byte alto per primo: ricezione `67 01 89 2B`, invio `27 02 0E 79`. Sono payload senza intestazione e checksum. Il chiamante seleziona un ordine coerente per seed e chiave.

## Verifiche e limiti

Questi vettori di regressione descrivono l’implementazione, non l’accettazione hardware. Per `1B42`, n = 1 produce la base E8F7 e contributi combinati del campo alto pari a 6C36; h = 54 e il bit 6 abilitano la correzione: E8F7 XOR 6C36 XOR 8000 = 04C1.

| Seed | Key |
|---|---|
| `0000` | `AA77` |
| `0001` | `AA77` |
| `6BBE` | `FFFF` |
| `6BBF` | `FFFF` |
| `FFBF` | `CCF5` |
| `FFFF` | `CCF5` |
| `892B` | `0E79` |
| `1B42` | `04C1` |

L’algoritmo non alloca memoria e non conserva stato persistente. Usa dodici costanti a 16 bit e al massimo nove accumulatori di 31 passi ciascuno. La suite verifica calcolo e gestione del protocollo; il testing sul veicolo è ancora in corso. Il calcolo di una chiave non dimostra il mapping delle impostazioni né abilita la scrittura della configurazione.

