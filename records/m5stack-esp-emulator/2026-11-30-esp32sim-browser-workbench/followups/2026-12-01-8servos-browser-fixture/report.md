# CoreS3 Unit 8Servos through the Port A controller

Virtual-device validation ran both original Unit 8Servos Python sources
in Chromium on the CoreS3 UIFlow2 v2.5.3 workbench firmware
`b9fe8334023c1b1f95e7c51b3a63724e621a6789812083848ed3ea7eaa332d49`.
The candidate used the `m5stack-cores3+8servos` profile and source-built
WASM `669dcb4b9dec74e6ecfa86836d657b3203df35783805cb7ca388b5603499e8b6`.

The guest used I²C0 on SDA GPIO2, SCL GPIO1 and addressed the modeled
Unit at 0x25. The original Servo example set channels 3 and 7 to mode 3,
then both angle registers to 45° and 150°. The original RGB example set
channel 0 to mode 4, then wrote `#ff0000`, `#33ff33` and `#3366ff`.
The workbench readout came from the same registers. The two originals
displayed the static `8Servos Unit` label on the guest LCD.

The plain CoreS3 negative controls ran the same verified source and
reported `UnitError: 8 Servos unit maybe not connect`. They had no Unit
state data. Both positives and both negatives closed their browser Workers.
The validated path covers the I²C register behavior for these examples.
Electrical output waveforms and physical motion were outside this run.

In the browser, start each 8Servos preset, use the original example loader
and select Run. Observe the guest label and the channel outputs. Repeat
in a fresh generic CoreS3 session for the empty bus case.
[Source hashes and virtual device receipts](evidence.summary.json)
