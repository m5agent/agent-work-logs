# CoreS3 Port A and M-Bus motor examples

The exact host `725833c3e6302dc6371df8158b55df92bce8cd03` and fork `be9e6254d75ba0c3977092b92299cede0eb16b01` ran four unchanged CoreS3 UIFlow2 v2.5.3 originals through browser-WASM. Workbench Flash `b9fe8334023c1b1f95e7c51b3a63724e621a6789812083848ed3ea7eaa332d49`, WASM `43906f0518871a3a7001b02dbc26fd8a1333687a15ab07952cbec5b3577c98de` and local manifest `9a19892a39ea6121571c7b17c474d4f9fd99b6e894a6c8519669d24e53ebfcee`. Four detached original controls and all eight Worker shutdowns passed.

- BLDC Driver at Port A `0x65` wrote PWM 500 and ramped its target from 20 to 300 RPM while changing mode 0 to 1. The guest drew separate ramp and closed-loop frames.
- HBridge at Port A `0x20` held 1,000 Hz and changed direction 0, 2, 1. The guest redrew its speed and restarted the duty ramp after each reversal. Polling missed the brief zero-duty write in the first run. The retry observed the sustained restarted ramp on the same runtime.
- The M-Bus DC Motor at `0x56` delivered signed encoder steps 1,234 and −456 over reads of the controller registers. The guest's commands and displayed counters changed.
- The M-Bus Fan at `0x18` changed from 1,530 RPM and 51 Hz to 2,340 RPM and 78 Hz. Guest touch switched it off, read back zero and restored the sampled readings when switched back on.

Six ByteSwitch, Step16 and NCIR2 regressions and six NB-IoT regressions passed on the same browser runtime. The fork passed 2,090 release workspace tests, both Clippy lanes, four sentinels, CoreS3 15/15 and ADV 11/11. Tab5 recorded 25 PASS, the existing Speaker source defect and two cases with no original sketch. The host ran 2,606 platform tests with 11 skips and passed the four validators, Node contracts and scope checks.

This virtual-device validation covers register commands, injected samples and guest-visible results. Hosted Pages and physical motor behavior were NOT RUN. [Exact sources, firmware, frames and controller receipts](evidence.summary.json)
