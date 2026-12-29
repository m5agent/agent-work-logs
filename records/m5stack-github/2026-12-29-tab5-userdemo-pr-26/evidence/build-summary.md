# Build and configuration summary

- Repository: `m5stack/M5Tab5-UserDemo @ bf0a332b0a5c1af62c224b2d0a64af3d80b4db16`
- Base: `5bff566f0166032a9c1c5a23644a7ae075028091`
- All commands were run from `platforms/tab5` on a macOS host with ESP-IDF `v5.5.7`
  (`riscv32-esp-elf-gcc 14.4.0`).
- Before the Tab5 build, an incompatible existing `platforms/tab5/sdkconfig` was left in
  place (rev <3.0 selected, ESP-Hosted PSRAM buffers disabled, 128-byte L2 line). Its
  SHA-256 was `da4a2a10da17d322defc431f928a8f75faeb5aa6e5c67866a46b8c275df9fc65`
  before and after all builds.

## Commands and results

| Step | Command | Result |
| --- | --- | --- |
| Tab5 clean build | `idf.py -B build-tab5 -D SDKCONFIG=build-tab5/sdkconfig -D "SDKCONFIG_DEFAULTS=sdkconfig.defaults;sdkconfig.defaults.tab5" build` | exit 0, 0x522060 bytes, 49% free |
| Tab5X clean build | `idf.py -B build-tab5x -D SDKCONFIG=build-tab5x/sdkconfig build` | exit 0, 0x529b90 bytes, 48% free |
| Tab5 rebuild after Tab5X | same Tab5 command as above | exit 0 |
| Cached reconfigure | `idf.py -B build-tab5 reconfigure` | exit 0; project sdkconfig resolved to `build-tab5/sdkconfig` |
| Invalid combination guard | `idf.py -B build-guard -D SDKCONFIG=<copy of existing bad config> reconfigure` | exit 2 with documented CMake error |

The configure logs confirm both defaults files were loaded for Tab5
(`sdkconfig.defaults` then `sdkconfig.defaults.tab5`), and no defaults overlay was loaded
for Tab5X.

## Configuration comparison

| Item | Tab5 | Tab5X |
| --- | --- | --- |
| `CONFIG_ESP32P4_SELECTS_REV_LESS_V3` | `y` | not set |
| `CONFIG_ESP32P4_REV_MIN_FULL` | `100` | `301` |
| `CONFIG_ESP32P4_REV_MAX_FULL` | `199` | `399` |
| App / bootloader `min_chip_rev_full` | `100` | `301` |
| App / bootloader `max_chip_rev_full` | `199` | `399` |
| CPU frequency | 360 MHz | 400 MHz |
| PSRAM speed | 200 MHz | 250 MHz |
| L2 cache line | 64 B | 128 B |
| ESP-Hosted buffers in PSRAM | `y` | not set |
| `sdkconfig` SHA-256 | `191148988f3ee0d2a9e3d54aeef1182fa0f88de39decc32fbb7b30faf64acb6b` | `3f2d9e79003b7561e4b4f0c89dab24f6cd30a5f12b5292d6414a0f4c9f4dec91` |

Both `sdkconfig` hashes were unchanged after Tab5 -> Tab5X -> Tab5 rebuild and the cached
reconfigure.

## Artifacts

| Artifact | SHA-256 | Size |
| --- | --- | --- |
| Tab5 app `m5stack_tab5.bin` | `6def7b93ef29969080c7a84c682bafa13cf8562ca7fbb05ce41a0f5a8e2b62d5` | 5382240 B |
| Tab5 ELF `m5stack_tab5.elf` | `6ff50523d833773f9bf3c84e1ad359dd812383cc94318ad8da66efe543dec61a` | — |
| Tab5 bootloader | `9408cd988f63c9ccd4e82b0441f1418e082ed3bd883bd4aa78d001748b607a67` | 21664 B |
| Tab5X app `m5stack_tab5.bin` | `458b3a97ad3c0e44d7aa6744739b1f9543fc0b8cf5eb4715e1167f30dba2046a` | 5413776 B |
| Tab5X ELF `m5stack_tab5.elf` | `e532dd10942c9ab1d418e6d320aaae91509a51e9fb0bbf9d149cd2d8c8767f04` | — |
| Tab5X bootloader | `4a39c0a9733d711d4a0f0d116bdb2a1ea9e73e5c1e13e25266f82fea3b0d4cfa` | 22416 B |

`esptool.py image_info` reported valid checksums and validation hashes for both app and
bootloader images. Tab5 app contains `M5Tab5-UserDemo-WiFi` / `From M5Tab5`; Tab5X app
contains `M5Tab5X-UserDemo-WiFi` / `From M5Tab5X`.

## Guard message

The invalid combination still fails at `platforms/tab5/main/CMakeLists.txt:73` and now
points to the board-specific README commands:

```text
Tab5 (ESP32-P4 revision < 3.0) has too little internal RAM for the
ESP-Hosted buffers.  Use the Tab5 build command in README.md for a separate
sdkconfig, or enable 'Prefer SPIRAM for transport buffer allocations' and
set 'L2 cache line size' to 64 Bytes.
```

## Virtual device firmware package

The Tab5 build was packaged as segmented artifacts (bootloader `0x2000`, partition table
`0x8000`, app `0x10000`) and imported as Device Service firmware
`462f8aeff2d777c94f26304cc89cd6411ae481f45b22c8347acaadf7c057518d`.
