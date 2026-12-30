# esp32sim upstream integration for M5Stack

2026-12-30 · code_change · PASS within the listed checks · virtual-device validation

The [simulator candidate](https://github.com/m5agent/esp32sim/commit/ae609f38055f7944609a2bb8a48d1eac38beb343) brings three groups of changes from [upstream](https://github.com/mikroverk/esp32sim/commit/b198e6ee32924bc052026513141861bb2e470c58) into the M5Stack fork. The [platform change](https://github.com/m5agent/m5stack-esp-emulator/commit/c0c81c8358f75f73b5f824fdd67200d7803a1355) aligns native and browser source pins on the same revision. No service rollout or firmware distribution is included.

* [AtomS3R-CAM #499](https://github.com/m5agent/m5stack-esp-emulator/issues/499) reproduced two LoadProhibited panics on the old native build. The new native and browser builds reached the embedded JPEG classification, GC0308 initialization and the first inference result.
* Classic ESP32 ROM download improved from 898 to 960 successful connections in 960 trials. Three pairs of CPU samples per workload retained instruction counts and stdout on four demos.
* The browser workbench passed 22 checks, including two StackChan paths. No physical hardware or real cloud pairing was exercised.

See the [report](report.md), [structured result](run.json), [CPU and UART replay notes](evidence/cpu.md), [camera comparison](evidence/camera.json), [UART inputs](evidence/rx.json), [browser observations](evidence/browser.json) and [benchmark samples](evidence/bench.json). Use the linked source commits for the patches and test harnesses.
