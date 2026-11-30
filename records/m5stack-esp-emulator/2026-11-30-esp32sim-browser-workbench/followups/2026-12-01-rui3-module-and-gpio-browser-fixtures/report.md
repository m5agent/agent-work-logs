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
