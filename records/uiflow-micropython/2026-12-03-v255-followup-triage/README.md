# UIFlow2 v2.5.5 follow-up triage

- Date: 2026-12-03
- Result: PARTIAL (findings resolved for triage, documentation MR pending)
- Work type: issue
- Source: UIFlow2 v2.5.5 at `97baf1c557068ced639f902f187b5c79b6df7118`, master at `a61a29409f09f1f4bebae05e15c4bd6dcc4956b6`
- Environment: Stock UIFlow2 in esp32sim campaign sessions. Independent source review used the pinned revisions and 182 issue descriptions.

## Findings

1. AtomS3 and AtomS3R return zero from `M5.Led.getCount()`. Their raw RMT and LP5562 controls work in the campaign evidence. The pinned M5Unified LED registration is separate from the Python `hardware.RGB()` constructor in #177. Filed #183.
2. Absent address 0x50 produces NACK bit 10 and `OSError(259)`. UIFlow `m5stack/machine_i2c.c:255–282,358–367` passes ESP-IDF errors through in cases where upstream probes for an address. Filed #184.
3. CAM and M12 reported board ID 144 and read GPIO41 transitions for a 600 ms input. BtnA remained idle. The pinned M5Unified board case is missing from GPIO41 setup and sampling. Filed #185.
4. The StickS3 probe rejected `sample_rate=8000` and accepted `rate=8000`. Corrected the source and generated reference in !597.
5. The StickS3 probe registered and removed `WAS_SINGLE_CLICKED`. Added it to the source and generated reference in !597. #127 tracks related button coverage and update-order guidance.

## Evidence and limits

- [Atom virtual-device validation](https://github.com/m5agent/agent-work-logs/blob/dfee1f7f35be258009b8e1eb0c287e2d6ff629af/records/m5stack-esp-emulator/2026-12-03-uiflow-atom-peripheral-followup/report.md)
- [M5Unified board setup and sampling](https://github.com/m5stack/M5Unified/blob/e9a8e8985e4c8e45b207d576b9405a419dbcd177/src/M5Unified.inl)
- [Upstream MicroPython ESP32 I2C implementation](https://github.com/micropython/micropython/blob/78ff170de9e32c79db6e64d3e33d2bd60002bdcd/ports/esp32/machine_i2c.c)
- NOT RUN: new device sessions, physical validation, and single-click callback delivery. Prior campaign results were checked against source.
- FAIL: GitLab rejected the documentation pipeline configuration because a firmware job name exceeds 255 characters. The documentation commit changes four reference files and passes Git whitespace checks.

See [report.md](report.md) and [run.json](run.json).
