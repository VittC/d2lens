# Attribution and data notices

Original D2Lens code is distributed under GNU GPL version 3 only. Copyright D2Lens contributors. The full license is in `LICENSE`.

The BCU seed-to-key algorithm was identified by **Vittorio Colao** and is currently under testing. See [the algorithm documentation](docs/BCU_SEED_KEY.md).

The following acknowledgements from the source project are retained:

- Public protocol descriptions, signal identifiers, offsets, scales and fault descriptions: [Ekaitza_Itzali](https://github.com/EA2EGA/Ekaitza_Itzali) and [discovery2-diag](https://github.com/JamesWrightDavid/discovery2-diag). The source project identifies these as protocol data rather than copied implementation code.
- SLABS protocol observations and known fault mappings: **discovery2-diag contributors**, under **CC BY-SA 4.0**, as recorded by the source project. These data have been integrated into the signal/fault tables and their display labels translated. The data attribution and applicable share-alike terms remain in effect; see `LICENSES/CC-BY-SA-4.0.txt`.
- BCU read-identifier observations: [Ostler — Valeo BCU capabilities](https://github.com/openostler/ostler-pack-lr-d2/blob/main/references/valeo_bcu_capabilities.md).
- The Td5 engine seed-to-key transformation is credited in the existing source to **Paul Jacobson's td5keytool**. This credit is retained in `src/td5_security.cpp`.

PlatformIO, Arduino-ESP32, ESP-IDF and development-test dependencies retain their respective licenses. Their source is not included in this repository. This GPL notice applies to original project code and does not replace third-party notices or data terms.

## Hardware

The hardware project in `hardware/` is copyright 2026 **Vittorio Colao** and retains its original **CERN-OHL-S-2.0** license, separately from the firmware license. See [hardware/LICENSE](hardware/LICENSE) and [hardware/LEGGIMI.md](hardware/LEGGIMI.md). The ESP32-WROOM-32E footprint retains the original **CC-BY-SA-4.0** terms recorded in that directory. The hardware files and their existing notices were copied without modification.
