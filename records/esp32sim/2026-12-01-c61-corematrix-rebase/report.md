# CoreMatrix C158 rebase gate

The coordinator requested a fast-forwardable CoreMatrix branch after the OLED Units changes landed. The three CoreMatrix patches were rebased from `3d857cc26a2a85086a7a595c00036a016c7db28e` onto `37fc7b5f74a6d7f613f268c0b0a8129a8987ee74`. Git range-diff matched the three patches. The serial qualification used the rebased commit `3d84a44a70543157ef7cdcff8963b2d3df3b2a96`. The fork advanced `m5/main` to that commit and published the `m5-milestone-c61-corematrix-20261201` tag. The Device Service runtime lock points to this tag and checks the exact commit after checkout. [Fork commit](https://github.com/m5agent/esp32sim/commit/3d84a44a70543157ef7cdcff8963b2d3df3b2a96) · [Prior qualification](../2026-12-01-c61-corematrix/report.md)

## Virtual-device validation

| Gate | Result |
| --- | --- |
| Release workspace with ROMs | 2084 passed, 0 failed, 35 external-fixture cases filtered |
| Native and WASM Clippy | Both passed |
| CoreMatrix native and Device Service | Stock boot, USB REPL, 216-byte TX, display and overlapping buttons passed. HP I²C, PSRAM read/write, PM1 timer and power-key restart, BMI270 motion wake, microSD and buzzer reproduced |
| Chromium and WASM | Both Chromium lanes matched all 11 RGB565 frames, including the 38-pixel quickstart. Both had zero live Workers after stop. Arduino display, battery and power timer ran through the esp32sim WASM ABI |
| QEMU-WASM Arduino comparison | The same display and battery images again stopped at Quad PSRAM initialization on the QEMU profile |
| Native sentinels | All four matched baseline serial bytes and instruction counts |
| CoreS3 and Cardputer ADV | 15/15 and 11/11 |
| Tab5 | 25 passes, one documentation defect, two cases without published sketches |
| NanoC6 | 16/16, including Thread and Zigbee pairs |
| Nesso N1 | 12 passes, one documentation defect. Rebuilt LoRa pair delivered all 14 payloads in order and zero in isolation |
| Host | 2606 Python tests ran with 11 skips and zero failures. Node contracts, four validators and PR scope passed |

The host gate ran on `6115527e01f228d80c148845c701baad01aded58`. [Host PR #335](https://github.com/m5agent/m5stack-esp-emulator/pull/335)

The browser harness initially rejected a symlinked output path and then found that the fresh host checkout had no ignored output parent. Both attempts stopped before guest launch. The successful rerun used the same source-built WASM after resolving the real path and creating the parent directory.

Use the original qualification recipe and replace the fork commit with the exact revision above. Run each gate in sequence. The receipt binds the native and WASM artifacts, ROM and firmware hashes, frame sequence, controller readings, paired radio payloads and service cleanup to the rebased revision. Physical hardware, the Wi-Fi data plane, browser hard reset and a Pages deployment were outside this qualification. [Qualification receipt](evidence/qualification-summary.json)

## Host merge

The coordinator merged host head `a19d3a17859cf330053a065754e2276d873dcaf3` into `main` at `196e944c1cee43e74e8b607eb3add3dd9491b003` after both hosted checks passed. The merged runtime lock pins esp32sim `3d84a44a70543157ef7cdcff8963b2d3df3b2a96`. Pages dispatch and Device Service cutover are tracked separately. [PR #335](https://github.com/m5agent/m5stack-esp-emulator/pull/335) · [Merge commit](https://github.com/m5agent/m5stack-esp-emulator/commit/196e944c1cee43e74e8b607eb3add3dd9491b003)
