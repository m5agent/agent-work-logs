# Full report: M5Cardputer PR #17 keypad interrupt recovery

## 1. Background

`m5stack/M5Cardputer` PR #17 (`fix/cardputer-adv-keypad-interrupt`, head
`7cc20b1d6c074fb30893c4987f08e33af22b9325`) changes one condition in
`src/utility/Keyboard/KeyboardReader/TCA8418.cpp`:

```diff
 void TCA8418KeyboardReader::update()
 {
-    if (!_isr_flag) {
+    // A key event can arrive while the ISR flag is being cleared.
+    // INT stays low while key events are queued.
+    if (!_isr_flag && digitalRead(_interrupt_pin) != LOW) {
         return;
     }
```

The driver attaches a `CHANGE` interrupt on GPIO11 (default
`DEFAULT_TCA8418_INT_PIN`), pops one event per `update()`, writes
`INT_STAT` bit 0 to clear it, reads `INT_STAT` back, and only clears
`_isr_flag` when the readback shows no pending key interrupt.

## 2. Root cause

The TCA8418 keeps INT asserted while a key event is queued. If a new event is
queued around the `INT_STAT` clear, the reader can end up with `_isr_flag ==
false` while INT is still low. INT is open-drain/level-held, so no new falling
edge is generated for the already-pending event. The old early return then
skips `getEvent()` forever: the queued press is never reported and INT never
releases. That is the stuck state described in the PR.

The added level check makes the next `update()` drain the FIFO even without an
ISR flag, after which `INT_STAT` clears and INT returns high.

## 3. Change scope

- One file, `+3/-1` lines; no API, configuration or build change.
- Behaviour is unchanged when `_isr_flag` is set.
- When no key is pending and INT is high, the added `digitalRead()` is one GPIO
  read per update; no I2C traffic is added.
- `digitalRead()` is valid here: the TCA8418 INT line already needed a pull-up
  for the existing `CHANGE` interrupt to work, and the pin is configured as
  `INPUT` in `begin()`.

## 4. Environment and build

- Host: macOS, `arduino-cli` 1.6.0.
- Core: `m5stack:esp32` 3.3.10-a (ESP32-S3).
- Libraries: M5Unified 0.3.1, M5GFX 0.3.1, M5Cardputer at the PR head
  (stock run used the current `master` of the same library).
- FQBN: `m5stack:esp32:m5stack_cardputer` (the ADV is detected at runtime; the
  build target is shared).
- Images: merged flash at offset 0, composed for the `cardputer-adv` esp32sim
  profile (8 MiB flash, no PSRAM).
- Patched firmware SHA256:
  `dc3e5dbaa18a364edcdf64305fe1ab1de3fee63eca325c07abfdf95004b1d151`
- Stock firmware SHA256:
  `ed50c3bc5b5c21832217cd16c1792f741c07242432b6ebd2f44fb3925dbb7a1e`
- Patched IRQ-on control SHA256:
  `0f46a4637d0b867d8c723c03a6e6132b9301f31d9a9a8839e88dbf5a43fb76f3`
- Runtime: esp32sim commit `28f532aa4a137dc37cabb4912bb3ffac7f52d023`,
  board `m5stack-cardputer-adv`.

`M5.getBoard()` returned `24` in every run, i.e. `board_M5CardputerADV`, so the
library selected `TCA8418KeyboardReader` rather than the legacy IOMatrix reader.

## 5. Test method

A probe sketch (`evidence/cp17_probe.ino.txt`) does the following:

1. `Serial.begin(115200)`, `M5Cardputer.begin()`, print the detected board.
2. Pump `M5Cardputer.update()` for ~300 ms to settle the reader.
3. Detach the GPIO11 interrupt (`detachInterrupt`) and keep polling. This
   produces the failure state without relying on the exact race timing: a key
   event is queued while INT is low and no further edge is delivered.
4. Log every key-list size change and an INT-level heartbeat every second.
5. Inject one virtual keyboard `a` click (press + release, 120 ms apart) through
   the Device Service input API.

The same sketch was compiled against stock and patched libraries. A third run
kept the interrupt enabled (detach compiled out) to check the normal path.

## 6. Results

### 6.1 Stock (no patch), interrupt detached

Capture: `evidence/stock-detached-serial.log`

```
PROBE_BOARD board=24
PROBE_PRE int=1 keys=0
PROBE_IRQ_OFF int=1
PROBE_ALIVE keys=0 int=1 t=5227
PROBE_ALIVE keys=0 int=0 t=6227   <- key press asserts INT
PROBE_ALIVE keys=0 int=0 t=7227
PROBE_ALIVE keys=0 int=0 t=8227   <- INT still low, no event reported
```

The press leaves INT low and the key list empty for the rest of the capture: the
reader is stuck exactly as reported. The release is never reported either.

### 6.2 Patched, interrupt detached

Capture: `evidence/patched-detached-serial.log`

```
PROBE_ALIVE keys=0 int=1 t=6227
PROBE_EVT keys=1 int=1 t=7067     <- press drained from the FIFO
PROBE_EVT keys=0 int=1 t=7187     <- release drained 120 ms later
PROBE_ALIVE keys=0 int=1 t=7227
```

Both edges are recovered. After the last event `INT` is high again, so the
pending-event state is cleared.

### 6.3 Patched, interrupt enabled (control)

Capture: `evidence/patched-irq-on-serial.log`

```
PROBE_IRQ_ON int=1
PROBE_ALIVE keys=0 int=1 t=2227
PROBE_EVT keys=1 int=1 t=2627
PROBE_EVT keys=0 int=1 t=2747
PROBE_ALIVE keys=0 int=1 t=3227
```

One press and one release, no duplicate or missed events on the normal path.

## 7. Interpretation

- The failure is reproducible on the virtual Cardputer-ADV with the stock
  library: a pending TCA8418 event with INT held low is never consumed.
- The PR's level check recovers that event without an interrupt edge.
- The normal interrupt path still produces exactly one event per edge.
- This matches the PR description and its own emulator observation.

## 8. Limits and risks

- Physical hardware NOT RUN. The virtual model covers the TCA8418 register/FIFO
  and GPIO11 level but not analogue timing, pull-up strength or electrical
  behaviour.
- The exact race window is NOT RUN: the test forces the post-race state instead
  of landing the event between `getEvent()` and the `INT_STAT` clear.
- Only key `a` was exercised; repeated events, rollover and other keys are NOT
  RUN.
- `pinMode(_interrupt_pin, INPUT)` was not changed. If a board revision lacked
  the external pull-up, a floating INT could now cause extra I2C reads when
  `digitalRead()` returns low; the existing interrupt design already assumes the
  pull-up, so this is a board-level assumption, not a regression introduced
  here.
- Rollback: revert the single commit; no persistent state or API change.
