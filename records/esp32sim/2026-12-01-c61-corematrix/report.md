# CoreMatrix C158 on esp32sim

## Implementation

The C61 bus uses the chip's 160 MHz RISC-V configuration, reset and clock controls, CLIC matrix, register-backed HP I²C, Flash/cache MMU and Quad PSRAM aperture. The rev100 ELF from Espressif's May 2026 release loads the stock image through its original boot path. ESP-IDF v5.5.5 supplied the register definitions. The public C61 QEMU implementation was a behavioral reference. [ROM release](https://github.com/espressif/esp-rom-elfs/releases/tag/20260528) · [ESP-IDF register definitions](https://github.com/espressif/esp-idf/tree/b774170ff46c393eeb5e495ea37936038d3f4f4f/components/soc/esp32c61) · [QEMU reference](https://github.com/espressif/qemu/tree/8fd40d7f)

CoreMatrix attaches M5PM1, M5IOE1, BMI270 and TM1680 to SDA GPIO0 and SCL GPIO1. The matrix comes into view when firmware drives M5IOE1 IO4. A/B/C drive the active-low PM1 inputs, and the simulator exports the matrix as a 16×16 RGB565 frame. The model also wires power-key events, BMI270 data, the SPI card slot and a digital PWM buzzer. [Board wiring](https://docs.m5stack.com/en/core/CoreMatrix)

Earlier executions stalled before the application when reset and interrupt state differed from C61. The ROM adds 16 before writing an external interrupt ID to the matrix, and the CPU yield uses INTPRI software interrupt source 19. A separate application boot reached REPL with an empty matrix. Correcting the IO_MUX offset for GPIO0 restored software I²C and enabled the matrix rail. The HP I²C probe initially left IOE1 IO4 in high impedance. Explicitly enabling its output drive allowed the same device to ACK and accept pixel writes. An earlier candidate accepted PM1 timer writes while keeping the SoC active. Connecting the PM1 state to the C61 scheduler added the off interval and normal POWERON restart. Advancing the BMI270 clock from the same virtual cycle allowed the programmed 20 ms motion delay to elapse while the SoC was off.

## Virtual-device results

| Case | Result | Observation |
| --- | --- | --- |
| Official v2.5.4 ROM boot | PASS | UIFlow2 version, Wi-Fi initialization, no-SSID stock message and MicroPython prompt |
| Stock cross | PASS | 36 lit pixels. Native service and both Chromium engines reproduced the pattern |
| Stock USB Serial/JTAG | PASS | 216 bytes returned exactly, and the next program completed |
| Stock matrix draw | PASS | 12 lit pixels at the expected rectangle coordinates |
| UIFlow2 quickstart | PASS | Recreated the documented 38-pixel “Hi” layout through USB REPL. Both Chromium runtimes produced identical RGB565 bytes |
| A/B/C and overlapping controls | PASS | Nine states including independent releases and A+C, with identical Chromium RGB565 hashes |
| Device Service default | PASS | An omitted runtime selected esp32sim, retained a same-session frame and state, exported evidence and released the worker lease and Flash |
| Chromium default and teardown | PASS | A local CoreMatrix deep link chose esp32sim. DevTools observed its Worker disappear after Stop |
| HP I²C | PASS | Off-rail NACK, PM1 ID `2050`, IOE1 ID `c158`, nine input states and latched falling IRQ bits |
| Quad PSRAM | PASS | 8 MiB detected by the standalone ESP-IDF guest. It wrote and reread 7 MiB |
| BMI270 injected motion | PASS | Stock MicroPython read back an injected acceleration vector and quantized gyroscope vector |
| Arduino display | PASS | Original source produced the 16×16 border, moving square and `OK` frame on native esp32sim |
| Arduino battery | PASS | Original source reported battery and VBUS readings and toggled the charge setting from 180 to 650 mA and back |
| Arduino microSD | PASS | The original sketch detected the seated card through M5IOE1 and read back `Hello CoreMatrix` through the emulated SPI controller |
| Arduino buzzer | PASS | The original sketch produced the nine ordered tones from 880 Hz to 2,731 Hz in 24 kHz virtual PCM |
| PM1 power timer and key | PASS | Original Arduino sketch shut down and blacked out the matrix. A three-second PM1 timer or a power-key input restarted ROM boot and restored the frame |
| Power-key register | PASS | Stock MicroPython read `00` idle, `81` latched and down, `01` still down after clearing the latch, then `00` after release |
| BMI270 INT1 and wake | PASS | Stock UIFlow2 observed BMI270 status `40`, PM1 input bit 4 and latch `10`. After PM1 shutdown the injected motion produced POWERON reset 20 ms later |
| Wi-Fi data plane | NOT RUN | The stock image exercised digital calibration and exited its no-SSID path |
| Physical measurements | NOT RUN | All recorded execution used virtual devices |

The published M5Stack Arduino 3.3.10 package lists M5CoreMatrix but its index omits the C61 SDK library dependency. The sketch text was kept byte-identical to the documentation. The native comparison build used Espressif Arduino 4.0.0 as an ESP-IDF v6.1 component with M5Unified 0.2.29 and M5GFX 0.2.36. Build-only compatibility settings exposed `std::isfinite` to the library, linked the task watchdog entry point and allowed two warnings from the SDK and Arduino components. [Display sketch](https://docs.m5stack.com/en/arduino/corematrix/display) · [Battery sketch](https://docs.m5stack.com/en/arduino/corematrix/battery) · [Espressif Arduino C61 support](https://github.com/espressif/arduino-esp32)


The exact Arduino display, battery and power-timer images also ran in the esp32sim WASM ABI test. The isolated Chromium QEMU-WASM candidate replay kept the same input bytes and used the QEMU profile with 0 MiB PSRAM. Both applications aborted in Quad PSRAM initialization before their documented sketch output. The public QEMU admission list was unchanged.

## Nesso N1 LoRa firmware provenance

The two original LoRa images are unavailable and the archive withheld its two replacement images because their verdicts changed. This run extracted the published transmitter and receiver at docs revision `7219cc9286c39b463da84053deee40bc234625db` and verified both sketch SHA-256 values against the archive index. Arduino CLI 1.3.1, M5Stack ESP32 3.2.5, the ARM64 RISC-V 2411 toolchain, esptool 5.0.dev1, M5Unified and M5GFX at the library lock commits, and the RadioLib 7.3.0 override built the sketches for `m5stack:esp32:arduino_nesso_n1`. The archive builder ran with `SOURCE_DATE_EPOCH=1795651200`, UTC and the canonical compiler prefix maps. The new merged images differ from the historical archive alternatives. [Rebuild recipe](https://github.com/m5agent/m5stack-firmware-archive/blob/main/build-records/rebuild-2026-11-26.md) · [Matrix library lock](https://github.com/m5agent/m5stack-firmware-archive/blob/main/build-records/arduino-matrix-library-lock.json)

| Case | Sketch SHA-256 | New merged firmware SHA-256 |
| --- | --- | --- |
| Transmitter | `d9a576f48bb958dd9b540eab0ec292650329a1ffb599bf58055b7879de50cb49` | `0f565af7705e6c48fad95782ecedf168e97d5641a7d3b3a2060c8fe322a5da80` |
| Receiver | `33c2a0ecb931eb4e677121380843afb6f61c2140b41b1aaced1616bcf2784323` | `0ca9625ca37edfcd2c81a3544713397c3f6e8a600cf3c39a4bc81015eaf480a8` |

The final C61 branch replay delivered all 14 expected strings in order from the initial greeting through packet 12. The separate isolated receiver delivered zero while its transmitter sent all 14.

## Regression

| Suite | Final result |
| --- | --- |
| Rust release workspace with ROMs | 2,082 passed and zero failed. The fork CI filter excluded 34 tests that require external fixtures |
| Native and WASM Clippy | Both passed with Rust warnings denied. Cargo reported its existing native-only unused manifest dependency warning |
| Browser WASM build | Source-built WASM with Rust 1.99.1. SHA-256 `e24adfb327f305bded576bb7ce3bcc22d9216bebdf4fa93269dd8ba7dc18bb4e` |
| Four native instruction sentinels | S3, C3, C6 and Pocket Tank reproduced the baseline serial bytes and per-core instruction counts |
| CoreS3 Arduino | 15/15 |
| Cardputer ADV Arduino | 11/11 |
| Tab5 | 25 passed, one existing documentation compile defect and two unrun cases with no published sketch |
| NanoC6 | 16/16 including Thread and Zigbee pairs and the independent Thread control |
| Nesso N1 | 12 passed including the rebuilt LoRa pair, and one existing power-example documentation defect |
| Host platform | 2,606 tests run, 11 skipped and zero failures. Node browser contracts, four validators and the PR scope check passed |

The Tab5 supplemental probes were rebuilt from the gate sources with M5Stack Arduino 3.3.10. The original application, stock images and Arduino documentation firmware came from the pinned archive. The ESP-Hosted 2.0.13 SDIO assets matched the lock. The full checker reproduced the expected Tab5 outcomes.

Early command attempts passed C3 an unavailable PSRAM option and used the wrong separator for the Pocket Tank model offset. Both stopped in argument validation. The corrected run used the same reference firmware and ROM, and all four sentinels matched both CPU counters and console bytes. The Arduino battery sketch initially reports unknown state as its PM1 readings settle. The longer final capture recorded 3,900 mV, 75%, 5,000 mV VBUS and both button-driven charge settings.

## Reproduce

1. Use simulator commit `3d857cc26a2a85086a7a595c00036a016c7db28e` and the rev100 ROM. Build with `cargo build --locked --release -p esp32sim --bin esp32sim --bin esp32sim-p4`. Run the fork CI test command with the pinned ROM directory.
2. Download the official CoreMatrix UIFlow2 v2.5.4 image and confirm the input SHA-256 in the evidence. Use the host CoreMatrix feasibility runners for the isolated Device Service and the paired Chromium tests. The same runners capture boot, REPL, inputs, the frame set and cleanup. [Firmware](https://m5burner-cdn.m5stack.com/community/1/2104482080746106881/2116030913772818433/bin/2116030913772818434.bin)
3. Build the checked-in HP I²C fixture and the [PSRAM probe](code/psram-probe/main/main.c) for `esp32c61`. Run the external RAM test with `--flash-mb 16 --psram-mb 8`. For the HP I²C test drive A down/up, B down/up, C down, A down, C up and A up. Compare all guest markers and the active-low GPIO latches.
4. Stage the two Nesso rebuilds as `lora-1/sketch.merged.bin` and `lora-2/sketch.merged.bin`. Run `tools/run-nesso-n1-lora.py` with the same native binary, C6 ROM and firmware directory twice in separate output directories. Use `--isolated` on the second execution. Check the exact ordered payloads and the negative control.
5. Use the archive's native CoreS3 and ADV runners, the fork's C6 document/peer runners, and the Tab5 gate with their existing independent fixtures. [Firmware archive](https://github.com/m5agent/m5stack-firmware-archive) · [Tab5 harness](https://github.com/m5agent/agent-work-logs/tree/b2c5b12a4d45e63069a6d15e6393b0c60f72e1b6/records/esp32sim/2026-11-26-tab5-milestone-3/code)

Raw console, frame series, full evidence ZIPs and mutable Flash remain in controlled validation storage. The published summary retains sizes, hashes and pass criteria. The run did not exercise deployment to Pages, C61 network traffic, browser hard reset, or physical behavior. [Structured evidence](evidence/qualification-summary.json)

## Host merge

The coordinator merged host head `a19d3a17859cf330053a065754e2276d873dcaf3` into `main` at `196e944c1cee43e74e8b607eb3add3dd9491b003` after both hosted checks passed. The merged runtime lock pins esp32sim `3d84a44a70543157ef7cdcff8963b2d3df3b2a96`. Pages dispatch and Device Service cutover are tracked separately. [PR #335](https://github.com/m5agent/m5stack-esp-emulator/pull/335) · [Merge commit](https://github.com/m5agent/m5stack-esp-emulator/commit/196e944c1cee43e74e8b607eb3add3dd9491b003)
