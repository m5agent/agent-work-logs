# Build and host-test summary

PR head: `7166aff4d9e1565f4d4d81a2e6e3e10fd40839c6`
Base: `fe8aa051beb9385468f7e46b909e764169df3f7a`
Toolchain: ESP-IDF `v5.5.5` plus the PR's two bundled patches
(`Patch/esp-idf-e106b16-ppa-rotation.patch` and
`Patch/esp-idf-f957936-mpll-calibration.patch`), `riscv32-esp-elf-gcc 14.2.0`.

## Configuration results

| Item | Tab5 (`CONFIG_ESP32P4_SELECTS_REV_LESS_V3=y`) | Tab5X (default) |
| --- | --- | --- |
| `CONFIG_ESP32P4_REV_MIN_FULL` | `100` (v1.0) | `301` (v3.1) |
| App image header `min_chip_rev_full` / `max_chip_rev_full` | `100` / `199` | `301` / `399` |
| CPU frequency | 360 MHz | 400 MHz |
| PSRAM speed | 200 MHz | 250 MHz |
| L2 cache line | 64 B | 128 B |
| `LV_DRAW_BUF_ALIGN` | 64 | 128 |
| ESP-Hosted buffers in PSRAM | `y` | not set (internal RAM) |
| `TAB5_BOARD_TAB5X` compile definition | `0` | `1` |
| AP SSID / web page board name in binary | `M5Tab5-UserDemo-WiFi`, `From M5Tab5` | `M5Tab5X-UserDemo-WiFi`, `From M5Tab5X` |
| App binary | `01b23c7391e17df0c916794a2231693d04cbeda8b95fdc651e6fb7d577fe3392` | `b644fbadf09b5f5104ac3cefe6a3d465067eaf21da951377810fcbcc4c1abc6b` |
| Application ELF | `c5b6ac7c92906f0a70cc32152636e67a45d36f50e03388127982b71d708f076f` | `d774890f4f8da874b934afa9477bcd259788383a3d9f7ce9b5503378d6d9280d` |
| App binary size / free in `0xa00000` partition | 5,678,832 B, 46% free | 5,703,216 B, 46% free |
| Build result | PASS (exit 0) | PASS (exit 0) |

`flasher_args.json` reports bootloader at `0x2000`, partition table at `0x8000`,
app at `0x10000`, 16 MiB flash, 80 MHz flash frequency.

## Invalid-sdkconfig guard test

A configure-only run with `CONFIG_ESP_HOSTED_MEMPOOL_PREFER_SPIRAM=y` and
`CONFIG_CACHE_L2_CACHE_LINE_SIZE=128` failed as documented in
`platforms/tab5/main/CMakeLists.txt`:

```
CMake Error at main/CMakeLists.txt:34 (message):
  ESP-Hosted buffers in PSRAM need a 64-byte L2 cache line; with 128 bytes
  SDIO writes fail and the host restarts.
```

Exit code 2, configuring incomplete.

## Host-level esp_video tests

Compiled and ran the PR's two host C tests against
`platforms/tab5/components/espressif__esp_video` with `cc -O2 ... -lm`:

- `test_apps/ccm_range/ccm_range_test.c`: PASS
  (`CCM tests passed: logged overflow, boundaries, WB ratios, invalid inputs, 10000 random matrices`)
- `test_apps/lsc_wb/lsc_wb_test.c`: PASS (`lsc_wb_test: all checks passed`)

## CI

`Formatting Check (./, app/assets/images/|platforms/tab5/components/)` on the PR
is SUCCESS at `7166aff4d9e1565f4d4d81a2e6e3e10fd40839c6`.
