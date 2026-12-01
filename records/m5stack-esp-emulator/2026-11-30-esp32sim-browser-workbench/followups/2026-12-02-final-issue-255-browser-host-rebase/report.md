# Final #255 browser host rebase and validation

Browser host `39e1f8f5fa024f2c079a82d7306be4f59c33aad1` was rebased onto `e9a7ad494d1f1c30ee3860bc6978c1ad7a675b3e` after #360. The browser and Device Service lock files both pin esp32sim `c51955bc06e123b98a371208e12598a0152354ac`. The generated project snapshot was regenerated from the rebased tree.

The complete exported manifest SHA-256 was `52abd9dcbc63969ae89ee0952b840e84c8acf8e9d9efcd20fdf97adf2cb6ad08`, byte-for-byte identical to the export used by the guest gate. It binds esp32sim WASM `cc0bdf4c2dd41e78a1b0bd5453077131e275da91105476107cc5cb30925af158` and the restricted TLS fixture WASM `5eef239698ee9012d3289d3e5e8121cf394d08a52ba9310e856add16bbba93aa`. Virtual-device validation on this export covered nine original CoreS3 examples with attached and detached or pairing-isolation checks, plus all six existing radio pairs. [Exact guest gate and reproduction](https://github.com/m5agent/agent-work-logs/blob/ef2369a0a2673167fa3b40a5477a3d84e906af89/records/m5stack-esp-emulator/2026-11-30-esp32sim-browser-workbench/followups/2026-12-02-final-issue-255-fixtures-gate/report.md)

The rebased host suite ran 2,620 tests with 11 skips. The four validators, Node contracts, diff and PR scope checks passed. Production Pages and physical hardware are pending. [Source and export hashes](evidence.summary.json)
