# BCU-Seed-to-Key-Algorithmus

[English](BCU_SEED_KEY.md) · [Italiano](BCU_SEED_KEY.it.md) · [Français](BCU_SEED_KEY.fr.md) · [Deutsch](BCU_SEED_KEY.de.md) · [Español](BCU_SEED_KEY.es.md)

**Identifizierung: Vittorio Colao. Status: derzeit in der Testphase.** D2Lens enthält einen deterministischen Algorithmus, der für SecurityAccess (Dienst `0x27`) aus einem 16-Bit-BCU-Seed einen 16-Bit-Schlüssel berechnet. Dieses Dokument beschreibt die Implementierung; eine Validierung für alle BCU-Varianten wird nicht behauptet.

## Protokoll und Implementierung

Die Berechnung steht in [src/bcu_keygen.h](../src/bcu_keygen.h), die Sitzungsprüfung in [src/bcu_protocol.h](../src/bcu_protocol.h). `27 01` anfordern, genau `67 01` mit zwei Seed-Bytes akzeptieren, den numerischen Schlüssel berechnen und `27 02` mit zwei Schlüsselbytes senden. Nur die exakte Antwort `67 02` bestätigt den Zugang. `bcuComputeKey(seed, key)` liefert true für eine abgeschlossene Berechnung, nicht für gewährten Zugang. Ein abgelehnter Austausch wird nicht automatisch wiederholt. Normale Builds enthalten den Algorithmus; `BCU_DISABLE_LOCAL_KEYGEN` deaktiviert ihn für Tests.


## Bitfelder und Arithmetik

Alle Werte sind vorzeichenlos. Bit 0 ist das niederwertigste Bit. Seed und Schlüssel haben 16 Bit; XOR kombiniert Beiträge ohne Übertrag. Die Wertebereiche sind u = 0–63, n = 0–31, v = 0–255 und h = 0–511. Bit 15 ist nicht in v, jedoch in h enthalten. Bit 6 wird für die abschließende Korrektur verwendet.

```text
u = seed & 0x003F
n = u >> 1
v = (seed >> 7) & 0xFF
h = seed >> 7
```

## Sonderfälle und Basiswert

Vor allen weiteren Schritten liefern die Seeds `0x6BBE` und `0x6BBF` den Wert `0xFFFF`; `0xFFBF` und `0xFFFF` liefern `0xCCF5`. Diese Rückgaben umgehen auch die Korrektur. Sonst gilt für n von 0 bis 6 die folgende Hexadezimaltabelle. Für n von 7 bis 31 beginnt die Berechnung mit `0x145F` und verknüpft für jedes gesetzte Bit i von n (i = 0–4) die Maske M[i] per XOR.

| n | 0 | 1 | 2 | 3 | 4 | 5 | 6 |
|---|---|---|---|---|---|---|---|
| B(n) | AA77 | E8F7 | DE8E | 62A2 | 66EE | 9017 | C6BA |

```text
M = [0xFEFD, 0xA850, 0xFAF5, 0xA040, 0xEAD5]
B(n) = 0x145F XOR M[i] for each set bit i in n    (n >= 7)
```

## Rotationsakkumulator

ROL16 rotiert einen 16-Bit-Wert nach links; oben austretende Bits erscheinen unten wieder. Die Stellenzahl gilt modulo 16; eine Rotation um null verändert nichts. Beispiel: ROL16(0x8001, 2) = 0x0006. A(start, n) führt höchstens n Schritte aus:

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

Die Maske `0xFEFF` löscht Bit 8 nur im akkumulierten Term, nicht in t. Der Term mit gesetztem Bit 15 wird vor dem Abbruch aufgenommen. Bei n = 0 ist das Ergebnis null. A(0x0204, 21) endet beispielsweise nach den Termen 0204, 0810, 2040 und 8000 mit AA54.

## Beiträge und Korrektur

Bei ungeradem u wird A(0x0204, n) per XOR einbezogen. Jedes gesetzte Bit von v liefert einen unabhängigen Akkumulator. Die letzte Korrektur invertiert Bit 15 nur, wenn alle drei Bedingungen gelten; die Dezimalgrenzen 54 und 387 sind eingeschlossen. Dabei das vollständige neun Bit breite h verwenden, nicht v.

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

## Beispiel und Byte-Reihenfolge

Beim Seed `0x892B` sind die Bits 1 und 4 von v gesetzt. Bit 6 des Seeds ist null; die letzte Korrektur entfällt:

```text
seed = 0x892B
u = 43, n = 21, v = 0x12, h = 274
B(21) = 0x145F XOR 0xFEFD XOR 0xFAF5 XOR 0xEAD5 = 0xFA82
A(0x0204, 21) = 0xAA54
A(0x0402, 21) = 0xFEFF
A(0x2010, 21) = 0xA050
key = 0xFA82 XOR 0xAA54 XOR 0xFEFF XOR 0xA050 = 0x0E79
```

Das numerische Ergebnis ist unabhängig von der Serialisierung. Niederwertiges Byte zuerst: Empfang `67 01 2B 89`, Senden `27 02 79 0E`. Höherwertiges Byte zuerst: Empfang `67 01 89 2B`, Senden `27 02 0E 79`. Diese Nutzdaten enthalten weder Rahmen noch Prüfsumme. Der Aufrufer wählt dieselbe Byte-Reihenfolge für Seed und Schlüssel.

## Prüfungen und Grenzen

Diese Regressionsvektoren beschreiben die Implementierung, nicht die Hardware-Akzeptanz. Bei `1B42` ergibt n = 1 den Basiswert E8F7 und kombinierte Beiträge von 6C36 aus dem oberen Feld; h = 54 und Bit 6 aktivieren die Korrektur: E8F7 XOR 6C36 XOR 8000 = 04C1.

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

Der Algorithmus reserviert keinen dynamischen Speicher und hält keinen dauerhaften Zustand. Er verwendet zwölf 16-Bit-Konstanten und höchstens neun Akkumulatoren mit jeweils höchstens 31 Schritten. Die Tests prüfen Berechnung und Protokoll; Fahrzeugtests laufen noch. Ein berechneter Schlüssel bestätigt keine Einstellungszuordnung und aktiviert keine Konfigurationsschreibzugriffe.

