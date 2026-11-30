# PaperDIY and PaperS3 browser defaults

Virtual-device validation on Chrome with the exact composed UIFlow2 images, fixed
probes and the esp32sim fork `7993285e7b82884b1d3f1bc75da2ff2962bc743f`.
The locally staged export had manifest
`5ca553ec8546f1b4df84bf0f097cd85ee038011fdff0b4f4f1f57bd8c4cbd55e` and esp32sim WASM
`c7281502fcdd6bc34e14f05d2459da1f9d9b4c215b3a48a125dc0448377a22eb`.
The automatic browser default passed the seven required cases below.
[Exact hashes, browser receipts and comparison outcomes](summary.json).

| Board | Browser default in this change | Fixed probe | Composed workbench |
| --- | --- | --- | --- |
| PaperDIY | esp32sim | PASS, original screen/input `c89a5d10…` | PASS, full editor with UTF-8, import, errors, interrupt/rerun, EPD white/black/white and A/B press/release on `f2b52d72…` |
| PaperS3 | esp32sim | PASS, original screen/input `9b72f589…` | PASS, full editor and EPD refresh, GT911 press/release at (270,400), and BM8563-compatible I2C RTC write/read/advance on `4eb25cbc…` |
| PaperMono | QEMU-WASM | PASS on both engines `2b731175…` | esp32sim editor, refresh, A/B and RTC PASS on `f03a6fcc…`; guest PM1 observer saw idle heartbeats without a power-key event. QEMU original editor, input and fixed tests passed. |
| PaperColor | QEMU-WASM | PASS on both engines `2ecc41a9…` | esp32sim editor, Spectra 6 refresh, A/B/C and RTC PASS on `c4486aba…`; guest PM1 observer saw idle heartbeats without a power-key event. QEMU original editor, input and fixed tests passed. |

Every required receipt recorded one runtime Worker, zero after Stop and exact
firmware identity. The frame probes observed native 540 × 960 samples
white→black→white and distinct frame hashes. RTC success includes clock advancement after
register readback. The workbench now dispatches one plain power
press by profile, with release consumed locally. The existing fork WASM passes a
duration into its power-key handler. PaperMono and PaperColor's PM1 handlers
accept a bare call, so their required cases stay on QEMU-WASM pending the fork
fix and guest replay.

## Prepared release replay

The same-source prepared replay of
[production run 46433592737](https://github.com/m5agent/m5stack-esp-emulator/actions/runs/46433592737)
completed 99/99 cases. Required results were 46 PASS and two FAIL. All 51
diagnostics passed, with zero NOT RUN overall. Both required failures were
PaperDIY in QEMU-WASM. Its editor took an early Core 1 BREAK and rebooted before
the ready marker. The first-console assertion then failed after editor operations
ran in epoch 2. Its fixed probe panicked before ready. First-run GitHub macOS
runner capacity left the Xtensa build unstarted. The prepared export is
ineligible for publication.

On the same export PaperS3 passed the original three QEMU-WASM cases, and
PaperDIY passed the original input case. An independent QEMU replay also
completed editor Run/Interrupt and native refresh for all four Paper profiles.
It had input and RTC timeouts on some boards after earlier probe failures.
The complete original gates remained the input baseline.

## SD and qualification limits

The public release exports no Paper SD seed on either engine. The separately
seeded diagnostic requested a 512-byte read/write/readback and restored its
original block. Both engines passed PaperMono SDMMC. PaperColor passed in QEMU
and returned false at the initial SPI block read on esp32sim. esp32sim also
returned false at the initial SPI read on PaperDIY and PaperS3. The QEMU seeded
runs on those two boards timed out before guest editor readiness, so their SD
comparison remains incomplete. These results concern the experimental seeded
export. The normal public workbench does not attach those seeds. Hardware
validation and physical panel timing are NOT RUN.

## Reproduce

Serve the mixed static export at its configured base path. Set
`M5_BROWSER_SITE`, `M5_BROWSER_USE_DEFAULT=1` and the system Chrome executable
in `PLAYWRIGHT_CHROMIUM_EXECUTABLE_PATH`. Run:

```sh
node platform/tests/test_public_esp32sim_board_guest.mjs paperdiy papers3
node platform/tests/test_public_esp32sim_paper_guest.mjs
```

Run the aggregate with these source-bound receipts in
`M5_ESP32SIM_BOARD_EVIDENCE` and `M5_ESP32SIM_PAPER_EVIDENCE`. The release
workflow uses all devices and preserves results from the frozen QEMU-WASM
diagnostic cases.

## Merge and recheck

[PR #315](https://github.com/m5agent/m5stack-esp-emulator/pull/315) merged to main as
`9330ffe77ab1ce4fc9e5faf4d99aaba7d8875352` after all four checks passed.
The first CI pass exposed the project status page length limit. The follow-up
condensed the documentation and left the browser code and receipt unchanged.
The complete 2,601-test platform suite on the supported Node version passed,
with 11 skips. The staged Paper-only aggregate recorded all thirteen cases,
seven required and six QEMU-WASM diagnostics, as PASS.

## StickC Plus2 and AtomS3R

The pinned fixed probes passed on both engines on the same export and closed
all Workers. StickC Plus2 had matching initial 135 × 240 RGB565 frames,
with different post-input frame hashes. AtomS3R had different initial and
post-input 128 × 128 hashes. Both remain QEMU-WASM defaults pending a
matched rendered-output comparison. These are fixed-probe results.
