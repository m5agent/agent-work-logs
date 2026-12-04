# Twelve more native CoreS3 Port A sensor and actuator Units

Stock UIFlow2 v2.5.5 on CoreS3 reached twelve Unit models via the native I2C controller. The sensor probe verified RTC timing, signed meter samples, ADXL345 axes, current-loop calibration, MQ input and QRCode status and address change. The actuator probe verified both HBridge address variants and signed weight/ADC values with tare for three scale Units. Both sessions exported evidence and stopped with `purge=0`.

The first meter run exposed an ACK from an RTC on an inactive PaHub channel. The runtime now applies channel selection before calling an addressed peripheral, including devices with an internal address phase. A Rust test covers the original 0x51 conflict. The accel probe checks the stock driver's m/s² value using its 0.004 g/LSB scale. The MQ wire signal is active-low and the driver interprets 1 as ready. The probe checks raw 0 and the corresponding driver return of False.

## Reproduction

Use host commit `e0a9b24a436214b6b4c2466b6e900d56041f9989`, esp32sim commit `45305a785003bbe425ce43ba25da92a8335fe54e`, and the CoreS3 UIFlow2 base digest `9867ac7fc10f1a419a932c8369c80dbae2aa88faa2d53f22e66dfb2c9620f091`. Build the pinned runtime with `scripts/bootstrap-esp32sim-runtime.py`. Use `tests/uiflow2_interface_matrix/run.py` in native esp32sim mode with each of `tests/uiflow2/native_port_a_sensors` and `tests/uiflow2/native_port_a_actuators` supplying its `main.py` and `assembly.json`. The probes use I2C0, SDA2 and SCL1. Check the bounded readbacks and `MATRIX_PASS` in the evidence.

Workspace Rust tests, workspace Clippy, the full Node 22 host suite, all four validators and PR scope passed. An earlier host suite hit a 30-second compile timeout in the CoreS3 panel DMA test while host load controls paused the run. The exact suite was repeated.

The results cover the I2C controller and driver-visible registers. Electrical current and voltage, motor motion, force calibration, optical decoding and browser-WASM are outside this run.

[Sensor evidence](evidence/native-port-a-sensors-summary.json) · [Actuator evidence](evidence/native-port-a-actuators-summary.json)
