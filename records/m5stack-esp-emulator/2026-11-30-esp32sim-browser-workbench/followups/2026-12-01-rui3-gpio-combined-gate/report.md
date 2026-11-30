# CoreS3 RUI3 Module and GPIO Unit browser replay

Chromium ran three official examples on CoreS3 UIFlow2 v2.5.3 workbench
firmware `b9fe8334023c1b1f95e7c51b3a63724e621a6789812083848ed3ea7eaa332d49`.
This virtual-device validation used per-session UART and GPIO paths.

- LoRaWAN 868 RUI3 Module P2P Receive. The guest set the UART2 modem's
  frequency to 868 MHz and spreading factor to 8. A real guest touch
  opened the receive window. Two controlled modem events delivered
  payloads `4137` and `4238`; the guest LCD showed both payloads with
  the fixture's synthetic signal fields. The model refused input before
  the guest opened the window. The detached original reported a
  missing UART module.
- Hall Effect Unit. Presenting the simulated magnet set Port B GPIO8
  low and changed exactly 900 guest pixels from green to red. Removing
  it set the pin high and restored the green frame. The detached core
  refused the input and the captured frame stayed fixed.
- SSR Unit. The original guest toggled Port B GPIO9 and the attached
  output observer read true, false, true, false through four successive
  transitions. The original displays a static frame. The plain board
  had no attached Unit state.

All six sessions closed their Workers. The separate RUI3 Unit constructor
mismatch on v2.5.3 is documented with exact firmware lines and diagnostic
runs. The Module and GPIO receipts validate transport and guest behavior.
Physical RF, sensor thresholds and switched loads are outside the
modeled scenario.

[Exact source hashes, input, guest frames and controller state](evidence.summary.json)

The combined source-built runtime pinned fork `b32657331610c8d91e20f4fa8504fdba5ecd8152`
with WASM SHA-256 `4f2779eb79a887df0bc4dc75d13ef34e5de47a6d6c1efeab9d0fa015db87f41c`.
The host candidate was `4b0c2cf3898812d6aedc97f8e27f4a87acfd6795`.
Chromium also repeated 8Servos, ACSSR RTU, Module LLM, ADV CAP GNSS, and
three paired ADV radio examples. Native coverage included 2,070 workspace tests,
both Clippy targets, four sentinels, CoreS3 15/15, ADV 11/11 and Tab5 with
25 PASS, 1 existing documentation defect and 2 NOT RUN. The host qualified
with 2,605 platform tests (11 skipped), browser contracts and four validators.
The final Pages replay is pending.
