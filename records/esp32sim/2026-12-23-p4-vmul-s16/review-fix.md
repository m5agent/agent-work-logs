# PR 84 review follow-up

The [review fix](https://github.com/m5agent/esp32sim/commit/ee4c5090c9ed9661ccd85915fdb84be49fd58f5f) follows the original [PR #84](https://github.com/m5agent/esp32sim/pull/84) head `ef68a43ae4baae008d5a18df343887c3148e835a`. The initial firmware results remain in [the earlier execution](evidence/replays-summary.json).

- `CFG.rm_exc` is set by an inexact UNNECESSARY shift. Readback now returns the pending bit and clears it alongside `vxsat`. On the old head the three guest reads returned `0x78, 0x78, 0x78`. The fixed sequence and esp-emu v1.6.0 return `0x78, 0x70, 0x70`, where the third read follows an exact multiply.
- Dynamic multiply rounding uses `vxrm & 7`. The old head treated `vxrm=8` as an inexact exception and rounded `-7/4` with `vxrm=9` to `-2`. Esp-emu aliases 8–15 to 0–7 and gives `-1` for that lane with `vxrm=9`. esp32sim preserves the four-bit field on readback as described in Register 4.1. esp-emu returned the lower three bits for those writes.
- The signed regression uses products of ±5, ±6, ±7 and ±10 with SAR=2. Toward zero yields ±1 for ±7, while nearest with ties toward zero yields ±2. The eight lanes distinguish all seven explicit rounding modes.

The TRM describes CFG and the UNNECESSARY status in Register 4.1 and Tables 4.4-3/4. The read-to-clear behavior and upper aliases are based on the vendor emulator. [ESP32-P4 TRM v1.0](https://documentation.espressif.com/esp32-p4_technical_reference_manual_en.pdf)

## Reproduce the instruction checks

The checked-in RV32 tests execute these instructions in guest context.

```sh
CARGO_BUILD_JOBS=2 cargo +stable test --locked -p riscv-rv32 --test semantics pie_vmul_s16
```

The [review assembly inputs](code/review-probes/) were rebuilt byte-for-byte with Espressif binutils `esp-14.2.0_20260121` and esptool `5.0.dev1`. Run the commands from a copy of that directory.

```sh
for probe in rm-exc-only probe-uart explicit-rounding; do
  riscv32-esp-elf-as-xespv2p2 -march=rv32imafc_zicsr_zifencei_xesploop_xespv -o "$probe.o" "$probe.S"
  riscv32-esp-elf-ld -m elf32lriscv --no-relax -Ttext=0x4ff30000 -o "$probe.elf" "$probe.o"
  python3 -m esptool --chip esp32p4 elf2image --min-rev-full 301 --flash-mode dio --flash-size 16MB -o "$probe-app.bin" "$probe.elf"
  python3 -c 'from pathlib import Path; import sys; n = sys.argv[1]; Path(f"{n}-flash.bin").write_bytes(bytes([255]) * 0x2000 + Path(f"{n}-app.bin").read_bytes())' "$probe"
done

esp-emu --chip esp32p4 --firmware rm-exc-only-flash.bin --rom "$ROMS/esp32p4_rev300_rom.elf" --timeout 2s --exit-on PIE_PROBE_DONE
esp-emu --chip esp32p4 --firmware probe-uart-flash.bin --rom "$ROMS/esp32p4_rev300_rom.elf" --timeout 1s
for probe in rm-exc-only probe-uart explicit-rounding; do
  "$SIM" --boot app --app "$probe-app.bin" --board m5stack-corep4x \
    --rom "$ROMS/esp32p4_rev300_rom.elf" --console both --max-seconds 0.05 --no-dump
done
```

Repeat the esp32sim commands with `--no-jit`. For the alias probe, compare the lane values on the first 16 UART lines beginning with `@`. The vendor then traps on a later truncating add. Compare the seven explicit-mode results with the vendor's low dynamic modes on the same inputs. The vendor's direct explicit FLOOR form trapped in the original run.

## Reproduce the firmware replay

Use the exact images and ROMs identified by SHA-256 in the [follow-up replay summary](evidence/review-fix-replays-summary.json). The JIT mode is the native CLI default. Use Pillow 13.0.0 for the PNG checks.

```sh
CARGO_BUILD_JOBS=2 CARGO_PROFILE_RELEASE_LTO=off CARGO_PROFILE_RELEASE_CODEGEN_UNITS=8 \
  cargo +stable build --locked --release -p esp32sim --bin esp32sim-p4

python3 code/replay.py "$SIM" "$RESULTS" "$ROMS" "$IMAGES" \
  glassland3d corep4x-1210 corep4x-1213 tab5-1210 tab5-1213
```

The evidence keeps firmware, ROM and runtime hashes, application and controller markers, and PNG metrics. Full UART output and local paths are omitted. The source fix can be reverted with `git revert ee4c5090c9ed9661ccd85915fdb84be49fd58f5f`.

## Results

| Firmware | JIT and interpreter |
| --- | --- |
| Glassland3D v1.19.0, CoreP4X | PASS. Scene ready in 3391 ms, 480×480 PNG with 230,400 non-black pixels, 275 DSI scans and no guest panic. |
| TulipCC Dec 10 and Dec 13, CoreP4X | PASS. Both images reach `>>>` with 257 DSI scans. |
| TulipCC Dec 10 and Dec 13, Tab5 | PASS. Both images reach `>>>` with 250 DSI scans. |

All five images matched the preceding head's PNG hashes and guest instruction counts in both modes. The [instruction summary](evidence/review-fix-probes-summary.json) records the CFG reads, dynamic lane comparisons for values 0–15, and explicit results for all seven modes.

Physical hardware, browser-WASM firmware replay, and post-boot interaction were NOT RUN. Developer-input listings are excluded from the CI-style suite.

## Build and regression checks

- RV32 tests passed with 120 passed, 0 failed and 2 developer-input tests ignored.
- RV32, host workspace and wasm32 Clippy exited zero with `-D warnings`. Cargo reported one unused manifest dependency for `esp32sim-wasm-jit` in the host workspace check.
- The locked release workspace suite passed with 2,410 passed, 0 failed and 38 external tests filtered. It used the pinned CI ROM and firmware fixtures, LTO off, eight codegen units, release debuginfo off and two test threads.
- Branch diff whitespace and tracked evidence privacy checks passed.
