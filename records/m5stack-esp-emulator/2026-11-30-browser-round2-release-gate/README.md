# ESP Emulator Pages round 2 browser gate

Date 2026-11-30. Result PARTIAL. Work type code change. Chrome on macOS exercised isolated browser-WASM exports with hash-bound firmware. Scope covers the browser gate, its default routes and publication readiness.

All 19 skipped QEMU-WASM cases ran. Eighteen passed and the AtomS3 Lite diagnostic recorded a guest panic. The full gate on the final shared fork and its Pages deployment are in progress.

[Report and device table](report.md) · [Structured record](run.json) · [QEMU evidence](evidence/qemu-fixed-tail-summary.json) · [esp32sim evidence](evidence/esp32sim-guest-summary.json) · [Engine comparisons](evidence/paired-engine-summary.json)

[StopWatch stock readiness follow-up](followups/2026-11-30-stopwatch-stock-readiness/README.md).
