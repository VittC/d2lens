# Algorithme seed-to-key BCU

[English](BCU_SEED_KEY.md) · [Italiano](BCU_SEED_KEY.it.md) · [Français](BCU_SEED_KEY.fr.md) · [Deutsch](BCU_SEED_KEY.de.md) · [Español](BCU_SEED_KEY.es.md)

**Identification : Vittorio Colao. État : en cours de test.** D2Lens inclut un algorithme déterministe qui calcule une clé de 16 bits à partir du seed BCU de 16 bits pour SecurityAccess, service `0x27`. Ce document décrit le calcul implémenté, sans revendiquer une validation sur toutes les variantes BCU.

## Protocole et implémentation

Le calcul est dans [src/bcu_keygen.h](../src/bcu_keygen.h), la validation de session dans [src/bcu_protocol.h](../src/bcu_protocol.h). Demander `27 01`, accepter exactement `67 01` suivi de deux octets seed, calculer la clé numérique, puis envoyer `27 02` suivi de deux octets clé. Seule la réponse exacte `67 02` confirme l’accès. `bcuComputeKey(seed, key)` renvoie true lorsque le calcul aboutit, pas lorsque l’accès est accordé. Un échange refusé n’est pas répété automatiquement. Les compilations normales incluent l’algorithme ; `BCU_DISABLE_LOCAL_KEYGEN` le désactive pour les tests.


## Champs et arithmétique

Toutes les valeurs sont non signées. Le bit 0 est le moins significatif. Seed et clé font 16 bits ; XOR combine les contributions sans retenue. Les plages sont u = 0–63, n = 0–31, v = 0–255 et h = 0–511. Le bit 15 est exclu de v mais inclus dans h. Le bit 6 sert à la correction finale.

```text
u = seed & 0x003F
n = u >> 1
v = (seed >> 7) & 0xFF
h = seed >> 7
```

## Cas particuliers et valeur de base

Avant tout autre calcul, les seeds `0x6BBE` et `0x6BBF` renvoient `0xFFFF` ; `0xFFBF` et `0xFFFF` renvoient `0xCCF5`. Ces résultats ignorent aussi la correction finale. Sinon, pour n de 0 à 6, utiliser la table hexadécimale suivante. Pour n de 7 à 31, partir de `0x145F` et appliquer XOR avec M[i] pour chaque bit i actif de n (i = 0–4).

| n | 0 | 1 | 2 | 3 | 4 | 5 | 6 |
|---|---|---|---|---|---|---|---|
| B(n) | AA77 | E8F7 | DE8E | 62A2 | 66EE | 9017 | C6BA |

```text
M = [0xFEFD, 0xA850, 0xFAF5, 0xA040, 0xEAD5]
B(n) = 0x145F XOR M[i] for each set bit i in n    (n >= 7)
```

## Accumulateur de rotations

ROL16 effectue une rotation à gauche sur 16 bits : les bits sortant en haut reviennent en bas. Le nombre de positions est modulo 16 ; une rotation nulle ne change rien. Exemple : ROL16(0x8001, 2) = 0x0006. A(start, n) réalise au plus n itérations :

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

Le masque `0xFEFF` efface le bit 8 uniquement dans le terme accumulé, sans modifier t. Le terme dont le bit 15 est actif est inclus avant l’arrêt. Pour n = 0, le résultat est zéro. Ainsi A(0x0204, 21) s’arrête après les termes 0204, 0810, 2040 et 8000 et donne AA54.

## Contributions et correction

Si u est impair, ajouter par XOR A(0x0204, n). Chaque bit actif de v apporte un accumulateur indépendant. La correction finale inverse le bit 15 uniquement si les trois conditions sont remplies ; 54 et 387 sont des bornes décimales inclusives. Utiliser h sur neuf bits, pas v.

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

## Exemple et ordre des octets

Pour le seed `0x892B`, les bits 1 et 4 de v sont actifs. Le bit 6 du seed vaut zéro, donc aucune correction finale :

```text
seed = 0x892B
u = 43, n = 21, v = 0x12, h = 274
B(21) = 0x145F XOR 0xFEFD XOR 0xFAF5 XOR 0xEAD5 = 0xFA82
A(0x0204, 21) = 0xAA54
A(0x0402, 21) = 0xFEFF
A(0x2010, 21) = 0xA050
key = 0xFA82 XOR 0xAA54 XOR 0xFEFF XOR 0xA050 = 0x0E79
```

Le résultat numérique est indépendant de la sérialisation. Octet faible en premier : réception `67 01 2B 89`, émission `27 02 79 0E`. Octet fort en premier : réception `67 01 89 2B`, émission `27 02 0E 79`. Ces charges utiles excluent en-tête et somme de contrôle. L’appelant choisit un ordre cohérent pour le seed et la clé.

## Vérifications et limites

Ces vecteurs de régression décrivent le calcul, pas son acceptation matérielle. Pour `1B42`, n = 1 donne la base E8F7 et des contributions combinées du champ haut de 6C36 ; h = 54 et le bit 6 activent la correction : E8F7 XOR 6C36 XOR 8000 = 04C1.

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

L’algorithme n’alloue aucune mémoire et ne conserve aucun état persistant. Il utilise douze constantes de 16 bits et au plus neuf accumulateurs de 31 étapes chacun. Les tests vérifient le calcul et le protocole ; les essais sur véhicule restent en cours. Une clé calculée ne démontre pas la correspondance des réglages et n’active pas leur écriture.

