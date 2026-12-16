# m5stack/uiflow-micropython PR #136 report

## Background

- Source: https://github.com/m5stack/uiflow-micropython/pull/136
- Author: `rutantan`
- PR head: `fd75483a3d5dcbcdef7a98062b682ba792f1ccfe`; base: `a61a29409f09f1f4bebae05e15c4bd6dcc4956b6`
- Scope: `m5stack/libs/hardware/keyboard/__init__.py` (`KeyboardI2C`)
- Problem: on Cardputer ADV, pressing many keys while the user callback is busy raises `RuntimeError: schedule queue full`, leaves keys in `_keyevents` without callbacks, and can leave the TCA8418 interrupt uncleared so the keyboard stops responding.

## Code path

The ESP32 MicroPython port defines `MICROPY_SCHEDULER_DEPTH 8` (`micropython/ports/esp32/mpconfigport.h:70`). Pin interrupts are not run directly as Python: the ESP32 ISR calls `mp_sched_schedule(handler, pin)` (`micropython/ports/esp32/machine_pin.c:93-97`), so `KeyboardI2C._irq_handler` already executes in scheduled/soft-IRQ context.

Baseline code (`a61a2940`):

- `_irq_handler` schedules `_tick_handler(events)` at `m5stack/libs/hardware/keyboard/__init__.py:622` and clears `self._tca.key_int = True` only at line 624; if `micropython.schedule` raises, the interrupt is never cleared.
- `_ascii_handler` appends the key to `_keyevents` (line 647) and then calls `micropython.schedule(self._keyevent_callback, self)` (lines 648-651), so a failed schedule leaves a key in the list with no callback.

PR head (`fd75483`):

- `_irq_handler` (lines 617-628) reads the events, clears `key_int` first, then calls `self._tick_handler(events)` directly.
- `_ascii_handler` (lines 650-657) calls `self._keyevent_callback(self)` directly inside `try/except`, printing exceptions with `sys.print_exception`.
- `_hid_handler` is unchanged.

Note: the PR body mentions the scheduler depth as 4 by default; in this firmware the ESP32 port sets it to 8, so the local reproduction uses ten rapid key presses to overflow the queue.

## Execution

Environment: local Device Service with `device_id=cardputer-adv`, `runtime=esp32sim`, `program_mode=uiflow-live`, UART REPL transport. Base UIFlow2 V2.5.3 image was `d3ae4a36289dd52c4180f1079fb6caa2667d0182fb22343e9a8acfc90e82a128` (validated by the service as a cardputer-adv UIFlow2 manifest image). The service composed a bootstrap VFS over that base; the session firmware SHA-256 is recorded in `evidence/summary.json`.

Because the `hardware` package is frozen into the UIFlow2 image, the PR method bodies were applied at runtime in the patched probe (`code/probe_patched_p2.py`) using the exact logic from PR head, without rebuilding or modifying the firmware binary.

Probe design:

1. Install a `MatrixKeyboard` callback that reads `kb.get_key()`, records the keycode, and sleeps 1500 ms to simulate a busy application.
2. After a `PROBE_READY` serial marker, inject ten key-down events `a`-`j` in quick succession through the session input API (no up events, so the 10-entry TCA8418 event FIFO is not deliberately overrun; each key-down is one event).
3. Wait for the backlog to drain, then release the held keys, press an isolated `x`, and record callbacks.

## Results

| Layer | Status | Evidence |
| --- | --- | --- |
| virtual-device validation (baseline failure) | PASS | `evidence/baseline-serial.txt`: `RuntimeError: schedule queue full` in `hardware/keyboard/__init__.py`, only 7 callbacks delivered, then stale key `104` returned for the next isolated press `120` |
| virtual-device validation (PR methods) | PASS | `evidence/patched-serial.txt`: all ten key codes `97`-`106` delivered in order with no scheduler error; isolated `x` delivered `120` |
| callback exception containment | PASS | `evidence/patched-serial.txt`: `ValueError: callback boom` traceback printed, then `99` and `100` still delivered |
| physical hardware | NOT RUN | no Cardputer-ADV hardware used |
| full firmware rebuild | NOT RUN | frozen keyboard module replaced by runtime monkeypatch; no rebuild performed |
| HID mode | NOT RUN | unchanged by PR and no HID probe executed |

Detailed observation:

- Baseline first run (12 keys with down/up) lost keys `g`-`l`; during the second ten-key run it printed `RuntimeError: schedule queue full` and lost `h`/`i`/`j`, then a later `x` press produced callback keycode `104` (`h`) instead of `120` (`x`).
- Patched run delivered all ten `CB_START`/`CB_END` pairs for `a`-`j`, then `CB_START 11 120` for `x`; the exception test delivered `97, 98, 99, 100` with the traceback for `b` in between.
- `POST /sessions/{id}/input` receipts were HTTP 200 for the injected key edges; `GET /sessions/{id}/frame.png?max_age_ms=0` returned a 240x135 PNG from the patched session (the probe does not draw UI).

## Limits and risks

- The virtual device models the TCA8418 key matrix, IRQ, scheduler and frozen MicroPython runtime; it does not establish physical key bounce, analog timing, or real-hardware stack behavior.
- The patch was evaluated by runtime monkeypatching the exact PR methods, not by compiling a patched firmware image. A full build and flash test remains for the maintainer.
- HID mode is untouched and untested.

## Rollback

No upstream repository files were changed; the PR remains open. The review posted one English comment only.
