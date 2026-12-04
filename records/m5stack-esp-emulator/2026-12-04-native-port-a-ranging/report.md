# Final eight native CoreS3 Port A range, air and tag Units

Two isolated native CoreS3 Device Service sessions ran stock UIFlow2 v2.5.5 through I2C0 on SDA2 and SCL1. ToF and Mini ToF 90 returned 734 and 1250 mm. ToF4M returned 2800 mm and changed from 0x29 to 0x2a. The other session verified CO2, CO2L, TMOS PIR, RFID2 and NFC. The RFID2 fixture selected a synthetic seven-byte tag through two ISO14443-A UID cascade levels. NFC initialized and reported an empty RF field through the stock driver.

The SCD4x driver combines the high temperature byte with the low CO2 byte. The virtual sensor provides the temperature word in the correct wire order. The case checks both values. TMOS verifies signed centidegree register words and the stock presence, motion and shock decoding.

This closes the 67-model implemented-host inventory. The supported stack has 90 Unit models including the 23 already shipped. Encoder Motor Driver (0x2f), Encoder4 Motor Driver (0x24), DigiClock (0x30) and original KMeter (0x66) have release drivers and still need host models. Mini BPS v1.1 is planned. Its published 0x56 and the stock QMP6988 driver's 0x70 address remain unresolved. RF distance, optical conditions, atmospheric chemistry, physical TMOS sensitivity and browser-WASM were outside the run.

## Reproduction

Use host commit `a0f4d375829affccf877ae710623c2ad10405c36`, esp32sim commit `f9c58ecf331a4476da62e8c65bf5f95a360e3d01`, and the CoreS3 UIFlow2 base digest `9867ac7fc10f1a419a932c8369c80dbae2aa88faa2d53f22e66dfb2c9620f091`. Build the pinned runtime with `scripts/bootstrap-esp32sim-runtime.py`. Run `tests/uiflow2_interface_matrix/run.py` in native esp32sim mode with each of `tests/uiflow2/native_port_a_ranging` and `tests/uiflow2/native_port_a_air_tags`, using its `main.py` and `assembly.json`. Check the bounded readbacks and `MATRIX_PASS`. Both sessions exported evidence and stopped with `purge=0`, releasing Flash.

The complete workspace Rust suite passed. Workspace Clippy and focused Port A tests passed on the final head after two parser-only tests were added. The complete Node 22 host suite passed 2634 tests with 11 skips. Runtime coverage, peripheral catalog, QEMU profiles, project snapshot and PR scope passed.

[First guest case](evidence/native-port-a-ranging-summary.json) · [Second guest case](evidence/native-port-a-air-tags-summary.json)

## Phase 5 priority

The [driver counts](evidence/phase5-unit-counts-summary.tsv) count non-invoked `unit` rows across all 40 Phase 5 board results. The [67-model ranking](evidence/phase5-port-a-priority-summary.tsv) maps those counts to the implemented-host inventory. Shared drivers use the same count. Aliases use the largest matched count. Some IDs have no exact alias match in the sweep, and have a zero priority value.
