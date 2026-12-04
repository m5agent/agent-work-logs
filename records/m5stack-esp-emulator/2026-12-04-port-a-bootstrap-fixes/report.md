# Pin the native bootstrap and fix CoreS3 ByteSwitch address changes

The default bootstrap fetched a feature branch and compared its tip to a pinned commit. It now fetches the commit directly and verifies the checkout before compilation. The locked commit is reachable from esp32sim `m5/main`, so bootstrap no longer depends on the merged feature branch. The lock preserves its runtime commit and asset hashes.

The CoreS3 ByteSwitch preset now uses the writable address register for I2C routing and controller collision checks. Firmware can move the fixture to a free valid address. Legacy NCIR and Unit ID tests check SMBus PEC, ATECC command CRC and little-endian word order.

## Virtual-device validation

CoreS3 ran stock UIFlow2 v2.5.5 from base firmware SHA-256 `9867ac7fc10f1a419a932c8369c80dbae2aa88faa2d53f22e66dfb2c9620f091`. Each replay ran in a dedicated native Device Service, collected its serial output and evidence ZIP, and stopped with `purge=0` and released Flash.

- Host commit `e3ad5090c2100b6e6526872fe40aad7693e73f3b` built the default pinned runtime using `python3 scripts/bootstrap-esp32sim-runtime.py --rom-dir DIR --output-dir DIR`. Run `tests/uiflow2/native_legacy/main.py` on Port A with both Joysticks behind PaHub channels 0 and 1, NCIR directly at 0x5A, and Unit ID directly at 0x35. The probe read both joystick fixtures, both object and ambient temperatures, and the Unit ID revision and deterministic sample.
- Runtime commit `fde1924c6f2c22ef8c4692025f94ec789e42ad39` ran the `m5stack-cores3+byteswitch` board preset through the same CoreS3 I2C controller used by the browser model. The stock ByteSwitch driver moved 0x46 to 0x56 and read its state at the new address. A raw read at 0x46 returned a NACK. Browser-WASM execution and physical hardware were NOT RUN.

## Checks

- `cargo clippy --workspace --all-targets -- -D warnings` and `cargo test --workspace` passed.
- `PYTHONPATH=platform/tools python3 -m unittest discover -s platform/tests -p 'test_*.py'` passed 2,634 tests with 11 skips using Node 22 and an environment with the test dependencies. An initial run with the default local Python failed because the test dependencies were missing.
- Runtime coverage, peripheral catalog, QEMU profiles, project snapshot and host PR scope validators passed.

To revert, restore the previous board-preset register behavior and bootstrap fetch policy without deleting the branch required by that policy.

[Curated evidence](evidence/runtime-summary.json)
