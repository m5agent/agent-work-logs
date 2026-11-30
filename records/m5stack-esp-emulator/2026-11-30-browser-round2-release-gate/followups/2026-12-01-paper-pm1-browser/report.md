# PaperMono and PaperColor browser qualification

Virtual-device validation on Chrome with the browser runtime built from
[esp32sim 4f6d17de](https://github.com/m5agent/esp32sim/tree/4f6d17deff0c635f9b07bdc2c718221bcde8a0d9),
tag `m5-milestone-backend-complete-20261201`. Rust 1.99.1 built WASM SHA-256
`297a50afd617a42941f19749ed38f054abe2b879d989417c04207ad63979e1af`.
The five vendored glue and license files matched the fork at that commit.

## Paired guest results

| Board | Browser default | Tested virtual-device path |
| --- | --- | --- |
| PaperDIY | esp32sim | Original fixed display and input, composed Run/Interrupt, native refresh and A/B |
| PaperS3 | esp32sim | Original fixed display and input, composed Run/Interrupt, native refresh, GT911 and I2C RTC write, readback and advance |
| PaperMono | esp32sim | Original SSD1677 touch probe, composed editor and native refresh, A/B, BtnPWR, I2C RTC, and seeded 512-byte SDMMC read, write and restoration |
| PaperColor | esp32sim | Original fixed Spectra 6 probe, composed editor and native refresh, A/B/C, BtnPWR, I2C RTC, seeded SPI read, write and restoration, and original Arduino SD, PM1 timer and microphone checks |

PaperMono and PaperColor passed the paired Chrome workbench comparison on both
engines. A plain workbench power press reached the guest
`M5.BtnPWR.wasClicked()` path. The observers established idle state before the
keypress and after release. Both boards passed the same seeded 512-byte
read, write and restore on each engine. PaperMono's composed white/black/white frame
hashes matched. Its original fixed probe showed the same screen layout and
count increment with different RGB565 frame hashes. PaperColor's fixed before
and after hashes matched across engines.

The default-path mixed export recorded 15 required Paper receipts. It includes
four original fixed examples, four composed editor and refresh cases, four
input cases and three RTC cases. The exact firmware, manifest, runner and
frame digests appear in [summary.json](summary.json). Each required Chrome
case observed its runtime Worker and zero Workers after Stop. The original
QEMU-WASM editor, input and fixed cases remain release diagnostics.

## Original PaperColor firmware

- The original `microsd` image `22815044…` automatically displayed both files
  on a seeded FAT32 card. The completed first panel frame had 80,000 pixels each
  of red, black and white. The second had 80,000 each of blue, yellow and white.
  The first attempt sampled before the panel update completed. The replay
  waits for both completed frame patterns and the original serial messages.
- Original `m5pm1-1` and `wakeup-2` each observed `PM1 init ok`, actual Button A,
  the timer-arm message and a second `PM1 init ok` after reboot. The same browser
  guest and original firmware remained in use.
- The public export attaches no Paper SD seed. The separate diagnostic export
  added hash-verified session-copy media through the original SD controller.
  It is ineligible for publication.

## Microphone record and replay

The PaperColor profile exposes the existing browser PCM16 WAV selector.
The Worker accepted the WAV through the modeled board microphone I2S receiver.
The original Arduino recording firmware `29a99397…` was loaded via the public
workbench. The input action held A for about 2.2 guest seconds and released it.
Speaker PCM was observed at the Worker boundary after the guest's actual
recording and replay.

| Stimulus | Replay sample rate | Tone windows | RMS |
| --- | ---: | ---: | ---: |
| 700 Hz, amplitude 0.05 | 44,100 Hz | 19/19 | 2797.95 |
| 1,200 Hz, amplitude 0.20 | 44,100 Hz | 19/19 | 8391.14 |
| No WAV | 44,100 Hz | — | 0 |

Initially the original recorder rendered its first screen while the
microphone selector was unavailable. Enabling the profile capability admitted
WAV transport. When the first replay pressed A after the recorder display
but before the original fixture's 75-second guest schedule, the Worker
acknowledged WAV input and emitted no replay PCM. The successful replay
requires both the renderer criterion and at least 75 virtual guest seconds
before A. It applies the same timing to both tones and the no-WAV control.
Each replay ended with zero runtime Workers. These results cover digital
record and replay. Physical microphone and speaker measurements are NOT RUN.

## Reproduce the default gate

Export the mixed site with the pinned browser source build. Serve it at the
declared `base_path` and set `M5_BROWSER_SITE`, `M5_BROWSER_USE_DEFAULT=1`, and
`PLAYWRIGHT_CHROMIUM_EXECUTABLE_PATH`. Run the production scripts.

```sh
node platform/tests/test_public_esp32sim_board_guest.mjs paperdiy papers3 papermono papercolor
node platform/tests/test_public_esp32sim_paper_guest.mjs
```

The aggregate gate binds both receipts to the exact site manifest, firmware,
WASM and test scripts. The same-fork staging also passed Tab5 stock v2.5.3
and v2.5.4, both CoreS3 Units, three ADV radio pairs, and the StackChan fixed
and eight-pose servo probes. Tab5 stock rev 3 launcher and touch remain NOT RUN
because both stock images select P4 rev 0. Hardware validation is NOT RUN.

## Merge and latest-main recheck

[PR #318](https://github.com/m5agent/m5stack-esp-emulator/pull/318) passed all four required checks on
`8b0468432c919d28e65fa2ee39976932ff18468b` and merged as
`b1783dedb48293ad91c926c1889e41f2c802c9ab`. The branch rebased onto the
catalog update from #317 and regenerated the project snapshot. Its export
manifest `fe7866df874155bd9c61b2dd42a2a1c85a6ed6389ea8483f70057d3fdfef83ff`
passed the same 15 required Paper guest cases and 36 selectors. The local
2,605-test platform suite passed with 11 skips. The pinned WASM digest is unchanged.
