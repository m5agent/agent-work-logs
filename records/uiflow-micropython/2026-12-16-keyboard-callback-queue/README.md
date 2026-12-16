# m5stack/uiflow-micropython #136 keyboard callback queue virtual-device check

- Date: `2026-12-16`
- Result: `PASS` (virtual-device validation of the proposed fix; hardware `NOT RUN`)
- Work type: `pr_review`
- Source: https://github.com/m5stack/uiflow-micropython/pull/136 (`a61a29409f09f1f4bebae05e15c4bd6dcc4956b6` base, `fd75483a3d5dcbcdef7a98062b682ba792f1ccfe` head)
- Environment: local Device Service `esp32sim`, `cardputer-adv` profile, UIFlow2 V2.5.3 base image, no physical hardware

## Conclusion

The reported `RuntimeError: schedule queue full` / lost-keyboard behavior reproduces on the `cardputer-adv` virtual device with the unmodified baseline keyboard code. Applying the exact `_irq_handler` and `_ascii_handler` changes from the PR at runtime eliminates the overflow in the same ten-key stress test, delivers every key callback in order, and still delivers a later isolated key without stale-key substitution. A callback exception is printed and does not drop the remaining keys in the batch.

## Key evidence

- Baseline: injected ten key-down events (`a`-`j`) while the callback slept 1500 ms. Serial shows `RuntimeError: schedule queue full` inside `hardware/keyboard/__init__.py`, only seven callbacks delivered, and the next isolated `x` callback read the stale key `104` (`h`) instead of `120` (`x`).
- Patched: same ten keys delivered `97`-`106` in order with no error; isolated `x` delivered `120`; callback raising `ValueError` on `b` printed a traceback and still delivered `c` and `d`.
- Both runs used the same UIFlow2 base image and `uiflow-live` UART REPL session; `cardputer-adv` display frame sampled at 240x135 (probe logs serial only, no UI drawn).
- Firmware base SHA-256 `d3ae4a36289dd52c4180f1079fb6caa2667d0182fb22343e9a8acfc90e82a128`; both baseline and patched sessions used composed firmware SHA-256 `2bd2f341a92fe3218371606843064e09dc425ad593a05c429a9385c70cd883df`.

## Files

- `report.md`: full method, code path, evidence and limits
- `run.json`: machine-readable record
- `evidence/baseline-serial.txt`: guest serial transcript for baseline reproduction
- `evidence/patched-serial.txt`: guest serial transcript for PR-method verification and callback-exception check
- `evidence/summary.json`: firmware/session/probe metadata and hashes
- `code/`: the three MicroPython probe scripts executed on the virtual device

## Uncovered items

- Physical Cardputer-ADV hardware: `NOT RUN`.
- Full UIFlow2 firmware rebuild with the patch frozen into the image: `NOT RUN`; the PR method bodies were applied by runtime monkeypatch on the stock frozen module.
- HID mode (`_hid_handler`): `NOT RUN` (also unchanged by this PR).
