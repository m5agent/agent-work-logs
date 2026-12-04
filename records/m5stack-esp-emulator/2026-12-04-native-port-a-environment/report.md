# Twelve more native CoreS3 Port A environment and control Units

Two isolated native CoreS3 Device Service sessions ran stock UIFlow2 v2.5.5 over I2C0 on SDA2 and SCL1. BPS and ENV I through IV verified fixed-temperature and pressure calibration, with humidity on the ENV models. The mixed case verified original ADC and ADC v1.1 voltage, DAC2 programming, ultrasonic distance, SGP30 raw measurements, RFID detection and block round trip, and PAJ7620 identity and direction flags.

The ENV I sensor uses the hardware sign bit in the fractional temperature byte. The released DHT12 driver checks the integer byte, so the ENV I case uses a positive fixture. ENV II checks negative temperature. The original RFID catalogue's UID and block inputs are read-only. The probe starts with their defaults and writes a block through the stock guest driver. DAC2 outputs are validated as register words.

## Reproduction

Use host commit `23dd9eb0b07e5813f740ca26b76819eda4d85040`, esp32sim commit `433037d8eb9830f99da5b1b5191d354ddcac828b`, and the CoreS3 UIFlow2 base digest `9867ac7fc10f1a419a932c8369c80dbae2aa88faa2d53f22e66dfb2c9620f091`. Build the pinned runtime with `scripts/bootstrap-esp32sim-runtime.py`. Use `tests/uiflow2_interface_matrix/run.py` in native esp32sim mode with each of `tests/uiflow2/native_port_a_environment` and `tests/uiflow2/native_port_a_mixed`, supplying its `main.py` and `assembly.json`. Check `MATRIX_PASS` and the bounded readbacks. Both sessions exported evidence and stopped with `purge=0`, releasing Flash.

Workspace Clippy and Rust tests passed. The full Node 22 host suite passed 2634 tests with 11 skips after updating its simulated planned-profile fixture to clear native admission. The four validators and PR scope passed.

Gas chemistry, RF, actual distance, gestures, voltage and environmental calibrations are outside the virtual-device check.

[Environment evidence](evidence/native-port-a-environment-summary.json) · [Mixed evidence](evidence/native-port-a-mixed-summary.json)
