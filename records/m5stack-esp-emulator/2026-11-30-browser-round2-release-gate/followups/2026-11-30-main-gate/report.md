# Exact main local gate

Browser-WASM virtual-device validation for production merge `ed2db6c9f12716bc15d3f9f57e869f671588e480`. Local manifest SHA-256 `3add2e2dd7542f98aa1173f561bab9cc74ccf8e713a4de12128d65ceb20cff85`. [PR #296](https://github.com/m5agent/m5stack-esp-emulator/pull/296)

| Lane | PASS | FAIL | NOT RUN |
| --- | ---: | ---: | ---: |
| Required defaults | 44 | 0 | 0 |
| Frozen QEMU-WASM diagnostics | 43 | 1 | 0 |

All 88 cases ran, including all 19 previously skipped rows. The Cardputer fixed QEMU-WASM diagnostic recorded a Core 1 `LoadStorePIFAddrError` before its ready marker. Its esp32sim stock and fixed input cases passed. StopWatch's required editor had 65 passing checks, including zero mismatched visible pixels and zero remaining Workers. PaperDIY reached a new guest-ready marker after reset and passed on the same QEMU-WASM profile.

The later StopWatch stock investigation identified a bad readiness predicate in the earlier diagnostic. Both stock images reached Home without the serial marker that test expected. The I2C handle warning was nonfatal. The current release keeps its qualified QEMU default. The next-release PR will use the rendered-stock predicate and move the required case to esp32sim. [Corrected StopWatch evidence](https://github.com/m5agent/agent-work-logs/blob/4e90bfcfd9e35781295aea034871e9b20cdb7b8e/records/m5stack-esp-emulator/2026-11-30-browser-round2-release-gate/followups/2026-11-30-stopwatch-stock-readiness/report.md)

The [gate summary](gate-summary.json) binds each row to its report digest and firmware or runner identity. The standard [main production run](https://github.com/m5agent/m5stack-esp-emulator/actions/runs/46360148857) is still running its aggregate gate. HTTPS publication and live guest checks are pending.
