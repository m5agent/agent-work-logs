# CoreS3 UART, radio and LabelPlus workbench batch

The fork guest-progress baseline and the new model batch ran separately. Guest results are virtual-device validation. The gates use the known CoreS3 and Cardputer-ADV firmware archives, the pinned ROMs and the same native sentinels and Tab5 inputs.

## Guest-progress baseline compared with 8c428b8b

The prior fork `8c428b8b8971a8f46309b7f405d61a66ec040cc3` passed 2,097 workspace tests. The exact guest-progress merge `bad0596ccbf9581124b4a381e17709cc675e5481` passed 2,100 with zero failures and 35 filtered. The full command included ignored tests and filtered external cases. The earlier PR #2 receipt reported 1,932 passed and 116 ignored. [Fork PR #2](https://github.com/m5agent/esp32sim/pull/2)

Both Clippy lanes, the four paired sentinels, CoreS3 15/15, ADV 11/11 and Tab5 25/1/2 passed on the exact merge. The Tab5 exceptions were the existing Speaker source defect and two unavailable original examples. The WASM build `8d2f98827d5b8120edd7b34e35c81cab6a5370e472eb4c113bec553b96370df7` on manifest `95ef4466de600be76046aadb32835c881e8215730868295fb9928bce5fea0ef2` passed three Cardputer-ADV CAP pairs, three CoreS3 radio pairs and the prior RF433T, Finger and PDM positive and detached checks. No regression was observed in the exercised 8c428b8b cases.

## Attachment batch on the guest-progress baseline

The rebased feature patches have identical diffs. The integration base `f0c9dc2cb9f8aeaa2744c01e1dd859ab5d2937ea` includes the P4 Xesppie fix and passed 2,108 workspace tests on its own gate. [P4 integration receipt](https://github.com/m5agent/agent-work-logs/blob/bea73955ea8a42141c3b0fea4672269286b04eb1/records/m5stack-esp-emulator/2026-12-01-overpass-tab5-xesppie-illegal-instruction/followups/2026-12-01-legacy-xesppie-fix/report.md)

Fork `d1c930adffaa8d94d03856eb0276df17da668002`, host `e5b6919cd993c0a6c1233c59e38842c7ed927d29`, WASM `830bb456126ef7176b2d81a19c5d7332f93067975138464a298e748d1280cdab` and export `029a4cf5929b040f777fbbd4f2f9ba65dfae89b05642c48fcd71455563559ea0` ran the unchanged CoreS3 UIFlow2 v2.5.3 examples on Flash `b9fe8334023c1b1f95e7c51b3a63724e621a6789812083848ed3ea7eaa332d49`.

- MQTT Unit and MQTTPoE Unit received two subscriptions through the isolated 9,600-baud UART1 AT fixture. Each disconnected control timed out at AT startup.
- The unchanged LoRa868 receiver displayed two packets delivered through the SX1276 FIFO and DIO0. The unchanged sender updated its local count while transmitting zero packets. Its loop lacks a send call at line 42. The paired diagnostic source adds only that call and is recorded separately from the original.
- The Weight Unit reported signed ADC conversions clocked over the HX711 interface. The Zigbee Unit and Module configured their isolated UART1 and UART2 peers and sent both the directed and broadcast payloads. The detached controls had no attachment state.
- UHF-RFID inventory returned the simulated EPC. The untouched source used the Reserved bank for the EPC Select mask at line 27, so the modeled tag did not accept its write or read. Changing just the Select bank allowed the same guest to read back the four written bytes. The unchanged source is recorded as a documentation defect.
- LabelPlus fetched its pinned example source, then sent GET /data to the address extracted from that verified source using the restricted in-memory route. The unchanged original displayed three controlled replies and stopped making requests while paused. The detached session rejected peer input and made no controlled request.

The first workspace attempt failed when the shared Cargo cache reused a test executable pointing into a checkout removed during cleanup. The Xtensa decoder corpus tree was identical to the comparator. The exact candidate then repeated the full workspace suite with a fresh build directory. That workspace run passed all 2,112 tests before a mid-run wrapper edit stopped the next step. The final invocation used a stable wrapper and repeated the required gates. Both earlier attempts remain in the receipt. The first two host runs detected missing VM fixture bindings for the serial sensor helper and the LabelPlus identifier. The fixes bind those production exports in the test contexts. The final host reran the full suite and the exact browser export retained the same manifest hash. The native receipt stays bound to the same fork SHA.

The 20 original and control cases all closed their Workers. The same candidate passed 2,112 workspace tests, both Clippy lanes, four sentinels, CoreS3 15/15, ADV 11/11 and Tab5 25/1/2. Both three-pair radio groups passed on the exact export, along with RF433T, Finger, PDM and three earlier NB-IoT pairs. The host suite ran 2,606 tests with 11 skips. Pages and physical hardware were NOT RUN for this candidate.

[Exact gate, source, firmware and framebuffer receipts](evidence.summary.json)
