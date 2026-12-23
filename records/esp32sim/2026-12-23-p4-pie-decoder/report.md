# ESP32-P4 PIE decoder verification

Compared the ESP32-P4 native simulator on CoreP4X and Tab5 at baseline `3266dad3a5a506ff530ff2752d913a9bff5560ca` and candidate `aac0136e5d9849c091f0fb43efe31d2747c391c7`. The two modes reproduced all five original unhandled illegal-instruction faults at baseline. The candidate reached the MicroPython REPL on all four TulipCC images and reached DSI setup on Glassland3D in both modes. Glassland3D remains **PARTIAL** because of a later unhandled PIE instruction.

## Decoder change

Rev 0/1 selects legacy Xesppie and rev ≥ 3 selects Xespv2p2. Each decoder uses its own encoding for the two operations.

| Instruction | Legacy mask / match | Xespv2p2 mask / match | Result |
| --- | --- | --- | --- |
| `esp.vcmp.eq.s16` | `0x03fffc7f / 0x0001b45f` | `0x03fffc7f / 0x0341801f` | Eight 16-bit output lanes. Equal inputs produce `0xffff` and unequal inputs produce zero. |
| `esp.notq` | `0x1ffffc7f / 0x0006205f` | `0x1ffffc7f / 0x0184001f` | Complements all 128 bits of the source Q register. |

The interpreter and JIT helper reach the same PIE handler. Tests execute CSR `0x7F2` writes on both P4 revisions, confirm an Off-state trap with `EXT_ILL.PIE`, and check the Dirty transition and derived `mstatus.XS`/`SD`. The follow-up commit corrects the legacy-only negative control. The register and instruction behavior was checked against the ESP32-P4 technical reference manual v1.0, register 2.65 and sections 4.5.5–4.5.6.

## Exact firmware replay

The tests ran firmware from ROM for five emulated seconds per mode at 32 MiB PSRAM. Default mode compiled native JIT regions. Adding `--no-jit` selected interpreter mode. Set the input variables to the SHA-256-matched artifacts and use each board's ROM.

```sh
esp32sim-p4 --flash-image "$FIRMWARE" --boot rom --board "$BOARD" \
  --console both --max-seconds 5 --psram-mb 32 --rom "$ROM" \
  --tft-png "$FRAME_PNG" --no-dump
```

- CoreP4X uses `m5stack-corep4x` and `esp32p4_rev300_rom.elf` (`90e723f71fe4701adee7e40bfab6971d8ecf5e356f4d5a81e77743248abc3a97`).
- Tab5 uses `m5stack-tab5` and `esp32p4_rev0_rom.elf` (`948f2c7d108d04a9c3a982f9c1c498fb17f2c4a68abc51f87782592034d7ce44`).
- Native P4 CLI SHA-256 values are `4a60f74beac13f3f085786791f8de4cc9d42e429451005d8aab73d77b81c10b1` (baseline) and `57f586d081afe2c9074931a976607f7b975bf2bc2155112793ebff83cb03599e` (candidate).

All trap pairs listed below had `MCAUSE=0x00000002`. The four TulipCC candidates printed the MicroPython version and `>>>` without a guest panic during the five-second window. On Glassland3D the serial display setup marker identified a 480×480 frame in 12 strips on both revisions of the simulator. The baseline reported 54 DSI scans. The candidate panel was ready and visible with 55 scans, and the next trap was `esp.vzip.8 q7,q0` at word `0xe280201b`.

| Firmware | SHA-256 | Baseline MEPC / MTVAL (both modes) | Candidate JIT | Candidate interpreter |
| --- | --- | --- | --- | --- |
| CoreP4X TulipCC 2026-12-10 | `b48506ca087aef60db0a2420955d746bf82a68b881862cd9687e9d40494236f8` | `0x400bb200 / 0x0312841f` | PASS · `>>>`, 257 DSI scans | PASS · `>>>`, 257 DSI scans |
| CoreP4X TulipCC 2026-12-13 | `c6891593fb8c1f2871ff3bf5e0646c57242bf0c4f1ca5b14ea4a68732490846d` | `0x400bb224 / 0x0312841f` | PASS · `>>>`, 257 DSI scans | PASS · `>>>`, 257 DSI scans |
| CoreP4X Glassland3D | `fe43f09cd65fd2445a6d52e3b0b30c2b203dcc3f12a68e699843c47592451199` | `0x4805e33e / 0x0393901f` | PARTIAL · DSI 55 scans, then `0x48056b98 / 0xe280201b` | PARTIAL · DSI 55 scans, then `0x48056b98 / 0xe280201b` |
| Tab5 TulipCC 2026-12-10 | `dd41c81ffab19c642d1680d72854c67e4632051f355b0f93670240954cd1d4d8` | `0x400bb470 / 0x0401b55f` | PASS · `>>>`, 250 DSI scans | PASS · `>>>`, 250 DSI scans |
| Tab5 TulipCC 2026-12-13 | `4a3df4bb891b5a95c564a9e3291c9b75b9477d52b74dcf3d4765b3fcb213ecd3` | `0x400bb490 / 0x0401b55f` | PASS · `>>>`, 250 DSI scans | PASS · `>>>`, 250 DSI scans |

For each candidate image, JIT and interpreter matched in both core instruction counts, cycle count, DSI scan count, frame PNG SHA-256, and panic registers. The replay summary retains those observations alongside the CLI arguments and raw log hashes and sizes. The bounded serial markers omit unrelated lines. Runtime, ROM and firmware binaries and framebuffer files are held outside the archive. [Firmware replay summary](evidence/firmware-replay-summary.json)

## Checks

Build and test gates used `CARGO_BUILD_JOBS=2` and `RUST_TEST_THREADS=2`. The workspace test used `CARGO_PROFILE_RELEASE_LTO=off` and `CARGO_PROFILE_RELEASE_CODEGEN_UNITS=8` to bound build cost on the shared host. The firmware replay CLI used the default release profile.

- **PASS** Rust decoder suite · `cargo +stable test -p riscv-rv32` · 105 passed, 0 failed, 2 ignored, 0 filtered
- **PASS** Native Clippy · `cargo +stable clippy --workspace --all-targets -- -D warnings` · Exit 0. Cargo reported the existing unused esp32sim-wasm-jit dependency warning in the native manifest check.
- **PASS** WASM Clippy · `cargo +stable clippy --release --target wasm32-unknown-unknown -p esp32sim-wasm --features jit-tests -- -D warnings`
- **PASS** Release workspace suite · `ESP32SIM_ROM_DIR="$CI_ROM_DIR" cargo +stable test --release --workspace -- --include-ignored --skip external_` · 2378 passed, 0 failed, 0 ignored, 38 filtered
- **PASS** P4 release CLI build · `cargo +stable build --release --locked -p esp32sim --bin esp32sim-p4`
- **PASS** Espressif objdump regeneration · 2,063 PIE v2.2 rows and 72 legacy Xesppie rows matched
- **PASS** Espressif assembler operand enumeration · All 576 register combinations per encoding family matched the fixed masks and field order
- **PASS** ROM manifest · Both P4 ELF SHA-256 values matched the release manifest
- **PASS** Source diff and tracked evidence privacy · git diff --check and node tools/check-evidence-privacy.mjs passed
- **FAIL** Initial Rust decoder suite · pie_is_lazily_enabled_like_the_fpu expected the rev 3 constructor to reject the Xespv2p2 word during decode. The core correctly decoded it and raised EXT_ILL.PIE with extension state Off. The follow-up uses legacy P4 for the negative control.

## Limits and rollback

- **PARTIAL** Glassland3D passed the original `esp.vldbc.16.ip` site and reached display setup. The next missing instruction was kept outside this change.
- **NOT RUN** Physical hardware, exact-firmware browser-WASM sessions, post-boot interactions, and optional externally supplied objdump listings.
- The source change can be reverted together with the legacy test follow-up. The baseline again panics at the original firmware sites when run with the same inputs.
