# M5Cardputer PR #17: recover Cardputer-ADV keypad events after a missed interrupt

- Date: `2026-12-06`
- Result: `PARTIAL`
- Work type: `pr_review`
- Source: https://github.com/m5stack/M5Cardputer/pull/17
- Head commit: `m5stack/M5Cardputer@7cc20b1d6c074fb30893c4987f08e33af22b9325`
- Environment: macOS host, Arduino-ESP32 core `m5stack:esp32` 3.3.10-a,
  M5Unified 0.3.1, M5GFX 0.3.1, M5Cardputer library at the PR head;
  virtual Cardputer-ADV profile on the local esp32sim Device Service
  (runtime commit `28f532aa4a137dc37cabb4912bb3ffac7f52d023`).

## Conclusion

The PR fixes a real stuck-keypad state in `TCA8418KeyboardReader::update()`.
When a TCA8418 key event is queued while no further GPIO edge is delivered, the
previous `if (!_isr_flag) return;` never drained the FIFO and the active-low INT
line stayed asserted indefinitely. Adding the INT level check
(`digitalRead(_interrupt_pin) != LOW`) lets the reader drain that pending event
on the next update.

Virtual-device validation on Cardputer-ADV: the unpatched library reproduced the
stuck state (INT held low, key never reported); the patched library reported both
the press and the release on the same test path. With the interrupt left enabled,
the patched build reported one press and one release, with no duplicate events.

Limits: physical hardware NOT RUN; the exact interrupt race window (event arriving
between `getEvent()` and the `INT_STAT` clear) was not reproduced cycle-accurately.
The failing state was forced by detaching the GPIO11 interrupt after init while
the TCA8418 still asserted INT, the same end state the race produces.

## Key evidence

- Build: two merged Arduino images (stock and PR head) for
  `m5stack:esp32:m5stack_cardputer`, compiled with M5Unified/M5GFX 0.3.1.
  patched firmware `dc3e5dbaa18a364edcdf64305fe1ab1de3fee63eca325c07abfdf95004b1d151`;
  stock firmware `ed50c3bc5b5c21832217cd16c1792f741c07242432b6ebd2f44fb3925dbb7a1e`;
  patched IRQ-on control `0f46a4637d0b867d8c723c03a6e6132b9301f31d9a9a8839e88dbf5a43fb76f3`.
- Runtime: `M5.getBoard()` returned `24` (`board_M5CardputerADV`), so the library
  selected `TCA8418KeyboardReader` (not the legacy IOMatrix reader).
- Input: one virtual keyboard `a` click (press + release) per session, submitted
  through the Device Service input API after the probe detached GPIO11.
- Stock result: `int` fell to `0` on the press and stayed `0`; key list stayed
  empty for the rest of the capture (no press, no release).
- Patched result: `keys=1` then `keys=0` 120 ms apart, and INT returned high.
- Patched IRQ-on control: `keys=1` / `keys=0`, one event each, no duplicates.
- Raw UART captures: `evidence/stock-detached-serial.log`,
  `evidence/patched-detached-serial.log`, `evidence/patched-irq-on-serial.log`.
- Probe source: `evidence/cp17_probe.ino.txt`.

## Files

- `report.md`: full report
- `run.json`: structured record
- `evidence/`: UART logs and the probe sketch

## Not covered

- Physical Cardputer-ADV hardware: NOT RUN.
- Cycle-accurate reproduction of the ISR/flag race: NOT RUN. The test forces the
  resulting state rather than the timing window.
- Long soak, repeated events, key rollover, and other keys: NOT RUN. One key
  (`a`) was used.
- The existing `pinMode(_interrupt_pin, INPUT)` (no internal pull-up) was not
  changed; the board's external pull-up is assumed, as before this PR.
