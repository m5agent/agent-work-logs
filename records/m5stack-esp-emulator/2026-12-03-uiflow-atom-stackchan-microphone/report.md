# Atom and StackChan virtual-device validation

The host admits a mono 16 kHz WAV artifact for native microphone loading. The runtime feeds the existing board I²S input. The WAV stimulus was a 500 Hz sine wave, and the guest measured frequency from positive-going crossings in a 3,200-sample recording. Atom Echo and AtomU measured 500.32 Hz. Atom EchoS3R and StackChan measured 500.16 Hz. Each session exported an evidence ZIP before stop.

On AtomS3U, a 20 kHz PWM channel returned register readback from the previous duty setting immediately after some writes. After 300 ms, the getter returned 0, 32768, and 65535 for those requested duties.

In the original StackChan sweep order, the constructor drives servo power off, so angle reads and writes attempted before enable had no replies. On the fresh exact-probe replay, both power calls returned and the program reached its completion marker. A second probe explicitly powered the bus, enabled torque, moved both servos, and read back 20 degrees per axis. A second full sweep with the original 28-second program timeout reproduced the initial running state after 44.79 seconds of host time. Continuing to read the same guest serial stream captured the power-on return and completion marker. This reproduces the sweep's incomplete observation window. There was no stuck guest to capture a blocked PC or stack from.

The C++ UIFlow2 bindings return None for port voltage and current on ESP32-S3 without consulting a bus. A separate prior guest run reproduced a panic in the corrupt-PNG path. Firmware fixes are outside these simulator PRs.

Build reproduction uses `cargo build --locked --release -p esp32sim --bin esp32sim` with the host service patch applied. Program execution uses fresh `uiflow-live` ESP32Sim sessions with the base firmware identities recorded in run.json. The evidence summary contains selected guest serial lines. The ZIP hashes identify the full exported bundles. See [runtime PR](https://github.com/m5agent/esp32sim/pull/19) and [host PR](https://github.com/m5agent/m5stack-esp-emulator/pull/392).
