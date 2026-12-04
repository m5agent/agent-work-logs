# Twelve more native CoreS3 Port A display and I/O Units

Two isolated native CoreS3 Device Service sessions ran stock UIFlow2 v2.5.5 through I2C0 on SDA2 and SCL1. Glass, Glass2, LCD, Mini OLED and OLED initialized and accepted drawing calls. The models reuse the existing M5GFX transport and display controllers, whose Rust tests cover pixel and transaction behavior. The second session verified RGBC, DAC fast mode, DCSSR, DLight, EXTIO, EXTIO2 and 8Servos HAT readbacks.

The MCP4725 driver sends a three-byte shared buffer for the two-byte fast-mode command. The model accepts the trailing byte as the start of another command and discards the incomplete command at STOP. CoreS3 does not freeze the HAT package. The HAT portion used the unchanged `release/2.5.5:m5stack/libs/hat/servo8.py` loaded into the CoreS3 guest.

To replay the GPIO case, supply a probe configuration JSON with the driver source under `servo8_source`. The file SHA-256 is `f44b99541fd8aaac92f232b166f5c2127177944adb589eef931b913ab8c8ebf8`. Use the normal CoreS3 firmware and pass that configuration to the test runner with `--probe-config`. Panel pixel state is covered by the runtime's controller tests. The stock guest probe checks panel dimensions and the original Glass button reads. Physical display optics, relay switching, analog voltages, servo waveforms and browser-WASM are outside this run.

## Reproduction

Use host commit `fd3c6d59f921e196d1c9cc315ddd84aad712767d`, esp32sim commit `a736cd4bbc9ce48a35afea381c67ce99ad203098`, and the CoreS3 UIFlow2 base digest `9867ac7fc10f1a419a932c8369c80dbae2aa88faa2d53f22e66dfb2c9620f091`. Build the pinned runtime with `scripts/bootstrap-esp32sim-runtime.py`. Run `tests/uiflow2_interface_matrix/run.py` in native esp32sim mode with each of `tests/uiflow2/native_port_a_displays` and `tests/uiflow2/native_port_a_gpio`, using its `main.py` and `assembly.json`. Check the bounded readbacks and `MATRIX_PASS`. Both sessions exported evidence and stopped with `purge=0`, releasing Flash.

Workspace Clippy and the complete workspace Rust suite passed. The complete Node 22 host suite passed 2634 tests with 11 skips. Runtime coverage, peripheral catalog, QEMU profiles, project snapshot and PR scope passed.

[First guest case](evidence/native-port-a-displays-summary.json) · [Second guest case](evidence/native-port-a-gpio-summary.json)
