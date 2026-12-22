# m5stack/M5Unified PR #478 metadata (captured 2026-12-22 UTC)

- Title: M5CoreMatrix: add M5GO Bottom Port B/C pins to _pin_table_port_bc
- URL: https://github.com/m5stack/M5Unified/pull/478
- Author: ainyan03
- State: OPEN
- Created: 2026-12-22T06:37:40Z
- Base: develop @ f4a00e465f6e5f8db8609721159107ef08c2a68b
- Head: f15d3670b88351117c3f9149c1a26d812e7321eb
- Comments: 0; Reviews: 0; Review comments: 0
- Files: src/M5Unified.inl (+1/-0)
- Language: English

## Body

Fixes #476

## Summary
- Add `board_t::board_M5CoreMatrix` (`GPIO_NUM_4`, `GPIO_NUM_6`, `GPIO_NUM_7`, `GPIO_NUM_8`) to `_pin_table_port_bc` under `CONFIG_IDF_TARGET_ESP32C61`, matching M-Bus pins 4 / 10 / 15 / 16 (same M5GO Bottom mapping as M5Stack Core's G36 / G26 / G16 / G17).
- Enables `M5.getPin(port_b_in / port_b_out / port_c_rxd / port_c_txd)` on CoreMatrix with M5GO Bottom attached.

## Verification
- Cross-checked against `_pin_table_mbus` (`pin4=G4`, `pin10=G6`, `pin15=G7`, `pin16=G8`) and the CoreMatrix board specification; hardware operation on CoreMatrix + M5GO Bottom was verified by the reporter in #476.
- Local build matrix (including ESP-IDF 5.5 ESP32-C61) and fork CI (Arduino Build, ESP-IDF Build, SourceCheck) all passed with 0 new warnings.
