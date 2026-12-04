# Twelve more native CoreS3 Port A motion and instrument Units

Two isolated CoreS3 Device Service sessions ran the stock UIFlow2 v2.5.5 drivers through I2C0 on SDA2 and SCL1. The motion case exercised Mini IMU, Mini IMU Pro, MAX30100 through Heart, MLX90640 through Thermal, and BME688 through ENV Pro. The other case verified the original and v1.1 CardKB key streams, Encoder, Scroll, DDS programming, ACSSR address changes and KMeter ISO v1.1 temperatures.

Mini IMU Pro uses BMM150 trim coefficients that the driver's unsigned trim decoding and Bosch's signed layout both decode identically. The DDS driver's individual selector methods call a method absent from the stock machine.I2C class. The stock combined program and output calls set both register banks, and the case reads back their bytes. ENV Pro burst writes ACK through the read-only status register without changing it. The probe records gas resistance in the stock Unit getter's kΩ.

## Reproduction

Use host commit `b45b7660898eb08f871023d635b9a3fe0e4f8228`, esp32sim commit `9c4f672512025a8c4025658ed5280c1f40f5db28`, and the CoreS3 UIFlow2 base digest `9867ac7fc10f1a419a932c8369c80dbae2aa88faa2d53f22e66dfb2c9620f091`. Build the pinned runtime with `scripts/bootstrap-esp32sim-runtime.py`. Use `tests/uiflow2_interface_matrix/run.py` in native esp32sim mode with each of `tests/uiflow2/native_port_a_motion` and `tests/uiflow2/native_port_a_instruments`, supplying its `main.py` and `assembly.json`. Check `MATRIX_PASS` and the bounded readbacks. Both sessions exported evidence and stopped with `purge=0`, releasing Flash.

The workspace Rust suite passed before the ENV Pro status-byte ACK change. Workspace Clippy and the Port A Rust tests passed on the final commit. The full Node 22 host suite passed 2634 tests with 11 skips. The four validators and PR scope passed.

These probes cover sensor register behavior and mechanical or optical sample fixtures. They do not measure real optical, physiological, waveform or relay output. The Heart probe invokes the frozen C-driver update once through the guest.

[Motion evidence](evidence/native-port-a-motion-summary.json) · [Instrument evidence](evidence/native-port-a-instruments-summary.json)
