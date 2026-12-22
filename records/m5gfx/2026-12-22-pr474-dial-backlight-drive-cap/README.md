# M5GFX #474: M5Dial 背光 PWM GPIO 驱动能力降为 `GPIO_DRIVE_CAP_1`

- 日期：`2026-12-22`
- 结果：`PARTIAL`（无阻塞问题；虚拟 Dial 验证驱动能力设置生效且显示初始化/绘制正常，电气串扰与 NACK 抑制依赖作者实机数据，本机 hardware validation `NOT RUN`）
- 工作类型：`pr`
- 问题来源：[m5stack/M5GFX#474](https://github.com/m5stack/M5GFX/pull/474)
  「fix(dial): lower backlight PWM GPIO drive capability to GPIO_DRIVE_CAP_1」，作者 ainyan03，英文，OPEN
- 关联背景：[m5stack/M5Unified#473](https://github.com/m5stack/M5Unified/issues/473)（M5Dial 背光 PWM 时内部 I2C 偶发 NACK）
- 源码：PR head `5a26ec35b8336ff709ebc209e9c588c623df6cc6`，父提交（base）
  `16ec9f430788292b8906c875aad2c9ef353094cc`
- 环境：macOS arm64；arduino-cli 1.6.0 + Arduino-ESP32 3.3.13（`esp32:esp32:m5stack_dial`）；
  本机 Device Service 的 `dial` profile（esp32sim，m5stack-dial，240x240 GC9A01，`partial/display`）

## 结论

1. 无阻塞正确性问题。diff 仅 2 个文件：`make_pwm_light` 增加默认模板参数，现有调用点不变；
   M5Dial 使用 `Light_M5Dial`，在 `lgfx::Light_PWM::init(brightness)` 成功后才对
   `config().pin_bl`（GPIO9）调用 `gpio_set_drive_capability(..., GPIO_DRIVE_CAP_1)`。
2. 初始化失败时 `Light_PWM::init` 先返回 `false`，不会用非法引脚调用驱动能力设置；
   `Panel_Device::init` 每次初始化都会调用 `light->init(0)`，重新初始化时该子类会再次应用设置；
   后续 `setBrightness` 不改动驱动能力。
3. 在虚拟 Dial 上构建并运行最小 M5GFX sketch：PR head 串口读到 `drive_cap_err=0 drive_cap=1`，
   父提交对照为仿真器建模的复位默认值 `drive_cap=0`；两边 `display.init=1` 且 240x240 帧一致，
   显示内容正常。GPIO 驱动能力寄存器写入在运行路径上确实生效。
4. 仿真器不建模 LEDC 开关噪声、焊盘驱动强度模拟效果或 BM8563 I2C NACK 的电气耦合，
   因此 NACK 抑制本身只引用作者的 M5Dial 实机数据，本机未独立复验。host 测试与 PR CI 均通过。

## 关键证据

- `evidence/head-serial.log` / `evidence/base-serial.log`：虚拟 Dial 会话串口输出。
- `evidence/head-frame.png` / `evidence/base-frame.png`：240x240 帧，SHA-256 相同
  （`588710d9…f884d`），蓝底显示「M5GFX #474 DIAL」。
- `evidence/head-session-summary.json` / `evidence/base-session-summary.json`：由 Device Service 证据包脱敏生成的会话摘要（省略本机路径与内部传输字段）。
- `evidence/build-summary.txt`、`evidence/environment.txt`：构建、版本、会话与哈希摘要。
- `evidence/host-board-detect-tests.log`：`test/board_detect/run.sh`，34/34 C++ 用例通过。
- `evidence/host-board-spec-tests.log`、`evidence/host-board-spec-check.log`：board_spec 测试
  238 总数 / 233 通过 / 0 失败 / 5 跳过（缺同级 M5Unified checkout），spec check 通过。
- `patches/0001-dial-backlight-drive-capability.patch`：PR diff（上游 base 见上）。
- `code/dial_m5gfx.ino`：最小复现 sketch（读取 `GPIO_NUM_9` 驱动能力并绘制帧）。
- 已发布回复：<https://github.com/m5stack/M5GFX/pull/474#issuecomment-7952061220>（1 条，英文；PR 仍 OPEN，未 close、未 push 上游）

## 文件

- `report.md`：完整报告
- `run.json`：结构化记录
- `evidence/`：原始/脱敏证据（host 测试日志中的本机绝对路径已替换为 `<home>`）
- `patches/`：PR diff
- `code/`：可重建的最小测试 sketch

## 未覆盖项

- hardware validation：`NOT RUN`，本机无 M5Dial 实机；NACK 抑制、亮度观感与跨设备差异未经独立实测。
- 仿真器无法复现电气耦合；`drive_cap` 只证明寄存器设置生效，不等价于实测 NACK 为 0。
- Arduino-ESP32 2.0.17 / 3.1.3 与 ESP-IDF 5.1.6–6.0.2 构建由 PR CI 覆盖（全绿），未在本地逐个重建。
- board_spec 的 5 个依赖 M5Unified checkout 的用例未运行。
