# M5GFX #475: Light_PWM 在 Arduino 3.x+ 重初始化前先 detach 现有 LEDC

- 日期：`2026-12-23`
- 结果：`PARTIAL`（无阻塞问题；虚拟 Dial 复现修复前后差异，实机波形与模拟亮度 `NOT RUN`）
- 工作类型：`pr_review`
- 问题来源：[m5stack/M5GFX#475](https://github.com/m5stack/M5GFX/pull/475)
  「fix(esp32): detach existing LEDC before re-attaching in Light_PWM::init() on Arduino 3.x+」，
  作者 ainyan03，英文，OPEN
- 源码：PR head `1fe4e90110d059cd3d0f389bc89fb56367f9d17c`，父提交（base）
  `2df4bfb927623d36b35537256c94d36ef9223fda`
- 环境：macOS arm64；arduino-cli 1.6.0 + Arduino-ESP32 3.3.13（`esp32:esp32:m5stack_dial`）；
  本机 Device Service 的 `dial` profile（esp32sim，m5stack-dial，240x240 GC9A01，`partial/display`）

## 结论

1. 无阻塞正确性问题。改动只在 `src/lgfx/v1/platforms/esp32/Light_PWM.inl`：Arduino-ESP32 3.0.0+
   在 `Light_PWM::init()` 调用 `ledcAttach()` 前，先在 periman 中确认该引脚仍为 LEDC，写入 off duty
   后 `ledcDetach()`，再重新 `ledcAttach()`；1.x/2.x 与 ESP-IDF 路径不变。
2. 虚拟 Dial 对照验证：同一 sketch 在 base `2df4bfb` 上，首次 `display.init()` 后 LEDC 已连接
   （`func_sel=73`、bus=10），随后重复 `Light_PWM::init()`（44100/20000/1200 Hz）全部返回
   `ok=0`，引脚输出选择停在 `SIG_GPIO_OUT_IDX`（`func_sel=256`），频率保持 44053 Hz，帧为全黑；
   PR head `1fe4e90` 上同样调用全部 `ok=1`，频率依次读到 44053/20000/1200 Hz、`func_sel=73`，
   亮度 128 时 duty=257，帧正常渲染。
3. 初始 init 的 periman 检查避免在非 LEDC 引脚上误调 `ledcDetach()`；detach 前写 off duty 的逻辑
   与 `setBrightness()` 的 invert 公式一致，避免重新 attach 时回放旧亮度。PR CI 全绿
   （Arduino 2.0.17/3.1.3/3.3.13/4.0.0、ESP-IDF 5.1.6–6.0.2 等）。

## 关键证据

- `evidence/head-serial.log` / `evidence/base-serial.log`：虚拟 Dial 串口日志（重初始化返回值、
  `ledcReadFreq`、duty、`GPIO.func_out_sel_cfg[9].func_sel`、periman bus type）。
- `evidence/head-frame.png` / `evidence/base-frame.png`：240x240 帧；head 蓝底白字正常，
  base 重初始化失败后全黑。
- `evidence/head-session-summary.json` / `evidence/base-session-summary.json`：会话摘要。
- `evidence/build-summary.txt`、`evidence/environment.txt`：构建、镜像 SHA-256 与环境摘要。
- `patches/0001-light-pwm-ledc-reinit.patch`：PR diff（已对 base `2df4bfb` 通过 `git apply --check`）。
- `code/m5gfx_ledc_reinit.ino`：最小复现 sketch。
- 已发布回复：<https://github.com/m5stack/M5GFX/pull/475#issuecomment-7974142568>（1 条，英文；PR 仍 OPEN，未 close、未 push 上游）。

## 文件

- `report.md`：完整报告
- `run.json`：结构化记录
- `evidence/`：串口、帧、会话摘要、构建与环境记录
- `patches/`：PR diff
- `code/`：可重建的最小测试 sketch

## 未覆盖项

- hardware validation：`NOT RUN`，本机无 M5Dial 实机；真实背光亮度、重新 attach 时的瞬态毛刺波形、
  跨板卡/多核版本组合未经独立实测。
- 本地只构建了 Arduino-ESP32 3.3.13；其他 Arduino/ESP-IDF 版本由 PR CI 覆盖，未在本地逐个重建。
- `invert=true` 的 off-duty 分支只做代码核对，未在虚拟设备上单独运行。
