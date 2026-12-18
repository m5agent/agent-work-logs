# m5stack/esphome-yaml PR #130 feat-axp StickC Plus 完整配置复核

- 日期：`2026-12-18`
- 结果：`PARTIAL`（build + virtual-device boot/first frame + code-level verification；物理硬件 `NOT RUN`）
- 工作类型：`pr_review`
- 问题来源：<https://github.com/m5stack/esphome-yaml/pull/130#issuecomment-7829807413>
- 源码版本：`m5stack/esphome-yaml` PR #130 head `a1e6dec6278dfa38764a1c8b32359b83ab2a40ca`；外部组件 `m5stack/esphome@feat-axp` 解析到 `40cf0b72ba79a33c8f183886a12a8ad740187e43`
- 环境：macOS arm64 主机；ESPHome `2026.12.1`（Python 3.13 venv）；ESP-IDF `6.1.1`；本机 Device Service `stickc-plus` esp32sim profile（ESP32-PICO-D4，135×240 ST7789v2，4 MiB Flash）

## 结论

作者 allen1279960730 在 PR #130 下贴出的完整 YAML 已迁移到 `m5stack/esphome@feat-axp`
的 `rail:` / `regulator:` / `sensor` + `binary_sensor` API，并补齐 Buzzer、SPM1423 麦克风
Peak、MPU6886、BM8563、Restart / Power Off / Sync RTC、IR NEC 开关等 HA 实体。

按评论附件替换三处占位值后，ESPHome 2026.12.1 下 `esphome config` 与 `esphome compile`
均通过；产物在本地 `stickc-plus` 虚拟设备上启动成功，无 reset，AXP192 dump 为
LDO2 3300 mV / LDO3 3000 mV / LDOIO0 3000 mV，首帧为 135×240 ESPHome 测试卡。

复核中发现三个非阻塞问题：附件里三处 `••••••••` 占位值会使配置直接校验失败；
`external_components` 里的 `const` 会覆盖 ESPHome 内置 `const`（2026.12.1 上该配置去掉它
仍可校验）；`Sync RTC` 按钮的 `ha_time.now().is_valid()` 判断的是系统时钟有效性，
并非 Home Assistant 已同步标志。

## 关键证据

- 构建或运行：`esphome config` → `Configuration is valid!`；`esphome compile` → success；
  factory 镜像 1,067,120 bytes，SHA-256 `a9d085a57bfe4098e6a17b78e609711ce334ca9f225539eb87f2430a8b330b06`。
- 产物或部署：虚拟设备 session `44973d0d4df74e9f81cfbb130cd06966`（debug）、
  `fbe755261da1483b8a483bc0d17359bb`（verbose logger 对照，仅日志级别不同）；
  两个 session 均 `running`、`reset_count=0`。
- 实机或服务执行：本机 `stickc-plus` esp32sim 启动；I2C 找到 `0x34` / `0x51` / `0x68`；
  verbose 串口显示 LDO3 在 ST7789 前写入（`LDO3: level 1.00 -> 3000 mV` → `Setup display took 395ms`）。
- 日志、测量或协议：首帧 135×240 PNG SHA-256
  `d09af908a418a73977e9c8722bf163aeae223851b9a6fbd38093451be0a222e8`（测试卡）；
  MPU6886 报 `z=9.801 m/s²`；BM8563 可读；PDM 麦克风启动，`sound_level` 初始 warning 清除。

## 文件

- `report.md`：完整报告（结论、代码级核对、虚拟设备证据、边界）
- `run.json`：结构化记录
- `evidence/`：配置/构建摘要、串口摘要、首帧图、SHA256SUMS
- `code/stickc-plus.yaml`：评论附件的配置副本（仅将三处占位值改为 `!secret` 引用）
- `code/repro.md`：复现步骤

## 未覆盖项

- **physical hardware `NOT RUN`**：本机没有 StickC Plus；作者所称的“All features have been
  tested”未在复核侧独立复现。LDO3/背光冷启动实际时序、蜂鸣器声音、IR 发射、红色 LED、
  麦克风真实电平、HA 连接后的自动/手动 RTC 写回、AXP192 关机、按键实体均需实机确认。
- **virtual-device 功能边界**：`stickc-plus` profile 的 catalog 标注
  `peripheral_status: partial`，RTC/其他按键/音频/IR/电源没有完整设备级覆盖；本次虚拟运行
  只证明配置可构建、启动、I2C/显示上电顺序、MPU6886 读数与首帧。
- **ESPHome 版本**：只验证 `2026.12.1`；未测其他版本。
- **st7789v**：编译产生 ESPHome 2027.5.0 移除警告（迁移到 `mipi_spi`），非本 PR 阻塞项。
