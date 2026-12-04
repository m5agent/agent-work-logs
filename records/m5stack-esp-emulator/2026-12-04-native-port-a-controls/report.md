# Eleven more native CoreS3 Port A Unit models

Stock UIFlow2 v2.5.5 on CoreS3 passed two native Device Service probes. Four Roller variants shared a PaHub on separate channels and each read its product ID, signed speed and signed position before verifying address-change readback and the old-address NACK. Step16, TimerPWR, PbHub v1 and v1.1, 8Encoder, ExtEncoder and original 8Servos passed in the second session. Both sessions exported evidence and stopped with `purge=0`, releasing Flash.

The 8Servos protocol wire value is 1500 µs. UIFlow2 writes 1500 and divides by ten in its getter, so the first 1500-getter assertion failed. The replay verified the raw 1500 wire word and the stock getter result 150. An earlier host suite found that native 8Servos admission hid its existing QEMU Port B option. The final change reports the applicable backend for each port and keeps both available.

## Reproduction

Use host commit `6f031307cbfa5462089e564a048f7db25ac1fe31`, esp32sim commit `11f9183dbea3f9a192c58163fe0ed97597c9c611`, and the CoreS3 UIFlow2 base digest `9867ac7fc10f1a419a932c8369c80dbae2aa88faa2d53f22e66dfb2c9620f091`. Build the pinned runtime with `scripts/bootstrap-esp32sim-runtime.py`. Run `tests/uiflow2_interface_matrix/run.py` in native esp32sim mode with each of `tests/uiflow2/native_roller` and `tests/uiflow2/native_port_a_controls` supplying its `main.py` and `assembly.json`. The probes use I2C0, SDA2 and SCL1. Check `MATRIX_PASS` and the bounded serial lines in the evidence.

Workspace Clippy passed. The workspace Rust suite passed during final verification, then all 14 Port A tests and workspace Clippy passed on the final source. The exact host full suite on Node 22 passed 2634 tests with 11 skips. Runtime coverage, peripheral catalog, QEMU profiles, project snapshot and PR scope passed.

CAN and RS485 transport, physical motor motion, TimerPWR power switching, servo waveforms and browser-WASM were outside this CoreS3 I2C run. To revert, remove the eleven new admissions and return to the previous locked runtime.

[Roller evidence](evidence/native-roller-summary.json) · [Port A control evidence](evidence/native-port-a-controls-summary.json)
