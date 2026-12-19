# UIFlow2 #137 `network.PPP.active(False)` hangs when the PPP worker task exists

- Date: `2026-12-19`
- Result: `PARTIAL` (virtual-device validation of the hang and control experiment; physical modem/LTE and connected-state `NOT RUN`)
- Work type: `issue`
- Issue: [m5stack/uiflow-micropython#137](https://github.com/m5stack/uiflow-micropython/issues/137)
- Source version: `2.5.6` @ [2f47686](https://github.com/m5stack/uiflow-micropython/tree/2f4768698a5981dba838f44f300ba07f620c3da2), MicroPython submodule `78ff170d`
- Environment: macOS arm64; local Device Service, virtual AtomS3R (`atoms3r` profile, `esp32sim` backend); official `UIFlow2.0 AtomS3R` V2.5.6 merged image.

## Conclusion

The hang is reproduced on the official V2.5.6 firmware in a virtual AtomS3R.
For a UART configured with `timeout=10`, `ppp.active(False)` does not return
after `ppp.connect()` has created the PPP worker task; no further serial output
appeared for more than 24 seconds. In the same script, `ppp.active(False)` on an
unconnected PPP instance returned immediately (0 ms).

A control run on a second virtual AtomS3R with the same firmware and
`timeout=0` returned from `ppp.active(False)` after 4019 ms and printed DONE.
The difference isolates the hang to the PPP worker task's UART stream access
and the MicroPython GIL state while `ppp_active()` is waiting.

## Key evidence

- Runtime (hang): `evidence/serial-v256-timeout10-probe.txt` — serial stops at
  `PROBE ppp2 calling active(False)`; session program stayed running at the
  24-second check.
- Runtime (control): `evidence/serial-v256-timeout0-control.txt` — same path with
  UART `timeout=0`; `active(False)` returned after 4019 ms and printed DONE.
- Timeline: `evidence/observation-timeline.txt` — exact serial markers and timing.
- Firmware identity: `evidence/firmware-identity.txt` — official V2.5.6 merged BIN
  SHA-256 `db24657b…99b9`, normalized image `8059802f…df15`, composed runtime
  `3aacd596…01b9`.
- Source references: `evidence/source-references.txt` — `network_ppp.c` shutdown
  loops and `machine_uart.c` GIL read path at the exact 2.5.6 submodule commit.
- Probe source: `code/main.py`; control source: `code/control.py`.

## Files

- `report.md` — full analysis, root-cause reasoning and limits
- `run.json` — structured record
- `evidence/` — serial logs, session summaries, firmware identity, source references
- `code/` — exact probe and control programs submitted to the virtual device

## Uncovered

- Physical AtomS3R, SIM7080G/Unit CatM, LTE attach, PAP authentication and
  connected PPP data state: `NOT RUN` (the virtual device does not model the
  modem or LTE peer).
- Full successful PPP connection and HTTPS/MQTT interoperability in the
  virtual device: `NOT RUN`; the hang is reproduced with the PPP worker task
  created by `ppp.connect()` without a modem.
- Patched firmware or source change verification: `NOT RUN`; no upstream change
  was made.
