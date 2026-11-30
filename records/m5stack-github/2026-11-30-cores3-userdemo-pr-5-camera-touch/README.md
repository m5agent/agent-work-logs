# CoreS3-UserDemo PR #5 — camera-touch fix review

- 日期：`2026-11-30`
- 结果：`PARTIAL`
- 工作类型：`pr_review`
- 问题来源：https://github.com/m5stack/CoreS3-UserDemo/pull/5 (fixes #4)
- 源码版本：`m5stack/CoreS3-UserDemo@b4f60d4` (PR head), base `1fe846a`
- 环境：macOS host, PlatformIO (espressif32 6.1.0, Arduino 2.0.7, M5GFX/M5Unified
  0.1.17, esp32-camera 2.0.x); virtual CoreS3 `cores3` profile with the
  `esp32sim` runtime. No physical CoreS3.

## 结论

The five-line change restores the internal I2C bus after `esp_camera_deinit()` and
on the `esp_camera_init()` failure path. Code-level verification confirms the
mechanism: `M5.In_I2C.release()` ends `Wire1`, the camera's SCCB driver is
installed and deleted on the same controller, `i2c_driver_delete()` disables the
I2C1 peripheral clock, and `M5.In_I2C.begin()` installs the port again.

Both `M5CoreS3` and `M5CoreS3SE` build. The PR image also completes the
StartUp → HomeMenu → Camera → HomeMenu → TOUCH sequence on a virtual CoreS3, but
the pre-fix build passes the same sequence, so the virtual device is only a
no-regression check. The reported hardware symptom was not reproduced here; the
runtime fix evidence is the author's hardware table, not an independent hardware
run.

## 关键证据

- 构建：`M5CoreS3` @ `b4f60d4` PASS (6,795,661 bytes Flash, 92.6%);
  `M5CoreS3SE` @ `b4f60d4` PASS (6,008,153 bytes, 81.9%);
  `M5CoreS3` @ `1fe846a` PASS (6,795,645 bytes). App SHA256 values are in
  `run.json`.
- 虚拟设备：PR head and base both open the camera page and then reach
  `HomeMenu -> AppTouch`; the shipped V0.5 image does the same. Frames and
  823-byte console logs are under `evidence/`.
- 代码：M5GFX `i2c::release()` / `i2c::init()`, ESP-IDF `i2c_driver_delete()`,
  and esp32-camera `SCCB_Init()` / `SCCB_Deinit()` line references are in
  `evidence/source-refs.md`.
- PR diff: `evidence/pr5.diff`.

## 文件

- `report.md` — full analysis, execution, limits and rollback
- `run.json` — structured record
- `evidence/` — build logs, serial output, frames, PR diff, source references
- `patches/` — not applicable (review of an external PR; no local patch)
- `code/` — not applicable (no new harness; commands are in `report.md`)

## 未覆盖项

- Physical CoreS3 runtime: `NOT RUN` (no local unit; author's hardware table is
  the only hardware evidence).
- `esp_camera_init()` failure path at runtime: `NOT RUN`; build only.
  Source analysis notes that the early `err:` path leaves the SCCB driver
  installed, so the new `begin()` there cannot install M5's driver; the branch
  is still clocked by the SCCB driver and `CameraDeinit()` performs the actual
  restore. This is a comment-accuracy caveat, not a reproduced regression.
- CoreS3 SE runtime: `NOT RUN` (camera page is compiled out under
  `M5CORES3SE`, so the changed path is not reachable there).
- Long preview session, repeated camera visits and power-cycle behavior:
  `NOT RUN`.
