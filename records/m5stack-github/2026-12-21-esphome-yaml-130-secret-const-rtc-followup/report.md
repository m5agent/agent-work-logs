# m5stack/esphome-yaml PR #130 三项非阻塞修正复核报告

## 背景

- 来源：<https://github.com/m5stack/esphome-yaml/pull/130#issuecomment-7899513480>
  （allen1279960730，2026-12-21）
- 上一轮（2026-12-18）复核给出 3 项非阻塞建议；作者更新附件 `M5Stickc.yaml`
  （https://github.com/user-attachments/files/36628577/M5Stickc.yaml），声称三项均已修正，
  并称补齐所需 secrets 后 `esphome config` / `esphome compile` 通过。
- 输入文件 376 行；与上一轮附件相比，仅新增文件头注释、修改 `external_components`、
  新增 `globals.ha_time_synced` 与修改 `on_time_sync` / `Sync RTC`，其余配置未变。

## 结论

`PARTIAL`：三项修正均已核对通过，未发现新的阻塞；构建与虚拟设备启动通过。
涉及 Home Assistant 时间同步的运行时分支（`ha_time_synced` 置真后按钮行为）属于
code-level verification，未在带 HA 对端的环境中执行。

逐项核对：

1. **占位值改为 `!secret`**：文件头列出 `wifi_ssid, wifi_password, api_encryption_key,
   ota_password, ap_password`，YAML 中 5 处 `!secret` 引用与之一致，无残留占位符。
   用本地测试 secrets 运行 `esphome config` 得 `Configuration is valid!`。
2. **移除 `const`**：`external_components.components` 现为 `[axp192, axp_base, regulator]`；
   ESPHome 2026.12.1 配置/编译不再打印 “External components are overriding built-in components”
   提示；分支 `axp192/output` 与 `regulator` 仍保留 `CONF_MIN_VOLTAGE` 的 try/except 回退。
3. **`ha_time_synced` 标志**：`globals` 为 `bool`、`restore_value: no`、初值 `false`；
   `on_time_sync` 首条动作置真，再记日志并 `bm8563.write_time`；按钮 `on_press` 条件改为
   `return id(ha_time_synced);`。生成的 C++ 显示 `ha_time->add_on_time_sync_callback(...)`
   绑定的 lambda 设置该标志，初值为 false。

## 证据

### 代码或配置

- 外部组件：`m5stack/esphome@feat-axp` @ `40cf0b72ba79a33c8f183886a12a8ad740187e43`
  （与上一轮相同）。
- ESPHome 2026.12.1 `components/api/api_connection.cpp:1224-1226`：收到 HA `GetTimeResponse`
  后调用 `global_homeassistant_time->set_epoch_time(value.epoch_seconds)`；
  `homeassistant_time.h:14` 中 `set_epoch_time` 调用 `synchronize_epoch_`；
  `send_time_request` 在 `api_connection.cpp:1896-1898` 于 API 认证后主动请求时间。
- `components/time/real_time_clock.cpp:48-96`：`synchronize_epoch_` 在时间有效且同步后调用
  `time_sync_callback_`；因此只有 HA 时间响应成功才会触发 `on_time_sync` 置位。
- `components/bm8563/bm8563.cpp:67`：开机 `BM8563::read_time` 调用的是 `rtc_time` 自身
  （`BM8563` 继承 `RealTimeClock`）的 `synchronize_epoch_`，与 `ha_time` 的回调管理器分离，
  不会误置 `ha_time_synced`。
- 语义说明：该标志是“本次启动内 HA 已同步过”的锁存位（`restore_value: no`，重启清零；
  HA 断开后仍为真），与按钮注释“Only enabled after Home Assistant has synchronized time”一致。
- 编译产物：factory 1,067,200 bytes，SHA-256
  `5d811ef3d8a51a9ce04bea59e53d0b4d2742a47a838ca02bd76bea809946e4f5`；RAM 28.1%，
  Flash 54.6%。仅保留既有 OTA 密码、strapping 引脚与 `st7789v` 弃用警告。

### 执行

- 环境：macOS arm64；ESPHome 2026.12.1 Python 3.13 venv；ESP-IDF 6.1.1。
- `esphome config` → `Configuration is valid!`；`esphome compile` → success。
- 本机 Device Service `stickc-plus` esp32sim 会话 `56ff861db56c48dc885fa8347bc9fc2f`
  启动成功：`setup() finished successfully!`、`Setup display took 395ms`、I2C `0x34`/`0x51`/`0x68`、
  AXP192 LDO2 3300 mV / LDO3 3000 mV / LDOIO0 3000 mV、MPU6886 `z=9.801 m/s²`、BM8563 可读、
  PDM 麦克风启动且 `sound_level` 初始警告清除；无 panic，仅预期 WiFi 连接失败。
- 首帧 135×240 PNG SHA-256
  `d09af908a418a73977e9c8722bf163aeae223851b9a6fbd38093451be0a222e8`，与上一轮虚拟运行相同。

## 验证结果

| 层级 | 状态 | 依据 |
| --- | --- | --- |
| build | PASS | ESPHome 2026.12.1 `esphome config` / `esphome compile` 通过 |
| flash | PASS | 本地 esp32sim 会话加载镜像并启动 |
| transport | PARTIAL | I2C 找到 AXP192/BM8563/MPU6886；PDM 任务启动；HA API 未连接 |
| device_response | PARTIAL | AXP192 dump、MPU6886、BM8563 读数；HA 时间同步/按钮运行时未测 |
| data_behavior | PARTIAL | 虚拟首帧与启动路径正常；`ha_time_synced` 为代码级核对 |
| visual_or_physical | PARTIAL | 135×240 虚拟首帧测试卡；物理硬件 NOT RUN |
| review | PASS | 三项修正逐项核对，无新阻塞 |

## 未覆盖项与风险

- 物理 StickC Plus `NOT RUN`；本次不重新覆盖作者此前自报的实机功能。
- HA 侧时间同步与 `Sync RTC` 按钮的运行时行为未在虚拟设备执行（无 HA 对端/未关联 WiFi），
  仅由 ESPHome 源码与生成代码确认触发路径。
- `feat-axp` 为活动分支，后续提交可能改变组件行为；本次固定 `40cf0b7`。
- 仅验证 ESPHome 2026.12.1。
