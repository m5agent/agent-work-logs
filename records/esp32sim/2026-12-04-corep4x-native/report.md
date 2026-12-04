# Core P4X native bring-up

## Scope

SKU C157, ESP32-P4 rev3, native esp32sim, 16 MiB Flash and 32 MiB PSRAM. The
validated code is in [esp32sim f0c2b85d2dc958ceda3e5a370b20114732a5e37f](https://github.com/m5agent/esp32sim/tree/f0c2b85d2dc958ceda3e5a370b20114732a5e37f).
The case manifests and rebuild recipe are in the [firmware archive 0beedf1f845517e1864740e8c2ac446648578dd3](https://github.com/m5agent/m5stack-firmware-archive/tree/0beedf1f845517e1864740e8c2ac446648578dd3/devices/corep4x).

## CPU control

ESP-IDF v6.1 at `fff9895c82d744c7237be8847347bdd1b07c6643` built
`examples/get-started/hello_world` with `esp_psram` added to
`main/CMakeLists.txt`'s private requirements. Defaults enabled rev 3.0
minimum, 16 MiB Flash, SPIRAM, 200 MHz SPIRAM and the SPI SRAM memory test.
The SDK kept both FreeRTOS cores enabled.

```sh
"$ESP32SIM_P4" --boot rom --rom "$ESP32SIM_ROM_DIR/esp32p4_rev300_rom.elf" \
  --flash-mb 16 --psram-mb 32 --bootloader build/bootloader/bootloader.bin \
  --ptable build/partition_table/partition-table.bin --app build/hello_world.bin \
  --max-seconds 4
```

The image printed `Found 32MB PSRAM device`, `SPI SRAM memory test OK`,
`Hello world!` and chip revision v3.1. Core 0 executed 1,440,000,000
instructions, core 1 executed 1,428,675,840, and the base CLI halted with
zero exceptions at four emulated seconds. This virtual memory test does
not measure hardware PSRAM timing.

## Board runs and first blockers

The virtual board routes GPIO 11/9 to the actual emulated GPIO
software-I²C path and both pin-selected hardware I²C controllers. It
routes ST7102 updates through the DSI bridge and DW-DMA. The Arduino
display input prints `display: 480 x 480`. The single-touch run logs a
click at (160,230), then the post-drag frame shows a released marker at
(270,240). Multi-touch delivers guest-reported contact counts 1, 2, 2, 1,
0, and moving the first point to (190,250) preserves the second at
(310,260). All passed Arduino cases auto-detect board 31
and stop cleanly after six virtual seconds.

The initial UserDemo I²C scan passed through HP I²C0 and found the PM1,
IOE1, RTC, IMU and both audio codecs. UserDemo first rejected IOE1 revision
A because it requires W. It then exposed the one-based pin labels in
the expander header and the open-drain pull-ups on reset outputs. With
revision W and the corrected pin mapping, it initialized CST3530 and
reached LVGL, which waited on PPA fill completion.

The function/register trace showed the PPA fill handing 460,800 bytes to
DMA2D RX2 through descriptor `0x4ff57740`. The rev3 interrupt source
number is 133 and its per-core matrix map is at offset `0x214`, as
specified in ESP-IDF v6.1. Routing that completion let the original
UserDemo attach its LVGL touch device and start the UI. The final guest
ran ten seconds, sent the completion on core 1, displayed the startup
artwork and handled a touch press/release at (400,343) to close the USB PHY
eFuse failure dialog. The identical no-input firmware run retained the
dialog. Ethernet initialization reported an out-of-scope MAC failure.

## Limits

The IMU register endpoint supports identification and control storage.
The official IMU example reported `IMU enabled: no` without periodic
sensor-ready samples. No passing IMU image is included. Ethernet,
the optional C6 radio sidecar, USB host, USB PHY eFuse programming, CSI,
JPEG, SPI microSD and audio PCM behavior remain outside the validated
board scope. No physical hardware, browser guest, or live service ran.

The base and candidate follow the repository's dense Rust style.
Workspace rustfmt reports existing formatting differences, including
unchanged `cli/examples/uart_echo.rs`.

## Closeout checks

- Native and wasm32 Clippy passed with `-D warnings`. The native command
  emitted Cargo's manifest warning for an unused wasm JIT dependency.
- The workspace release suite passed 2,179 tests with zero failures and
  35 filtered out. The wasm32 release build passed.
- The archive verifier checked 2,732 files and 364 case manifests.
  The fresh LFS readback verified the 49 indexed files in the new scope.
- Three alternating runs per base/candidate pair retained identical
  guest instruction counts and console hashes on both P4 revisions.
  Median host user CPU time was 2.86026 s to 3.13005 s on rev3 and
  2.71504 s to 2.96726 s on rev1. The source of the increase was
  not isolated. [Paired measurements](evidence/hello-comparison.json)
