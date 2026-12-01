# Tab5 Overpass boot and rendering on ESP32-P4

[Issue #345](https://github.com/m5agent/m5stack-esp-emulator/issues/345)
reproduced from Overpass Satellite Tracker 1.0.0, SHA-256
`22796cb81f121d286b2ec2c73134770d72c4379e32b08d24a71f7ae0491c8dfe`. Appending erased Flash bytes to 16 MiB reproduced the
saved execution image `dc91b45f9ad778ab71f3483c130b77f44fc10e75eac1db7804ceacec710f0ccf`. Both used the ESP32-P4 rev 0 ROM
`948f2c7d108d04a9c3a982f9c1c498fb17f2c4a68abc51f87782592034d7ce44`, a Tab5 board, and 32 MiB PSRAM.

## Cause and change

The baseline `bad0596ccbf9581124b4a381e17709cc675e5481` treated legacy Xesppie instruction `0x0e02a03b`
at PC `0x40058b82` as undefined. Espressif GNU as/objdump from
`esp-14.2.0_20260121` with `rv32imafc_zicsr_zifencei_xesppie` resolves it
as `esp.vldbc.32.ip q0,a3,0`. The subsequent word `0x8201223b` is
`esp.vst.128.ip q0,a0,16`. The instrumented discovery build reached
18 distinct supported forms in the application's startup and rendering.
This included unaligned vector composition, signed widening multiply,
saturating arithmetic, shifts, bitwise operations, and lane interleaves.

Fork `f0c9dc2cb9f8aeaa2744c01e1dd859ab5d2937ea` enables the tested legacy decoder on P4 rev 0/1 and
uses per-hart PIE state. When the extension is initially off, the core
reports EXT_ILL.PIE and the guest's existing FreeRTOS handler enables it
and retries. The native execution shares the existing PIE bus accesses
and checks the context load/store path for Q, QACC, UA_STATE, XACC, SAR,
SAR_BYTE and FFT_BIT_WIDTH. Unrelated PIE encodings still trap. The
tests cover the real fault words, signed immediate and lane semantics,
alignment, lazy state, access faults, and the context transfers.

The legacy [ESP32-P4 rev 1.3 TRM §1.7.2](https://documentation.espressif.com/esp32-p4-chip-revision-v1.3_technical_reference_manual_en.pdf)
describes the lazy state and exception. The [ESP32-P4 TRM v1.0 ch. 4](https://documentation.espressif.com/esp32-p4_technical_reference_manual_en.pdf)
defines the operations. Cross-checks used Espressif's assembler and the
[ESP-IDF v5.5.6 FreeRTOS context code](https://github.com/espressif/esp-idf/blob/v5.5.6/components/freertos/FreeRTOS-Kernel/portable/riscv/portasm.S).

## Exact-image validation

| Check | Baseline | Fork head |
| --- | --- | --- |
| Native JIT | 4 reboots in 5 emulated s, black frame | 12 emulated s, 0 reboots, 921,600 non-black pixels |
| Native interpreter | 4 reboots in 5 emulated s, black frame | 12 emulated s, 0 reboots, 921,600 non-black pixels |
| Display | Uniform black | 720×1280 physical framebuffer, title, Earth texture and orbit graphics |
| Staged Device Service | Original issue used this API path | Same normalized Flash SHA, native engine, serial milestones, 1,203 colors in the first qualifying frame and a hash-checked session ZIP |

Run the same command with `--no-jit` for interpreter replay.

```sh
esp32sim --chip p4 --rom esp32p4_rev0_rom.elf --boot rom   --flash-image overpass-padded.bin --board m5stack-tab5 --flash-mb 16   --psram-mb 32 --console both --max-seconds 12 --tft-png screen.png
```

The candidate logs reported the 10,529,984-byte Earth texture mapping and
application speaker startup. The staged Device Service used host source
`5980404495e86d6a4b1d2786cc31542f701e8ff2` plus the exact fork and its service overlay. One CoreS3 hunk needed
updated context after the rebase. The overlay additions and removals
matched the live service patch.
The session was stopped after collecting the evidence ZIP. Its first
qualifying frame arrived 6.83 wall seconds after polling began.

## Exact-head serial gate

| Gate | Result |
| --- | --- |
| Release workspace tests (ignored included, external fixtures excluded) | 2108 pass, 0 fail, 0 ignored |
| Native and WASM Clippy with warnings denied | PASS / PASS |
| S3, C3, C6 and Pocket Tank sentinels | 4/4 with identical serial hashes and instruction counts against the exact fork base |
| CoreS3 archive | 15/15 |
| Cardputer-ADV archive | 11/11 |
| Tab5 in-fork harness | 25 PASS, 1 DOCS_DEFECT, 2 NOT_IN_DOCS, 0 FAIL |

The exact base also includes fork PRs #1 and #2. The release workspace
suite exercised retirement counting, reset observation, stub exclusion,
and the compiled-trap control on the same candidate.

All stages started below 8 on the one-minute load average. A pre-rebase
replay was discarded after Cargo reused a baseline executable. The final
gate cleared the target and built the base and candidate with distinct
binary hashes. The workspace rerun used the fixtures downloaded by the
fork’s CI fetch scripts. The separate Pocket Tank model matched its pinned hash.
The pre-rebase timing run found a higher Pocket Tank candidate median. The
final base and candidate used identical native Cargo flags and ran in alternating
order with matching serial hashes and instruction counts. Median user CPU time
for Pocket Tank was 51.72 seconds for the base and
50.50 seconds for the candidate. The Tab5 C6
WLAN fixture used the preserved firmware and raw `bb_init` address
`0x4208084c` in the stock harness copy instead of resolving a symbol
from a local ELF.

This is a startup and render repair. Networked tracking and physical
hardware validation were not run. The fork branch is the handoff for
integration. A resident rollout was outside this validation.
