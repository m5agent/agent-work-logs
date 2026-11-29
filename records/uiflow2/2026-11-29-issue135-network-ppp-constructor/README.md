# UIFlow2 #135 `network.PPP(uart)` TypeError: constructor slot lost in the 2.4.3 MicroPython 1.27 update

- Date: `2026-11-29`
- Result: `PARTIAL` (virtual-device validation of the failure and root cause; patched firmware and hardware `NOT RUN`)
- Work type: `issue`
- Issue: [m5stack/uiflow-micropython#135](https://github.com/m5stack/uiflow-micropython/issues/135)
- Source versions:
  - `v2.4.2` @ [5afa2b5d](https://github.com/m5stack/uiflow-micropython/tree/5afa2b5dc038f94b229b4d869bc55b8ce475c29e), MicroPython submodule `f498a16c`
  - `v2.4.3` @ [d30cac84](https://github.com/m5stack/uiflow-micropython/tree/d30cac849afb76cfa144febdc73fbc55c8c796c0), MicroPython submodule `78ff170d` (1.27.0)
  - branch HEAD @ [122954de](https://github.com/m5stack/uiflow-micropython/tree/122954de2a66cc10b0217607475e47859e73454f)
- Environment: macOS arm64; local UIFlow2 source checkout and a virtual AtomS3R on the local Device Service. Tested firmware: official `UIFlow2.0 AtomS3R` V2.5.5, and the cached V2.5.4 reference as a supplementary check.

## Conclusion

The change was not an intentional API change. Release 2.4.3 moved to MicroPython
1.27, whose `modnetwork_globals.h` binds `network.PPP` to the PPP **type** instead
of the factory **function**. M5Stack's local `m5stack/network_ppp.c` renamed its
type to satisfy the new symbol but did not add a `make_new` slot, so the type is
not constructible and `network.PPP(uart)` raises
`TypeError: can't create 'PPP' instances`.

The failure is reproduced on the official V2.5.5 image in a virtual AtomS3R:
`PROBE network.PPP: <class 'PPP'>`, UART initialises, then the constructor raises
before any modem traffic. The same output appears on the V2.5.4 reference. The
proposed fix (a 4-argument `make_new` wrapper plus the slot) applies cleanly to
tag 2.4.3 but has not been built or flashed.

## Key evidence

- Runtime: `evidence/serial-v255-probe.txt` — official V2.5.5 base, full boot and
  REPL log; `TypeError: can't create 'PPP' instances` at `ppp = network.PPP(uart)`.
- Supplementary runtime: `evidence/serial-v254-supplementary.txt` — identical
  failure on the cached V2.5.4 reference.
- Firmware identity: `evidence/firmware-identity.txt` — V2.5.5 merged BIN
  8,384,512 bytes, SHA-256 `7f21a506…6aa7`; normalized flash SHA-256
  `4e5a7e54…c5609`.
- Source boundary: `evidence/source-references.txt` — 2.4.2 submodule
  `f498a16c` binds `esp_network_ppp_make_new_obj`; 2.4.3 submodule `78ff170`
  binds `esp_network_ppp_lwip_type`; upstream type has `make_new`, M5Stack's
  local type at `m5stack/network_ppp.c:403-408` does not.
- Patch: `patches/0001-restore-ppp-constructor.patch` — `git apply --check`
  exit 0 against 2.4.3 (`evidence/patch-check.txt`); no build.
- Probe source: `code/main.py`.

## Files

- `report.md` - full analysis, reproduction, root cause, patch and limits
- `run.json` - structured record
- `evidence/` - serial logs, firmware identity, source references, patch check
- `patches/0001-restore-ppp-constructor.patch` - proposed minimal fix
- `code/main.py` - exact probe submitted to the virtual device

## Uncovered

- Hardware: `NOT RUN`. No physical AtomS3R; this is virtual-device validation.
- Patched firmware build/flash/runtime: `NOT RUN`. The patch is code-level only.
- Exact 2.4.3 and 2.4.2 binaries: `NOT RUN`; the onset is established from the
  tags/submodule diff and the reporter's observations, while the runtime
  reproduction used V2.5.5 and V2.5.4.
- PPP dial, authentication and data transfer: `NOT RUN`; the call fails before
  any modem or PPP traffic.
- Other `network.PPP` methods and PPP modem hardware behaviour: `NOT RUN`.
