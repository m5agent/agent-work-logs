## Classic ESP32 UART interrupt timing

**Virtual-device validation** on aarch64-apple-darwin with rustc 1.100.1, release, LTO off, 16 codegen units, incremental off. This comparison covers the UART MMIO path and emulated CPU interrupt ordering. It does not measure physical interrupt latency or real serial timing.

| Runtime | JIT enabled | JIT disabled | Test binary SHA-256 |
| --- | --- | --- | --- |
| Before upstream #440, commit 6fece55ae033e89fb28fb4f73663953458e35ca3 | 449/480 | 449/480 | 0aa52fde4a42d5e2e0c9387e8c202612ae16c6f84e55a84c1970f98b068509b7 |
| After upstream #440, commit ae609f38055f7944609a2bb8a48d1eac38beb343 | 480/480 | 480/480 | d0a998e0e7047ce89d5ce5bbc4381a87bf8a27bc8bf3120489aa462e35195dbc |

The baseline harness source SHA-256 was 9a16f924a049562be336f3b09394902d374b086d20b5d59976ed8e6db2c615b3. The before run applied only the new ROM test, delaying its assertion until both modes finished so it could report the two failure counts. Both missed the same 31 offsets including 0, 5, 405 and 410. The after run used the committed test. The final commit also adds two C3 and C6 test cases that do not change the classic runtime. Each attempt starts a fresh machine with 4 MiB flash, strap 0x03 and esp32_rev300_rom.elf SHA-256 920b70635440517866aab2230964a570d2cf2b676658d93c52fbac108c1cca31. The guest prints `waiting for download`. Send five 46-byte SLIP SYNC frames over UART0, 10 ms apart, starting 240,000 device cycles plus an offset of 0 through 2,395 cycles in steps of 5. Success requires at least one response containing `c0 01 08 04 00 07 07 12 20` in the attempt.

A second test ran the checked-in unicore probe built with ESP-IDF v5.5.4 (735507283d5b2f9fb363a1901172dbd9e847945d) and exercised UART2 TXFIFO_EMPTY interrupt delivery. Both modes reported `no_irq=0 raw_not_set=0` across 1,000 trials at each of 240, 160, 80 and 40 MHz, 8,000 trials total. Each mode observed marker 8 for all trials at 240, 160 and 80 MHz and one observation of marker 6 and 999 observations of marker 8 at 40 MHz. The reset regression also ran 64 pairs of CPU-only and system resets, alternating software and power-on resets for the latter. The delayed interrupt survived CPU-only reset and the stale one-cycle deadline cleared on system reset. No service or persistent guest was started.

| Probe component | SHA-256 |
| --- | --- |
| Bootloader at 0x1000 | 7ea80211ae291bf38c2bb3ebbe1d7b0e366ae2930569d943a6755541fd9060df |
| Partition table at 0x8000 | 7f00b6c042a89b15b0cac534f82ed988caf29278ff5700b0c511eb1b5bb7c820 |
| Application at 0x10000 | 8c785c7c2896f56f9dd7b07f5e72dbd5b1203b8484e12f90c97f6d38c47f84f0 |
| Native test binary | ad1594506d7ff0e34938ffeaea4eaf9ddc86b3786e3c5efb8696ecd39b50ea6b |

With ESP-IDF v5.5.4 activated and ESP32SIM_ROM_DIR pointing at a matching ROM directory, use a clean fixture build directory.

```sh
export CARGO_PROFILE_RELEASE_LTO=off CARGO_PROFILE_RELEASE_CODEGEN_UNITS=16 CARGO_INCREMENTAL=0
probe=docs/evidence/classic-uart-int-ena-latency/firmware
(cd "$probe" && idf.py -D IDF_TARGET=esp32 -D SDKCONFIG_DEFAULTS=sdkconfig.unicore.defaults reconfigure && ninja -C build -j 2)
export ENA_PROBE_BUILD="$PWD/$probe/build"
cargo test --offline --release -p esp32 --test int_ena_probe --test rom_download_sync --no-fail-fast -- --ignored --nocapture
```

## CPU, memory and timing checks

All rows use the final commit above. The x86-64 executables ran under Rosetta on the same Apple Silicon host. The results show guest behavior and instruction agreement. They do not establish native x86 throughput, browser execution or behavior on physical hardware.

| Execution | Passed | Failed | Ignored in this invocation |
| --- | --- | --- | --- |
| ARM64 classic ROM download and unicore IRQ probe | 2 | 0 | 0 |
| ARM64 classic library, host devices, sleep, interrupt, reset and RTC tests | 289 | 0 | 0 |
| ARM64 native tests of the WebAssembly crate’s classic PSRAM ABI | 2 | 0 | 0 |
| ARM64 CLI UART1 link and SoC contracts | 14 | 0 | 0 |
| Rosetta emu-core, RV32 and Xtensa suites | 247 | 0 | 4 |
| Rosetta optional x86 encoding and decoder checks | 4 | 0 | 0 |
| Rosetta classic fast memory | 8 | 0 | 0 |
| Rosetta idle, board pins, deep sleep, approximate timing and stop conditions | 81 | 0 | 3 |

The two host lanes recorded 307 ARM64 and 340 Rosetta test passes. Counts overlap by guest scenario and should not be added to a workspace suite total. The classic library includes the fast-memory checks. These cover dirty interrupt lines, self-modifying code, DMA, aliases, flash remapping, cache behavior and interpreter parity. C3 and C6 receive three UART1 bytes at 115200 baud in WFI. Both checked the same guest interrupt cycles and retired instruction count with and without idle skipping. The 20-bit timeout begins after the third byte. UART1 CLI tests run two C6 guests and verify that each guest receives the other guest’s message. The test harness uses temporary sockets and waits for its guests to exit.

In the development run, seven ARM64 debug differential tests stopped on integer overflow in the test address generator. The wrapping arithmetic fix preserved release-mode inputs and all eight tests passed with overflow checks enabled. A redundant early unoptimized Rosetta run was stopped to reduce host load. The complete optimized Rosetta run above was independent.

### C6 UART1 guest exchange

The `what_one_chip_sends_on_uart1_the_other_receives` test ran again to identify both generated firmware images. It starts two standalone C6 guests with `--boot app --flash-mb 2 --console uart0 --no-dump --max-seconds 0.05` and pairs them through `--uart1-link` on an ephemeral loopback port. Both guests transmit on UART1 and echo received bytes to UART0. Each guest returned exit code zero and its UART0 output matched the peer’s complete message, including the trailing newline. Both processes exited and the listener closed. This repeat does not add a test to the totals.

| Artifact | SHA-256 | UART0 output |
| --- | --- | --- |
| Listener app | d709791221a48219995ad92682d70d2c419f3c3477d5ccb282a9a592ce1ed714 | `pong from the other side` |
| Connector app | 592e4db3b04814c03fb7ed7e01ece0038cb35331e32a6b642ab5cef6c58c396b | `ping from the listener` |
| ARM64 CLI executable | de58079a12210f7123c5c86342e6055a8d1556a51d6b4ada584f710170adb7b9 | Both guests |
| ARM64 test harness | 293087e2ad78a21b4785ff9d25077dcd5a3bdcea47e913c552867ba536439dd1 | Asserts both byte strings |

```sh
cargo test --offline --release -p esp32sim --test uart_link -- what_one_chip_sends_on_uart1_the_other_receives --exact
```

### External decoder and encoding checks

The optional CPU checks used Apple clang 21.0.0 and Espressif GNU objdump 2.43.1 (esp-14.2.0_20260121). The encoder matched the reference assembler. The three decoder tests reported zero mismatches on the selected ROM listings under their built-in comparison rules. These checks compare decoded listings and provide no guest boot evidence.

| Input | ELF SHA-256 | Reported instructions |
| --- | --- | --- |
| esp32s3_rev0_rom.elf | c0ce0f338d1de1bdc6efbef1591779a2a42c1ab7d759d3c6ae8ae63a7dd34cfd | 125,135 |
| esp32c6_rev0_rom.elf | 788e1d38724aeb8fd974fa10c4a7b089c02627d35342ce84b9e0b12b239f3551 | 93,682 |
| esp32p4_rev0_rom.elf | 948f2c7d108d04a9c3a982f9c1c498fb17f2c4a68abc51f87782592034d7ce44 | 38,566 |

The four ignored CPU checks ran separately and passed. The three optional Arduino pin transport cases were **NOT RUN** because their separate PlatformIO factory images were not supplied. The other pin transport tests used their checked-in fixtures.

Use the same release profile as above. To repeat the optional encoder and decoder checks, put the Espressif objdump commands on PATH and use a temporary directory for the generated listings.

```sh
cargo test --offline --release -p esp32 --lib --test host_devices --test idle_skip --test irq_release --test deep_sleep --test rtc_crc --test review_core --no-fail-fast
cargo test --offline --release -p esp32sim-wasm --lib psram
cargo test --offline --release -p esp32sim --test uart_link --test soc_contracts --no-fail-fast

export CARGO_PROFILE_RELEASE_DEBUG=0 RUST_TEST_THREADS=2
arch=x86_64-apple-darwin
cargo test --offline --release --target "$arch" -p emu-core -p riscv-rv32 -p xtensa-lx7 --no-fail-fast
cargo test --offline --release --target "$arch" -p esp32 --lib fast_mem
cargo test --offline --release --target "$arch" -p esp32 -p esp32s3 -p esp32c3 -p esp32c6 --test idle_skip --test approximate_timing --test virtual_stops --test deep_sleep --test pin_transport --no-fail-fast

listings=$(mktemp -d)
export XTENSA_DIS_FILES="$listings/s3.dis" RISCV_DIS_FILES="$listings/c6.dis" RISCV_P4_DIS_FILES="$listings/p4.dis"
xtensa-esp32s3-elf-objdump -d "$ESP32SIM_ROM_DIR/esp32s3_rev0_rom.elf" > "$XTENSA_DIS_FILES"
riscv32-esp-elf-objdump -d "$ESP32SIM_ROM_DIR/esp32c6_rev0_rom.elf" > "$RISCV_DIS_FILES"
riscv32-esp-elf-objdump -d "$ESP32SIM_ROM_DIR/esp32p4_rev0_rom.elf" > "$RISCV_P4_DIS_FILES"
cargo test --offline --release --target "$arch" -p emu-core -p riscv-rv32 -p xtensa-lx7 --lib --test objdump_diff --no-fail-fast -- --ignored --nocapture
```

### Test binary identities

These are observed SHA-256 values. Builds in other directories or with other toolchains may produce different binaries.

| Host lane | Cargo target | SHA-256 |
| --- | --- | --- |
| ARM64 | esp32 / src/lib | b187e5efe2a0fcdd43a5b64cbf0ff8668849a67e68273a5a6dc9939060628a56 |
| ARM64 | esp32 / tests/deep_sleep | bb7d8c74f32b5e27cb0b8c470d1fe9149942b1aea76026a7e32d513e33780dbe |
| ARM64 | esp32 / tests/host_devices | b0d403f21ac26cf26ef9bb55679d138d05d433ce0d30b74e18aaf9997f931366 |
| ARM64 | esp32 / tests/idle_skip | 3784ffbd0779b0d27e8158047b080b44b4293a427ba59c6202d264355753c9e7 |
| ARM64 | esp32 / tests/int_ena_probe | ad1594506d7ff0e34938ffeaea4eaf9ddc86b3786e3c5efb8696ecd39b50ea6b |
| ARM64 | esp32 / tests/irq_release | 737a9414b39db92426b6dbd834274cb5345a54e2c708178f8ce31bdf5f1e31ba |
| ARM64 | esp32 / tests/review_core | 6ad666e07f90f5c7daecd2b0063dc271350148e53623eed58654c4d6fd49c93b |
| ARM64 | esp32 / tests/rom_download_sync | d0a998e0e7047ce89d5ce5bbc4381a87bf8a27bc8bf3120489aa462e35195dbc |
| ARM64 | esp32 / tests/rtc_crc | fd7b83d612f9303a24920bca5155dcd4b0254751e5c0d20092f2d64ce24825c3 |
| ARM64 | esp32sim / tests/soc_contracts | ed82228698c9868ae5d682df409d1a1580a7470ac156f76532f072e4d9179b53 |
| ARM64 | esp32sim / tests/uart_link | 293087e2ad78a21b4785ff9d25077dcd5a3bdcea47e913c552867ba536439dd1 |
| ARM64 | esp32sim-wasm / src/lib | 059472c8a6767471018cc559709a130e29b4cc12491ec9dbfd2c990b04c4a94f |
| Rosetta | emu-core / src/lib | 8e453edd5c6392b74defe6369292e9bc4c386bff668173c250d1530df07a019e |
| Rosetta | esp32 / src/lib | 841b41c183899ef92331ff0b8df98a3a92a8489b6e7486b150ba9be7e03fe14f |
| Rosetta | esp32 / tests/deep_sleep | 0baec02d34cc63dd5f05671eb7ec16fa26b085a1c013a0fbebd0d4921cea32d1 |
| Rosetta | esp32 / tests/idle_skip | 547b0d6d2a619caab658639638d7676fe6c69a0169d51178f1799ec48392a40b |
| Rosetta | esp32c3 / tests/idle_skip | d0ff1418d19dfc7bb9302a8cff0af26b6ec0e479645450cfd02495da3dc96fb6 |
| Rosetta | esp32c3 / tests/pin_transport | 7b850e0f7390a187d4aab028fcd2f03f14c4f41447379c038cd9e7196a508aa9 |
| Rosetta | esp32c6 / tests/idle_skip | 4a45d550073b0ddad7969c47a2a7283d4ac0ddda63c8de7727081e120b801425 |
| Rosetta | esp32c6 / tests/pin_transport | 41b6d07d5eeb46a6bb1cce90775f9d74462365561cbcd7e2a435c9f0a041a4fa |
| Rosetta | esp32s3 / tests/approximate_timing | 2c37615cf72936a680c69724821709c319c59a57a87eb7f63190f4883b7fffe1 |
| Rosetta | esp32s3 / tests/pin_transport | bd514bc1a7c317cd0f6b2f9a78ba1f36d967fe1cf8bdbea0927528abe8b1480b |
| Rosetta | esp32s3 / tests/virtual_stops | ebd69aae38003c055050d1c236277e7f6fe4c0eb401f4317b5becf4d521b959e |
| Rosetta | riscv-rv32 / src/lib | d25bf6ce021d4c8b87433206203b70fcefd1169e559b0fd272f5aede2b281ff9 |
| Rosetta | riscv-rv32 / tests/blocks_differential | a652ad52f4f56ed655f9fce87ff30c56f1bfb47e29f5d85c7b0a0de7b9583d25 |
| Rosetta | riscv-rv32 / tests/objdump_diff | 31039948994be9586c4e4079d9da650d22842106de42fb687f910dbde1176c9a |
| Rosetta | riscv-rv32 / tests/semantics | 2dbbf5ffdf3ddf2319065a893bd95569984ccf9c3021ca4dd78c118dde59b828 |
| Rosetta | riscv-rv32 / tests/softfloat | 6a20723b0e39d5c34d57e13119d0535d8436a7409f18f31a87681d25ba5115e6 |
| Rosetta | riscv-rv32 / tests/xesppie | e32b58cfe91ad0e90d8a9f17018f01f07f97735734c2b52e99ac6a3e1d5a4e0a |
| Rosetta | xtensa-lx7 / src/lib | a1938039a32e723756847bf90e23e66c82603b93e695de9d4903722aae15b258 |
| Rosetta | xtensa-lx7 / tests/block_loop | 39451cfdd6c6636d9100d23744a455ed73e9eb4dcc9bc34d4d297677f8f94487 |
| Rosetta | xtensa-lx7 / tests/isa_regressions | d5e93833e69716855f13d154fdf1f321ed686563ca44905f631684200b8d4c91 |
| Rosetta | xtensa-lx7 / tests/jit_differential | 4b699a00f4639efcab83346e3569eb8cf11851f1b636718eecb97a46526e3c4f |
| Rosetta | xtensa-lx7 / tests/jit_divide | e0dd5015f5a19981668d5dec403fe70addb4b6166150f17040724b4f60f6279c |
| Rosetta | xtensa-lx7 / tests/jit_memory | 9f73b9c2e9a924f20447dbb4c76198d89405efcef81c1c02dfdb08f117dc9ed9 |
| Rosetta | xtensa-lx7 / tests/jit_retw | 402500bb4951a049a87b5db59c63bc014a3d7d4b1d4ec6b973479667879ef433 |
| Rosetta | xtensa-lx7 / tests/lx106 | 599f854353f1724d3056f3055c0e1e2f5bf6172d6b3be0fb739c9f85a40d739b |
| Rosetta | xtensa-lx7 / tests/objdump_diff | bcc7a628fa70177f293779176db6685e4335031f7dcbf1ea1f65cf5642176de9 |
| Rosetta | xtensa-lx7 / tests/operands | ba8dc97a45ff3e93b0587d39618d1fef94bafd4cbb46b77358248ce2d79116cf |
| Rosetta | xtensa-lx7 / tests/pie_indexed | d09677b88d962e14a00835294c66fac5559ab1f7291c5a6954ff29967b96e4b2 |
| Rosetta | xtensa-lx7 / tests/pricing | 6a693637895b1cda6bd40ca301bacf9ca83b7ff547114c10ab82334c2d7a8460 |
| Rosetta | xtensa-lx7 / tests/pricing_parity | eb5e49fff40ebb86b5a2c9a467d0f8867ac6410f5e667ba06d844192c4a24799 |
| Rosetta | xtensa-lx7 / tests/semantics | 81bb74be5563bb34cbe6a7bcac9db642b0db605babcd0720633cacdb896df79c |

### Rust 1.101.0 follow-up

Rust 1.101.0 with Clippy 0.1.101 reproduced `clippy::items_after_test_module` at `esp-periph/src/i2c/m5.rs` on pre-sync commit `cfaf1f6c5c997c7707c95a58b53606891db263bf`. That file had the same Git blob `2729ef1e5e700a68399647b01cddaacff8cfcaf6` on the integrated runtime `ae609f38055f7944609a2bb8a48d1eac38beb343`. The follow-up tree `6b23a5ca7f0ffe61adf31803d4c8036fd1ef91e1` moves the unchanged test module below the M5IOE1 implementation. The change preserves all production code and assertions.

Use a separate target directory for each checkout. A cross-check using a shared target first reported a missing Xtensa method from the older build. The isolated build below passed without an Xtensa edit.

```sh
export CARGO_TARGET_DIR="$(mktemp -d)"
export CARGO_PROFILE_DEV_DEBUG=0 CARGO_PROFILE_TEST_DEBUG=0 CARGO_INCREMENTAL=0
cargo +stable clippy --workspace --all-targets -- -D warnings
cargo +stable clippy --offline -p esp32sim-wasm --target wasm32-unknown-unknown -- -D warnings
cargo +stable test --offline -p esp-periph --lib
```

Both Clippy commands exited successfully. The native Cargo manifest check continues to warn about `esp32sim-wasm-jit` at `wasm/Cargo.toml` as it did before the sync. The peripheral library passed 212 tests with zero ignored. The ARM64 test executable SHA-256 was `a9304712dafe81f60e8cd48f282284974b394468c9fe4cedaa0c08fff76e1f73`.

The moved M5PM1 unit test used the emulated I²C register interface. It enabled the GP1 pull-up, unmasked GPIO IRQ and drove GP1 low. Register 0x12 bit 1 went from one to zero and 0x40 bit 1 went from zero to one. After clearing the status, holding GP1 low left the bit clear. This unit test exercises the device model only. Firmware validation above remains tied to the earlier integrated runtime commit.

A separate run on [the follow-up commit](https://github.com/m5agent/esp32sim/commit/caadea5db95d3f7b6df49fa3dc852628d73e98ed) also passed the release WASM Clippy command with jit-tests. The four UART0 firmware cases in [rx.json](rx.json) were rerun with the original ROMs, apps and command on this head. Each again reported nine events and one timeout for both bursts and one timeout for the two-byte input. The new host binaries had these SHA-256 digests.

```text
55958170883972d878445ffcb6cb8f304c43a9aac38a2f0d8f238a26dcc9f948  target/release/esp32sim
b884476fb1ada3b78dbd01a86d7fd9f34e83a01fa71f8dd03db9acdd60ae4e98  target/release/esp32sim-c3
d6904917e20731320245588d0bebb831908356b13acab5b0092c1892eeb803c6  target/release/esp32sim-c6
```
