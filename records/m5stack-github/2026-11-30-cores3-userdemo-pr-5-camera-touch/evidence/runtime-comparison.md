# Virtual CoreS3 runs

All runs used the local Device Service with its `cores3` profile
(`m5stack-cores3`, 320x240 ILI9342 panel, FT6336 touch, GC0308 camera) and the
`esp32sim` runtime. No physical hardware was used.

Sequence in every run:

1. StartUp splash -> tap -> HomeMenu
2. tap `Camera` -> camera page (`HomeMenu -> AppCamera`)
3. tap the home icon -> HomeMenu
4. tap `TOUCH` -> touch app (`HomeMenu -> AppTouch`)

| Firmware | Build source | App SHA256 (first 16) | Camera page | Touch app after exit | Result |
| --- | --- | --- | --- | --- | --- |
| self-built, Version 0.6 | PR head `b4f60d4` | `2c3cb3a55327dfe4` | opened, black preview (no camera fixture) | opened, tap dot visible | PASS |
| self-built, Version 0.6 | base `1fe846a` | `4f663fc83227fef8` | opened, black preview | opened, tap dot visible | PASS |
| shipped V0.5 | `firmware/M5StackCoreS3-UserDemo-V0.5-BO-20230601_0x0.bin`, SHA256 `89bc0eac...` | n/a | opened, black preview | opened, tap dot visible | PASS |

Console markers were identical for the two self-built images:

```text
HomeMenu -> AppCamera
HomeMenu -> AppTouch
```

The shipped image was also used before the self-built comparison and showed the
same two transitions, so all three images keep touch working on this model.

## Interpretation

The pre-fix image passes the same sequence, so the virtual device does **not**
reproduce the hardware symptom and cannot demonstrate that this PR changes
runtime touch behavior. The virtual runs are retained as a no-regression check
(camera page still opens, exit still returns to HomeMenu, touch still reaches
LVGL), not as proof of the fix.

The emulator's I2C peripheral model completes transactions without applying the
I2C1 peripheral clock gate that the IDF driver toggles, which is consistent with
the pre-fix image passing here while failing on the author's hardware.

## Evidence files

- `serial-pr5.txt`, `serial-base.txt` — console output, 823 bytes each.
- `frame-pr5-camera.png`, `frame-pr5-touch-app.png`
- `frame-base-camera.png`, `frame-base-touch-app.png`
