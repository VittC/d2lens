# Algoritmo seed-to-key BCU

[English](BCU_SEED_KEY.md) · [Italiano](BCU_SEED_KEY.it.md) · [Français](BCU_SEED_KEY.fr.md) · [Deutsch](BCU_SEED_KEY.de.md) · [Español](BCU_SEED_KEY.es.md)

**Identificación: Vittorio Colao. Estado: actualmente en fase de pruebas.** D2Lens incluye un algoritmo determinista que calcula una clave de 16 bits a partir de un seed BCU de 16 bits para SecurityAccess, servicio `0x27`. Este documento describe el cálculo implementado; no afirma una validación para todas las variantes BCU.

## Protocolo e implementación

El cálculo está en [src/bcu_keygen.h](../src/bcu_keygen.h) y la validación de sesión en [src/bcu_protocol.h](../src/bcu_protocol.h). Se solicita `27 01`, se acepta exactamente `67 01` seguido de dos bytes seed, se calcula la clave numérica y se envía `27 02` seguido de dos bytes clave. Solo la respuesta exacta `67 02` confirma el acceso. `bcuComputeKey(seed, key)` devuelve true cuando ha calculado un valor, no cuando se concede acceso. Un intercambio rechazado no se repite automáticamente. Las compilaciones normales incluyen el algoritmo; `BCU_DISABLE_LOCAL_KEYGEN` lo desactiva para pruebas.


## Campos y aritmética

Todos los valores son sin signo. El bit 0 es el menos significativo. Seed y clave tienen 16 bits; XOR combina contribuciones sin acarreo. Los rangos son u = 0–63, n = 0–31, v = 0–255 y h = 0–511. El bit 15 queda fuera de v pero dentro de h. El bit 6 interviene en la corrección final.

```text
u = seed & 0x003F
n = u >> 1
v = (seed >> 7) & 0xFF
h = seed >> 7
```

## Casos especiales y valor base

Antes de cualquier otro cálculo, los seeds `0x6BBE` y `0x6BBF` devuelven `0xFFFF`; `0xFFBF` y `0xFFFF` devuelven `0xCCF5`. Estos resultados omiten también la corrección final. En los demás casos, para n de 0 a 6 se usa la tabla hexadecimal siguiente. Para n de 7 a 31 se parte de `0x145F` y se aplica XOR con M[i] por cada bit i activo de n (i = 0–4).

| n | 0 | 1 | 2 | 3 | 4 | 5 | 6 |
|---|---|---|---|---|---|---|---|
| B(n) | AA77 | E8F7 | DE8E | 62A2 | 66EE | 9017 | C6BA |

```text
M = [0xFEFD, 0xA850, 0xFAF5, 0xA040, 0xEAD5]
B(n) = 0x145F XOR M[i] for each set bit i in n    (n >= 7)
```

## Acumulador de rotaciones

ROL16 rota un valor de 16 bits a la izquierda; los bits que salen por arriba vuelven por abajo. El número de posiciones es módulo 16; una rotación nula no cambia nada. Ejemplo: ROL16(0x8001, 2) = 0x0006. A(start, n) realiza como máximo n iteraciones:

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

La máscara `0xFEFF` borra el bit 8 solo en el término acumulado, sin modificar t. El término con bit 15 activo se incluye antes de detenerse. Con n = 0 el acumulador vale cero. Por ejemplo, A(0x0204, 21) se detiene tras los términos 0204, 0810, 2040 y 8000 y produce AA54.

## Contribuciones y corrección

Un u impar aporta mediante XOR A(0x0204, n). Cada bit activo de v aporta un acumulador independiente. La corrección final invierte el bit 15 solo si se cumplen las tres condiciones; 54 y 387 son límites decimales inclusivos. Se usa h completo de nueve bits, no v.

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

## Ejemplo y orden de bytes

Para el seed `0x892B`, v tiene activos los bits 1 y 4. El bit 6 del seed es cero, por lo que no se aplica la corrección final:

```text
seed = 0x892B
u = 43, n = 21, v = 0x12, h = 274
B(21) = 0x145F XOR 0xFEFD XOR 0xFAF5 XOR 0xEAD5 = 0xFA82
A(0x0204, 21) = 0xAA54
A(0x0402, 21) = 0xFEFF
A(0x2010, 21) = 0xA050
key = 0xFA82 XOR 0xAA54 XOR 0xFEFF XOR 0xA050 = 0x0E79
```

El resultado numérico es independiente de la serialización. Byte bajo primero: recepción `67 01 2B 89`, envío `27 02 79 0E`. Byte alto primero: recepción `67 01 89 2B`, envío `27 02 0E 79`. Son cargas útiles sin cabecera ni checksum. El llamante selecciona un orden coherente para seed y clave.

## Comprobaciones y límites

Estos vectores de regresión describen la implementación, no su aceptación por el hardware. Para `1B42`, n = 1 da la base E8F7 y contribuciones combinadas del campo alto de 6C36; h = 54 y el bit 6 activan la corrección: E8F7 XOR 6C36 XOR 8000 = 04C1.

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

El algoritmo no asigna memoria dinámica ni conserva estado persistente. Usa doce constantes de 16 bits y como máximo nueve acumuladores de 31 pasos cada uno. Las pruebas verifican cálculo y protocolo; las pruebas en vehículo siguen en curso. Calcular una clave no demuestra la correspondencia de ajustes ni habilita su escritura.

