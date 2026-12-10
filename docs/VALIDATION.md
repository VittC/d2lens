# Software validation

Validated on 2026-12-10:

- ESP32 release build: successful with Espressif32 8.0.0 / Arduino-ESP32 3.3.12.
- RAM: 65,344 / 327,680 bytes (19.9%). Application flash: 1,226,229 / 1,966,080 bytes (62.4%).
- Host regression suite: diagnostic authorization, SecurityAccess, single-shot actions, bounded shutdown, cancellation and module changes passed with address/undefined-behaviour sanitizers.
- Serial localization tests: all five language selections passed.
- Full-DOM browser tests: English, Italian, French, German and Spanish passed, including formatted messages, faults, the fault lamp, translated dials, confirmations, raw-frame preservation, injection escaping and exported results.
- Catalog validation: 1022 message keys in each language, matching format placeholders; deterministic generated assets checked.
- Public-source audit: no private reference directories; local build and test dependencies are excluded by `.gitignore`.
- BCU documentation vectors: `892B → 0E79` and `1B42 → 04C1` checked against the implementation.
- Configuration catalog: semantic IDs are unique, labels and groups are translated in all five languages, and IDs are preserved in both canonical and localized exports.
- Scope check: private project source, tools, tests and documentation are unchanged.
