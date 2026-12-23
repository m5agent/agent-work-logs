# PR #77 RTC sleep review fixes

The review identified two RTC sleep entry defects. With only unsupported wake bits armed, the emulator held both cores and stopped APB progress. A due RTC alarm raised the wake interrupt even when light-sleep timer rejection was enabled.

The fix leaves the digital machine running when an entry request has zero modeled wake bits. Deep sleep requires the RTC timer, and its alarm still requests a digital reset. Light sleep accepts timer and GPIO wake. When the timer is due at entry and both timer and light-sleep rejection are enabled, RTC state reports `SLP_REJECT`, interrupt raw bit 1 and `SLP_REJECT_CAUSE` bit 3. The same deadline calculation handles both rejection and timer wake. [ESP-IDF v5.4.2 trigger definitions](https://github.com/espressif/esp-idf/blob/v5.4.2/components/esp_hw_support/port/esp32s3/include/soc/rtc.h#L619-L651), [RTC sleep entry and finish](https://github.com/espressif/esp-idf/blob/v5.4.2/components/esp_hw_support/port/esp32s3/rtc_sleep.c#L248-L269)

- Reviewed head [`4a2a31cc96b26b741fa2684c7a29595dc27218e9`](https://github.com/m5agent/esp32sim/commit/4a2a31cc96b26b741fa2684c7a29595dc27218e9)
- Fixed head [`23e1bf5a52b40eb03db95167c0fa29f0ad6b3d3e`](https://github.com/m5agent/esp32sim/commit/23e1bf5a52b40eb03db95167c0fa29f0ad6b3d3e)
- Patch against the reviewed head [`0002-rtc-sleep-review-fixes.patch`](patches/0002-rtc-sleep-review-fixes.patch)
- [Observed model and firmware results](evidence/review-fix-summary.json)

## Exact firmware replay

Virtual-device validation used StickOS v2.1.1, the StickS3 model, native arm64 macOS and Rust 1.100.1. All three runs used the same stock release CLI with SHA-256 `610c3c359afad0c4d3142336ca55e6186f3c21b072d48680b12c33ab7627561c`. The firmware BIN, padded Flash and ROM hashes match the inputs in the [original replay](report.md#inputs-and-commands).

```sh
CARGO_BUILD_JOBS=2 cargo build --release -p esp32sim --bin esp32sim
esp32sim --flash-image StickOS-v2.1.1-8MiB.bin --boot rom \
  --board m5stack-sticks3 --rom esp32s3_rev0_rom.elf \
  --flash-mb 8 --psram-mb 8 --max-seconds 55 --console usb \
  --debug rtc-sleep --no-dump
```

Repeat with `--no-jit` for the interpreter and with `--script wake.script` for KEY1. The script contains `50 press a 150`. A private `--service-fd` carried UART0, guest progress and frame observations from the same process as each replay.

| Replay | Entered sleep (s) | Wake (s) | Reached (s) | ROM banners | Reset count |
| --- | ---: | ---: | ---: | ---: | ---: |
| JIT idle | 45.728883 | — | 55.000 | 1 | 0 |
| Interpreter idle | 45.728883 | — | 55.000 | 1 | 0 |
| JIT KEY1 | 45.728883 | 50.000000 | 55.000 | 1 | 0 |

In the KEY1 replay, GPIO11 fell at 50.000 s and the visible 135 × 240 RGB565 frame went from 0 non-black pixels at 49.52 s to 26,267 at 50.08 s. The restored RGB565 SHA-256 was `96bd8e5bb1f059a46471ff2f016002ba422b2a3ed7fb620d34dc94a2f5f1911c`.

## Regression results

- `FAIL` — `cargo test -p esp32s3 --lib rtc_` with the new cases on the reviewed head. 9 passed, 2 failed. EXT0-only deep sleep held the cores and a due timer set `SLP_WAKEUP`.
- `PASS` — The same tests on the fixed head. 11 passed, 0 failed. Coverage includes EXT0/EXT1 and unsupported light wake, timer deep-sleep reset, due and past timer rejection, immediate wake with rejection disabled, digital-only GPIO rejection, two GPIO edges at one deadline, and combined timer and GPIO wake cause bits.
- `PARTIAL` — The separate debug S3 sweep was stopped during the unoptimized e-paper matrix. Completed harnesses reported 257 passed, 0 failed. The optimized workspace sweep includes the same S3 cases.
- `PASS` — Native workspace and wasm32 Clippy with warnings denied. Cargo repeated the reviewed head's manifest warning for the unused `esp32sim-wasm-jit` dependency in the native invocation.
- `PASS` — Release workspace suite with LTO disabled including hermetic ignored cases. 2,384 passed, 0 failed.
- `PASS` — Native S3 virtual-quantum scheduler tests. 48 passed, 0 failed.
- `PASS` — `git diff --check`, patch applicability, and evidence privacy checks.

- `PARTIAL` — Stock fat-LTO workspace invocation reached the 300-second build limit and returned 124, with 0 completed suites before the fallback.

The workspace suite used `ESP32SIM_ROM_DIR=roms cargo test --release --workspace -- --include-ignored --skip external_`. The fallback set `CARGO_PROFILE_RELEASE_LTO=false`. The opt-in S3 scheduler used `ESP32SIM_VQ_NATIVE=1 CARGO_PROFILE_RELEASE_LTO=false cargo test --release -p esp32s3 --test machine --test virtual_stops`.

Three alternating hello fixture runs per revision used the original PR base and fixed stock release binaries. Each workload retired the same instructions in both revisions. The shared-host samples describe the observed spread and elapsed CPU time for these runs.

| Fixture | Base median user seconds | Fixed median user seconds | Instructions |
| --- | ---: | ---: | --- |
| hello | 0.39 | 0.48 | core0 11934005 + core1 9803092 |
| c3-hello | 3.99 | 4.06 | 4800000000 |
| c6-hello | 2.64 | 2.45 | 4800000000 |

## Scope

The unsupported-source entry guard and due timer rejection were verified through bus tests. Physical StickS3 and the firmware-review classifier were `NOT RUN`. RTC pad input-enable and sleep-mux gating, GPIO filter and pad synchronization remain unmodeled. A GPIO wake bit with no eligible pin can still leave the guest asleep. For rollback, revert the review-fix commit on the PR branch.
