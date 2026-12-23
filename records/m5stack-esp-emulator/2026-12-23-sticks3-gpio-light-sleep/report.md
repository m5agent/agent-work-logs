# StickS3 · GPIO wake from light sleep

## Cause and fix

StickOS v2.1.1 enables level-low wake on KEY1 (GPIO11) at automatic light-sleep entry. The base persisted sleep state only when a timer alarm existed. With GPIO wake alone the firmware stayed in the RTC status wait until the timer-group 1 watchdog reset the chip. The base result reproduced at 46.629 emulated seconds.

The patch stores sleep state independently of the timer alarm. ESP32-S3 light sleep accepts the programmed levels from digital and RTC pin wake registers. The RTC slow clock keeps advancing while both CPU cores and the timer-group watchdogs are paused. An asserted pin can wake the sleeping cores or reject entry if the sleep rejection configuration enables GPIO rejection. The RTC controller sets the cause and raw interrupt and exposes the masked interrupt through RTC_CORE. The base timer wake continues through the same scheduler. The source fields are documented in [ESP-IDF v5.4.2 GPIO configuration](https://github.com/espressif/esp-idf/blob/v5.4.2/components/esp_driver_gpio/src/gpio.c#L623-L652) and [the RTC sleep sequence](https://github.com/espressif/esp-idf/blob/v5.4.2/components/esp_hw_support/port/esp32s3/rtc_sleep.c#L246-L278).

## Inputs and commands

| Artifact | SHA-256 |
| --- | --- |
| Original 3,183,840-byte StickOS v2.1.1 BIN | `de99eaa7ea9096c6cc73b9b1a50d3b192403fbbc5818fe019c3581ba0e7bcb62` |
| 8 MiB Flash padded with 0xFF at the end | `45064224359c0624963231d786e4a488516d33b957f94369fd69ddae41330d41` |
| ESP32-S3 rev0 ROM ELF | `c0ce0f338d1de1bdc6efbef1591779a2a42c1ab7d759d3c6ae8ae63a7dd34cfd` |
| Base runtime from issue #491 | `c4517222f758498ed5740b31dc1eb6f8cb77d05b122b5cf1ecdef7a716c70e1f` |
| Fixed release CLI | `40c226837ed77fec51e10cde573973f41a9a3f742071b9b9d7da8feb95beab7c` |

Build from [`4a2a31cc96b26b741fa2684c7a29595dc27218e9`](https://github.com/m5agent/esp32sim/commit/4a2a31cc96b26b741fa2684c7a29595dc27218e9) with Rust 1.100.1 on arm64 macOS. Run the same command on baseline [`3266dad3a5a506ff530ff2752d913a9bff5560ca`](https://github.com/m5agent/esp32sim/commit/3266dad3a5a506ff530ff2752d913a9bff5560ca) to compare the failure.

```sh
CARGO_BUILD_JOBS=2 cargo build --release -p esp32sim --bin esp32sim
CARGO_BUILD_JOBS=2 cargo test -p esp32s3 --lib rtc_
esp32sim --flash-image StickOS-v2.1.1-8MiB.bin --boot rom \
  --board m5stack-sticks3 --rom esp32s3_rev0_rom.elf \
  --flash-mb 8 --psram-mb 8 --max-seconds 55 --console usb \
  --debug rtc-sleep --no-dump
```

Repeat using `--no-jit` for the interpreter. For the wake replay, pass `--script wake.script` with the line `50 press a 150`. A separate virtual-device run per mode used the same Flash, ROM, CLI options, and chip. It attached a private Unix socket using `--service-fd` and sampled UART0, `guest-progress`, GPIO11, and `frame` without a network listener.

## Observations

```text
base
[emu] chip reset at t=46.629s: cause 0x8 (TG1WDT_SYS_RESET)
[emu] stop: Halted — core0 2706603597 + core1 603685199 insns in 55.6s wall = 59.5 Minsn/s; emulated 55.000s (13200000000 cycles); 3812986 exceptions, 135360 interrupts
fixed default
[rtc-sleep] enter gpio light sleep t=45.728883s
[emu] stop: Halted — core0 2004343895 + core1 256903850 insns in 46.2s wall = 49.0 Minsn/s; emulated 55.000s (13200000000 cycles); 2887004 exceptions, 108414 interrupts
fixed interpreter
[rtc-sleep] enter gpio light sleep t=45.728883s
[emu] stop: Halted — core0 2004343895 + core1 256903850 insns in 57.0s wall = 39.7 Minsn/s; emulated 55.000s (13200000000 cycles); 2887004 exceptions, 108414 interrupts
fixed KEY1 observation
[rtc-sleep] enter gpio light sleep t=45.728883s
[rtc-sleep] gpio wake t=50.000000s
```

| Observed lane | UART0 ROM banners | Last reset count | Last guest-progress query (s) |
| --- | ---: | ---: | ---: |
| jit-observed | 1 | 0 | 54.820 |
| interpreter-observed | 1 | 0 | 54.820 |
| wake-observed | 1 | 0 | 54.820 |

The scripted GPIO11 input went low at 50 s and returned high after the hold. The two idle observations held the retired count at 2,259,041,699 from 46.020 s through 54.820 s. In the KEY1 run the guest resumed retirement by 50.08 s and exceeded 2.37 billion retired instructions by 52.02 s. The board's visible display output includes its modeled backlight and panel sleep gates.

| Frame time (emulated s) | Non-black pixels | RGB565 SHA-256 |
| --- | ---: | --- |
| 44.02 | 26267 / 32400 | `96bd8e5bb1f059a46471ff2f016002ba422b2a3ed7fb620d34dc94a2f5f1911c` |
| 49.52 | 0 / 32400 | `d043a2d604f110e5746b2875778ccc2f90f76c0e8056aa8d5dd0cca27501ed2c` |
| 50.08 | 26267 / 32400 | `96bd8e5bb1f059a46471ff2f016002ba422b2a3ed7fb620d34dc94a2f5f1911c` |
| 52.02 | 26267 / 32400 | `92dc6e05668b59867d28ec53aaa401e35e5b6a4dc0f25d78296f9457accf9727` |

`test result: ok. 7 passed; 0 failed; 0 ignored; 0 measured; 230 filtered out; finished in 0.00s`

## CPU-time comparison

Three alternating 30-second virtual executions per revision on a shared arm64 macOS host. The committed hello fixtures and fetched ROMs were identical between paired trials. See the JSON for individual samples.

| Fixture | Base median user seconds | Fixed median user seconds | Instructions |
| --- | ---: | ---: | --- |
| hello | 0.55 | 0.57 | core0 11934005 + core1 9803092 |
| c3-hello | 4.80 | 4.70 | 4800000000 |
| c6-hello | 2.88 | 2.87 | 4800000000 |

## Checks and limits

- `PASS` — Release build. CARGO_BUILD_JOBS=2 cargo build --release -p esp32sim --bin esp32sim.
- `PASS` — Targeted model tests. CARGO_BUILD_JOBS=2 cargo test -p esp32s3 --lib rtc_ returned 7 passed and 0 failed.
- `PASS` — StickOS exact-firmware sleep regression. Both runtime modes reached 55.000 emulated seconds. Runtime observation showed one ROM banner and reset_count=0 in each replay.
- `PASS` — StickOS KEY1 display recovery. The default runtime woke at 50.000000 s and restored its visible frame by the 50.08 s observation with reset_count=0.
- `PASS` — Hello baseline comparison. Instruction counts match for three paired samples on each of S3, C3, and C6. CPU samples and their spread are retained.
- `PASS` — Native workspace Clippy. cargo clippy --workspace --all-targets -- -D warnings exited 0.
- `PASS` — WASM Clippy. cargo clippy --release --target wasm32-unknown-unknown -p esp32sim-wasm --features jit-tests -- -D warnings exited 0.
- `PARTIAL` — Release workspace suite. The CI-equivalent command was compiling with two build jobs at publication. No suite result had been observed.
- `NOT RUN` — S3 native virtual quanta suite. Queued after the release workspace suite at publication.
- `NOT RUN` — Physical StickS3. Verification used the StickS3 virtual device.
- `NOT RUN` — Firmware review classifier and other RTC wake sources. The CLI replay covered the original StickOS GPIO wake path and the model tests exercised RTC timer wake.

Physical backlight, electrical GPIO behavior, and alternative firmware paths using other wake sources were outside this virtual-device run. The review classifier was outside the CLI replay. The source patch applies to the stated base and can be reverted through Git.
