# UIFlow2 #137: `network.PPP.active(False)` hangs when the PPP worker task is active

## Issue

[m5stack/uiflow-micropython#137](https://github.com/m5stack/uiflow-micropython/issues/137),
opened 2026-12-18 by `abarth500`.

On an AtomS3R with a physical SIM7080G modem (Unit CatM, UART1, 57600 bps),
official UIFlow2 V2.5.6 establishes PPP, DNS/TLS/HTTPS and MQTT-over-WSS, but
`ppp.active(False)` does not return after a successful connection; direct
`ppp.deinit()` on a connected instance also hangs for more than 130 seconds.
The reporter noted that `PPP_CLOSE_TIMEOUT_MS` is 4000 ms in
`m5stack/network_ppp.c` but the observed wait far exceeds the timeout.

## Reproduction

- Device: virtual AtomS3R (`atoms3r` profile) from the local Device Service,
  `esp32sim` runtime. No physical AtomS3R or SIM7080 modem was used.
- Firmware: official `UIFlow2.0 AtomS3R` V2.5.6 merged BIN from the 2.5.6
  GitHub release (`uiflow-2f47686-esp32s3-spiram-8mb-atoms3r-v2.5.6-20261218.bin`,
  8,384,512 bytes, SHA-256 `db24657b3dc798e9650c4347c27bc2820501f108f14739e47b63c5ded17199b9`),
  padded by the service to 8 MiB (normalized SHA-256
  `8059802fbee13440c76e3a97cf284b673481c51f93aa223fa820fe3348f1df15`) and
  composed with the service's UIFlow2 live UART-REPL bootstrap (`boot.py`,
  `main.py=pass`), giving runtime image SHA-256
  `3aacd59688cc45ce5d1a7caeb32e25f1debfc2b98f27629b1e39eefaf2c101b9`.
- Guest banner: `MicroPython v1.27.0-dirty on 2026-12-18; M5STACK AtomS3R with
  ESP32-S3-PICO-1`; serial REPL ready marker `M5EMU_UART_REPL_READY`.
- Program: `code/main.py`, submitted to the guest UART REPL. It first creates
  an unconnected PPP object and calls `active(True)` then `active(False)`; then
  creates a second PPP object on the same UART, calls `active(True)`,
  `connect(authmode=AUTH_PAP, username="sora", password="sora")` (no modem is
  present, so no connection is expected), waits 1 second, and calls
  `active(False)`. UART settings match the reporter's: `UART(1, baudrate=57600,
  tx=Pin(38), rx=Pin(39), bits=8, parity=None, stop=1, rxbuf=8192, timeout=10)`.

Observed serial (`evidence/serial-v256-timeout10-probe.txt`):

```text
PROBE uart initialized
PROBE ppp created <class 'PPP'>
PROBE unconnected active(True): True
PROBE unconnected active(False): False ms 0
PROBE unconnected deinit ok
PROBE ppp2 created
PROBE ppp2 active(True): True
PROBE ppp2 connect() returned
PROBE ppp2 isconnected: False
PROBE ppp2 calling active(False)
```

No further serial bytes arrived for more than 20 seconds (checked at 2 s and
24 s after submission; session serial count remained 1584 bytes, `next_offset`
1584). The API program state was still `running` at the 24-second check; the
session was then stopped manually. `ppp.connect()` returned even without a
modem, so the PPP worker task existed; the earlier unconnected `active(False)`
in the same script returned in 0 ms, establishing that the hang requires the
worker task.

### Control experiment (`timeout=0`)

On a second virtual AtomS3R session with the same official V2.5.6 base and
runtime image, the same probe was run with UART `timeout=0` instead of `10`
(`code/control.py`). Observed serial
(`evidence/serial-v256-timeout0-control.txt`):

```text
CTRL uart timeout=0
CTRL active(True): True
CTRL connect returned
CTRL calling active(False)
CTRL active(False) returned: False ms 4019
CTRL deinit returned
CTRL done
__M5_EXEC_c6f41213095546a7ad6fd7e930e64915__:DONE
```

The timeout=0 control returns at the 4000 ms `PPP_CLOSE_TIMEOUT_MS` bound and
completes the script.

## Root-cause analysis

The bounded waits in `ppp_active()` cannot by themselves produce a 20+ second
hang: the clean-close wait and the task-shutdown wait are each capped at
`PPP_CLOSE_TIMEOUT_MS` (4000 ms) at
[`m5stack/network_ppp.c:260-273`](https://github.com/m5stack/uiflow-micropython/blob/2.5.6/m5stack/network_ppp.c#L260-L273).
The timeout=0 control returning after 4019 ms confirms the loop bound is active
when the worker's UART path does not touch the GIL.

Code-level analysis of the 2.5.6 tree points to the interaction between the PPP
worker task and the MicroPython GIL:

1. `ppp_connect()` creates `pppos_client_task` with `xTaskCreatePinnedToCore()`
   (`m5stack/network_ppp.c:327`), so the worker is a raw FreeRTOS task, not a
   MicroPython thread and does not own the GIL.
2. The worker calls `mp_stream_rw(self->stream, ..., flags=0)` on the Python
   `machine.UART` stream (`m5stack/network_ppp.c:230`).
3. For `timeout=10`, `mp_machine_uart_read()` sets
   `release_gil = (timeout + timeout_char) > 0` and executes
   `MP_THREAD_GIL_EXIT()` before `uart_read_bytes()` and
   `MP_THREAD_GIL_ENTER()` after it
   ([`micropython/ports/esp32/machine_uart.c:680-708`](https://github.com/micropython/micropython/blob/78ff170de9e32c79db6e64d3e33d2bd60002bdcd/ports/esp32/machine_uart.c#L680-L708)).
   The ESP32 port enables `MICROPY_PY_THREAD=1` and `MICROPY_PY_THREAD_GIL=1`
   (`ports/esp32/mpconfigport.h:83-84`), so these macros lock/unlock the single
   GIL semaphore from a task that never acquired it.
4. `ppp_active(False)` waits by calling `mp_hal_delay_ms(10)`, which itself
   repeatedly does `MP_THREAD_GIL_EXIT()`, `ulTaskNotifyTake(pdFALSE, 1)` and
   `MP_THREAD_GIL_ENTER()`
   ([`micropython/ports/esp32/mphalport.c:195-216`](https://github.com/micropython/micropython/blob/78ff170de9e32c79db6e64d3e33d2bd60002bdcd/ports/esp32/mphalport.c#L195-L216)).
   The worker's unbalanced GIL EXIT/ENTER cycles can leave the binary GIL
   semaphore held by the worker while it is blocked waiting for the next UART
   read/notification, while the main MicroPython task is blocked in
   `MP_THREAD_GIL_ENTER()` inside `mp_hal_delay_ms()`; the 4-second timeout
   loops then never advance.

The timeout=0 control disables the GIL EXIT/ENTER path in
`mp_machine_uart_read()` (`release_gil` is false) and the same shutdown sequence
returns at 4000 ms. This is strong evidence that the unbalanced GIL handoff from
the PPP worker's UART stream access, combined with the main task's blocked
`mp_hal_delay_ms()` wait, is causing the reported hang. The exact
freezes/GIL-owned state was not instrumented with a debugger, so the root cause
is stated as source-level analysis supported by the control outcome, not as a
trace-level proof.

Possible fix direction (not implemented or tested): do not call
`mp_stream_rw()`/GIL-managed UART reads from the raw FreeRTOS PPP worker; either
use a non-GIL raw UART read path/driver in the worker or make the worker a
proper MicroPython/GIL-aware task, and ensure shutdown waits do not depend on
GIL operations that can be consumed by the worker. The reporter's hardware
observation (hang after a successfully connected PPP link) shares the same
`client_task_handle != NULL` shutdown path; the virtual reproduction covers the
task-creation/shutdown interaction without a modem.

## Verification results

| Layer | Status | Basis |
| --- | --- | --- |
| build | NOT RUN | Official released V2.5.6 binary was used; no source build |
| flash / boot | PASS (virtual) | Virtual AtomS3R booted the composed official V2.5.6 image to UART REPL (`M5EMU_UART_REPL_READY`) |
| transport / runtime | PASS (virtual) | `network.PPP(uart)` constructs on V2.5.6; UART and PPP methods execute; hang reproduced on `active(False)` after `ppp.connect()` |
| data_behavior (hang/control) | PASS (virtual) | timeout=10 hangs >24 s with no serial progress; unconnected `active(False)` returns 0 ms; timeout=0 control returns 4019 ms and prints DONE |
| connected PPP / LTE | NOT RUN | No modem or LTE peer in virtual device; reporter's physical connected-state observation not repeated |
| hardware validation | NOT RUN | No physical AtomS3R/SIM7080G used |

## Evidence

| File | Content |
| --- | --- |
| `evidence/serial-v256-timeout10-probe.txt` | Boot/REPL serial of hang reproduction on V2.5.6 |
| `evidence/serial-v256-timeout0-control.txt` | Boot/REPL serial of timeout=0 control on V2.5.6 |
| `evidence/observation-timeline.txt` | Timestamps, serial markers and timing comparison |
| `evidence/firmware-identity.txt` | Release/normalized/composed image sizes and SHA-256 values |
| `evidence/source-references.txt` | Exact 2.5.6 source and submodule file:line pointers |
| `evidence/session-hang-summary.json` | Hang session identity, firmware, program and serial metadata |
| `evidence/session-control-summary.json` | Control session identity, firmware, program and serial metadata |
| `code/main.py` | Exact hang probe submitted to the virtual device |
| `code/control.py` | Exact timeout=0 control submitted to the virtual device |

## Limits and risk

- **Hardware: NOT RUN.** No physical AtomS3R, Unit CatM/SIM7080G, LTE network,
  SIM or PAP authentication was exercised. The virtual device models ESP32-S3
  and UART only, so no electrical/RF/modem-interoperability claim is made.
- **Connected-state path: NOT RUN.** The virtual reproduction triggers the same
  `client_task_handle != NULL` shutdown path after `ppp.connect()` without a
  modem; it does not reproduce a successful IP/TLS/HTTPS/MQTT session.
- **Root-cause instrumentation: PARTIAL.** The source analysis and timeout=0
  control isolate the GIL/UART interaction, but no debugger task-state trace was
  captured for the GIL semaphore owner.
- **Fix: NOT RUN.** No source change or patched firmware was built, flashed or
  verified.
- The `sora`/`sora` credential pair in the probe is the public SORACOM demo
  sample copied from the reporter's public issue text; it is not a private
  credential or device identifier. No physical modem was used in this test.
- No upstream branch, issue state or repository file was modified; this record
  only documents the read-only triage and virtual-device reproduction.
