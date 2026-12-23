# ESP32-P4 JPEG decoding on Tab5

The original Breezy Island Holiday v4.1.0 firmware reproduced two hardware JPEG timeouts on the base runtime. The candidate completed the two JPEG transactions through the guest's DMA2D TX and RX descriptors. The firmware still reached a Core 1 store fault in the I2C0 receive ISR after the second decode, so application stability remains PARTIAL. [Issue #490](https://github.com/m5agent/m5stack-esp-emulator/issues/490)

## Runtime change

The fork uses the JPEG register map at `0x50086000` and interrupt source 95. Mode, dimensions, sampling and table selection use offsets `0x00–0x34`. DQT, DHT symbol, minimum-code and cumulative-length writes populate the decoder FIFOs. `0x38–0x44` expose RAW, enable, masked status and write-one-to-clear. The codec reads SOS, restart markers, the entropy stream and EOI from linked TX descriptors. DMA2D writes the decoded raster to the 2D RX descriptor and signals successful RX EOF after writeback. Errors return a decoder interrupt or DMA descriptor error.

The model handles a single 8-bit baseline scan with grayscale or YCbCr 4:4:4, 4:2:2 or 4:2:0 sampling. RGB565 and RGB888 use the DMA2D matrix configured by the guest. Chroma expansion is nearest-neighbor. Encoding, progressive and multiple scans, native subsampled output, direct table-window loading and hardware timing are outside the implementation. [ESP32-P4 rev 1.3 TRM, chapter 33](https://documentation.espressif.com/esp32-p4-chip-revision-v1.3_technical_reference_manual_en.pdf) · [ESP-IDF v5.5.4 JPEG driver](https://github.com/espressif/esp-idf/blob/v5.5.4/components/esp_driver_jpeg/jpeg_decode.c)

## Reproduce

Use the 7,152,368-byte merged BIN with SHA-256 `2da1fd989c41f90a0809af52e34a6d64d260c7db09e3d00f8739c2810e615b23`. Pad it with `0xff` from its end to 16 MiB. The resulting flash SHA-256 is `f2101427145c9e17732ff5870835fb2fc6af0db1284f9cea27b26cfd43f2a5ee`. Use the rev 0 ROM ELF with SHA-256 `948f2c7d108d04a9c3a982f9c1c498fb17f2c4a68abc51f87782592034d7ce44`.

```sh
CARGO_BUILD_JOBS=2 cargo test --release -p esp32p4 --test jpeg
CARGO_BUILD_JOBS=2 cargo build --release -p esp32sim --bin esp32sim-p4
target/release/esp32sim-p4 --rom "$ROM" --board m5stack-tab5-auto \
  --flash-image "$FLASH" --flash-mb 16 --psram-mb 32 --console both \
  --max-seconds 12 --timeout 300s --no-reboot --no-dump \
  --debug jpeg,dma2d,i2c --tft-png "$FRAME"
```

The baseline used the same original firmware, ROM, board and memory sizes, a 10-second budget and `--log-periph` for the missing register block. Both halted at the guest's software reset. No device service or physical board was used.

## Results

| Layer | Result | Evidence |
| --- | --- | --- |
| Build and model | PASS | Five P4 bus integration tests cover reset, registers, DMA descriptors, AC and restart decoding, grayscale, YCbCr sampling, RGB565 and IRQ/error signaling. |
| JPEG transactions | PASS | 153,674 and 185,765 bytes from TX, each producing 1,843,200 bytes to DMA2D RX0 and RX EOF. The PPA later consumed the second decoded buffer as its TX source. The candidate recorded zero JPEG timeout or error markers. |
| Application | FAIL | Core 1 Store access fault after successful decode. Same PC as the baseline, `0x4ff03766`. The candidate stopped at 7.295 seconds of emulated time. |
| Display | PASS within observed window | A 720×1280 nonblack DSI frame showed the running cottage scene. See the framebuffer hash and pixel counts in the execution summary. |

Offline disassembly of the original app's IRAM segment shows a word read from `a2+0x1c` immediately before the faulting `sb a4,-1(a5)`. Here `a2=0x500c4000` is I2C0, and the invalid store address is `0x006f4d5f`. The loop matches the short-read branch in `i2c_isr_receive_handler()`. The final trace showed the Sitronix touch device at I2C address `0x55` being polled at register `0x0014` immediately before the fault. The origin of the invalid destination and the behavior on silicon are unverified. [ESP-IDF v5.5.4 I2C master ISR](https://github.com/espressif/esp-idf/blob/v5.5.4/components/esp_driver_i2c/i2c_master.c)

## Remaining checks

Physical Tab5 behavior, matched-ELF symbolization, the origin of the I2C0 destination pointer, application operation after 7.295 seconds and combination with the separate Tab5 display fixes were outside the successful validation. The record retains the failure independently of the decoder PASS. The source change is isolated to the fork feature branch and can be reverted there.
