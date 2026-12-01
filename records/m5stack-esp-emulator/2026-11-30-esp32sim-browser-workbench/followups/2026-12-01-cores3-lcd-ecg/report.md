# CoreS3 LCD Unit and ECG Module documentation examples

Two unchanged UIFlow2 originals and their detached controls passed in the browser workbench. Four earlier display originals and four earlier UART originals passed with their eight detached controls on the same export. All 20 Workers closed. This is virtual-device validation.

Host `57e7868ab1e90efd3e2fac17a407f5a0e5997da2`, fork `81c5006cf3f58cdc5530513479668f45b3dfe6fa`, WASM `16b9d3a966a83b059a294a6a5fb97654fc19cdb71f1d060bb85468e5aab214af`, manifest `8b710246d2c4377d123fa7f722b3271fd7e914a1c4721a7303ffebde2fef0e35` and CoreS3 UIFlow2 v2.5.3 Flash `b9fe8334023c1b1f95e7c51b3a63724e621a6789812083848ed3ea7eaa332d49`.

- LCD used the real Port A I²C path at `0x3e`. The unchanged example sent 2036 bus bytes and read 11 bytes. Its modeled 135×240 RGB565 panel drew LCD in the expected position. The detached original reported LCD Unit init failed, and the guest scan omitted the address.
- ECG consumed two 88-byte synthetic batches through UART1 RX GPIO7 at 115,200 baud. The unchanged guest drew two waveforms and reported 72 BPM and 105 BPM on its display. Interrupt returned the editor to the ready state. The detached session rejected the sample and had no fixture state.

The first LCD candidate's workbench startup used the old variable name after generalizing the panel code. The corrected build passed the original and all four older display pairs. An initial ECG test sampled the second frame before the label updated. The subsequent check waited for the second label's pixels and confirmed 105 by OCR.

The fork passed 2,094 workspace tests, both Clippy lanes, four sentinels, CoreS3 15/15 and ADV 11/11. Tab5 recorded 25 passes, its existing Speaker source error and two absent original sketches. The host ran 2,606 tests with 11 skips and passed four validators, Node contracts and scope checks.

Cardputer ADV GPIO38 also passed on this export. The three backlight states produced 32,400, 0 and 32,400 lit pixels. The first and restored frames matched, and the Worker closed.

Physical LCD properties, ECG measurements and the hosted replay were NOT RUN. [Firmware, original source, controller and framebuffer receipts](evidence.summary.json)
