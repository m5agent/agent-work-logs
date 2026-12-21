# m5stack/esphome-yaml PR #130 三项非阻塞修正复核（!secret / const / ha_time_synced）

- 日期：`2026-12-21`
- 结果：`PARTIAL`（build + virtual-device boot/first frame + code-level verification；物理硬件 `NOT RUN`）
- 工作类型：`pr_review`
- 问题来源：<https://github.com/m5stack/esphome-yaml/pull/130#issuecomment-7899513480>
- 回复评论：<https://github.com/m5stack/esphome-yaml/pull/130#issuecomment-7899609238>
- 源码版本：附件 `M5Stickc.yaml`（评论 `36628577`）；外部组件 `m5stack/esphome@feat-axp` 解析到 `40cf0b72ba79a33c8f183886a12a8ad740187e43`；PR head 仍为 `a1e6dec6278dfa38764a1c8b32359b83ab2a40ca`
- 环境：macOS arm64 主机；ESPHome `2026.12.1`（Python 3.13 venv）；ESP-IDF `6.1.1`；本机 Device Service `stickc-plus` esp32sim profile（ESP32-PICO-D4，135×240 ST7789v2，4 MiB Flash）

## 结论

作者 allen1279960730 更新附件，针对上一轮三项非阻塞建议做了修正：

1. 三处 `••••••••` 占位值改为 `!secret` 引用（`api_encryption_key`、`ota_password`、`ap_password`），
   并在文件头列出所需 5 个 secret 名；
2. `external_components.components` 移除 `const`，仅保留 `[axp192, axp_base, regulator]`；
3. `Sync RTC` 按钮改用 `ha_time_synced` 全局标志，在 `homeassistant` 时间的 `on_time_sync` 中置真。

附带测试 secrets 时，ESPHome 2026.12.1 下 `esphome config` 与 `esphome compile` 均通过，
且不再出现外部 `const` 覆盖内置组件的提示；构建产物在本地 `stickc-plus` 虚拟设备上启动成功、
无 reset，I2C 找到 `0x34`/`0x51`/`0x68`，AXP192 三路电源轨正常，首帧为 135×240 测试卡。
`ha_time_synced` 的触发路径经 ESPHome 源码与生成的 C++ 核对：只挂在 `ha_time` 上，由 HA 时间响应
触发，BM8563 开机读时不会误置位。三项均已解决，无新阻塞。

## 关键证据

- 构建或运行：`esphome config` → `Configuration is valid!`；`esphome compile` → success；
  factory 镜像 1,067,200 bytes，SHA-256 `5d811ef3d8a51a9ce04bea59e53d0b4d2742a47a838ca02bd76bea809946e4f5`。
- 产物或部署：虚拟设备 session `56ff861db56c48dc885fa8347bc9fc2f`（esp32sim，`stickc-plus`），
  最终状态 `stopped`（`purge=0`）。
- 实机或服务执行：`setup() finished successfully!`；`Setup display took 395ms`；
  AXP192 `LDO2: on, 3300 mV`、`LDO3: on, 3000 mV`、`LDOIO0: on, 3000 mV`；MPU6886 `z=9.801 m/s²`。
- 日志、测量或协议：首帧 135×240 PNG SHA-256
  `d09af908a418a73977e9c8722bf163aeae223851b9a6fbd38093451be0a222e8`（测试卡，与上一轮一致）；
  无 panic / reset；仅缺少测试 SSID 导致的预期 WiFi 失败日志。

## 文件

- `report.md`：完整报告（逐项核对、代码级依据、虚拟设备证据、边界）
- `run.json`：结构化记录
- `evidence/`：配置/构建摘要、代码核对、串口摘要、首帧图、SHA256SUMS
- `code/stickc-plus.yaml`：评论附件原样副本
- `code/repro.md`：复现步骤

## 未覆盖项

- **physical hardware `NOT RUN`**：本机没有 StickC Plus；本次只做配置/编译与虚拟设备启动复核。
- **HA 时间同步运行时未实测**：虚拟 profile 无 Home Assistant 对端且 WiFi 未关联测试 SSID，
  因此 `ha_time_synced` 置位与 `Sync RTC` 按钮分支为 code-level verification，未做 API 往返。
- **virtual-device 功能边界**：`stickc-plus` profile 标注 `peripheral_status: partial`，RTC 写回、
  IR 发射、音频真实电平、AXP192 关机、HA 实体交互仍需实机/HA 环境确认。
- **ESPHome 版本**：仅验证 `2026.12.1`；`feat-axp` head 仍为 `40cf0b7`，未测其他版本。
