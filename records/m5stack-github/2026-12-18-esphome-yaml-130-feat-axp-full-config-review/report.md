# m5stack/esphome-yaml PR #130 feat-axp StickC Plus 完整配置复核报告

## 背景

- 来源：<https://github.com/m5stack/esphome-yaml/pull/130#issuecomment-7829807413>
  （allen1279960730，2026-12-18）
- 目标：核对评论中基于 `m5stack/esphome@feat-axp` 重写的完整 M5StickC Plus YAML 与迁移说明，
  确认是否存在配置/运行时问题，并说明证据边界。
- 输入附件：`M5Stickc.yaml`（347 行），与 PR #130 原示例 `a1e6dec` 相比新增了
  `const` 外部组件、PDM 麦克风 + `sound_level`、MPU6886、BM8563 时间同步、Buzzer、
  Restart / Power Off / Sync RTC、IR NEC 开关和 HA 传感器/二进制传感器迁移。

## 结论

`PARTIAL`：配置迁移与启动路径通过；没有发现会阻止构建或启动的问题，但有三项非阻塞修正建议，
且作者实机功能声明不在本次复核证据范围内。

关键判断：

1. `external_components: github://m5stack/esphome@feat-axp` 在 2026.12.1 下解析到
   `40cf0b72ba79a33c8f183886a12a8ad740187e43`；替换占位值后 `esphome config` 与
   `esphome compile` 通过。
2. `on_boot` priority `700` 位于 AXP192 hub（IO=900）与 AXP192 output 组件
   （HARDWARE=800）之后、ST7789（PROCESSOR=400）之前；verbose 虚拟设备串口确认
   LDO3 在 `Setup display` 前写入 3000 mV。后续 `setup()` 完成后的 LDO2/LDO3 写入来自
   `restore_mode: ALWAYS_ON` 的 light 在首轮 loop 中的写入。
3. 新增外设配置与分支源码一致：`rail:` API 合法；LEDC channel 0/1 共享 timer 0 且同为
   4 kHz，`max_power: 0.5` 生成 50% duty；SPM1423 GPIO0/GPIO34 + `channel: right` 与
   M5Unified 默认一致；NEC 16 位字段 LSB-first 编码使 `0xFF00`/`0xFE01` 对应逻辑
   address `0x00` / command `0x01`；`bm8563.write_time` 写系统 UTC 时间。
4. 非阻塞问题：
   - 附件原样包含三处 `••••••••` 占位值，`api.encryption.key` 无法通过 base64 校验；
   - `components: [ ..., const ]` 会覆盖内置 `const`（ESPHome 打印 override 提示），
     2026.12.1 上该配置去掉 `const` 仍可校验；分支 `axp192/output` 与 `regulator` 已对
     缺失的 `CONF_MIN_VOLTAGE` 做 try/except 回退，且内置 `const` 已有 `CONF_MODEM`；
   - `Sync RTC` 的 lambda 检查 `ha_time.now().is_valid()`，这是系统时钟有效性；在
     BM8563 于启动时已提供有效时间的情况下，即使 HA 尚未连接该条件也为真（此时写回的是
     RTC 来源的系统时间），并非 HA 同步标志。

## 证据

### 代码或配置

- 外部组件：`m5stack/esphome@feat-axp` @ `40cf0b72ba79a33c8f183886a12a8ad740187e43`。
- `esphome/components/axp192/output/axp192_output.h`：`get_setup_priority()` 返回
  `setup_priority::HARDWARE`（800）；`output/axp192_output.cpp` 在 `setup()` 解析 rail，
  `write_state(1.0)` 写入 `max_voltage` 并使能。
- `esphome/components/axp_base/axp_base.h`：AXP hub setup priority 为 `IO`（900）。
- `components/st7789v/st7789v.cpp`（ESPHome 2026.12.1）：`get_setup_priority()` 返回
  `PROCESSOR`（400）。
- `components/ledc/ledc_output.cpp`（ESPHome 2026.12.1）：`timer_num = (channel % 8) / 2`，
  channel 0 与 1 同为 timer 0。
- `components/remote_base/nec_protocol.cpp`（ESPHome 2026.12.1）：address/command 各按
  16 位 LSB-first 发送，未自动计算反码。
- `components/bm8563/bm8563.cpp`（ESPHome 2026.12.1）：`write_time()` 使用
  `RealTimeClock::utcnow()` 写 UTC。
- `axp192/axp192.cpp` @ `40cf0b7`：`battery_level` 由电池电压/充电电流估算，且
  `battery_present` 不存在时不返回值；AXP192 setup 不再写 LDO3/关闭 LDO3。
- 占位文件校验：`esphome config` 报 `Invalid key format, please check it's using base64.`
  （`api.encryption.key: ••••••••`）；同时 `esphome config` 输出
  `External components are overriding built-in components: ... components: const`。
- 去掉 `const` 后 `esphome config` 仍 `Configuration is valid!`。

### 执行

- 环境：macOS arm64；ESPHome `2026.12.1` Python 3.13 venv；ESP-IDF `6.1.1`；
  `esphome config` / `esphome compile`；本机 Device Service `stickc-plus` esp32sim profile。
- 主构建：`esphome config` → valid；`esphome compile` → success；factory 1,067,120 bytes
  SHA-256 `a9d085a57bfe4098e6a17b78e609711ce334ca9f225539eb87f2430a8b330b06`；
  RAM 28.0%（50,685/180,736），Flash 54.6%（1,001,472/1,835,008）。
- verbose 对照：仅将 `logger:` 增加 `level: VERBOSE`，factory 1,075,936 bytes SHA-256
  `a72aaffe29fb7d1c6d41a8dd1288d7c8c24234ca0ee3127935bf492f4abb2fb4`；
  串口顺序：
  `Setting up AXP192...` → `Setup regulator`（12ms）→ `Setup axp192.output` →
  `LDO3: level 1.00 -> 3000 mV` → `Setup display took 395ms` → `setup() finished successfully!`
  → 首轮 loop 的 `LDO2: 1.00 -> 3300 mV` / `LDO3: 1.00 -> 3000 mV`。
- 虚拟设备：debug 构建 session `44973d0d4df74e9f81cfbb130cd06966`；verbose 构建 session
  `fbe755261da1483b8a483bc0d17359bb`；均 `running`、`reset_count=0`，首帧 135×240 PNG
  SHA-256 `d09af908a418a73977e9c8722bf163aeae223851b9a6fbd38093451be0a222e8`。
- 串口观察：I2C 找到 `0x34`/`0x51`/`0x68`；AXP192 LDO2 3300 mV、LDO3 3000 mV、
  LDOIO0 3000 mV；MPU6886 `z=9.801 m/s²`；BM8563 读取时间；PDM 麦克风启动；
  `sound_level.sensor` warning 清除；仅预期中的虚拟 WiFi 扫描/连接失败。

## 验证结果

| 层级 | 状态 | 依据 |
| --- | --- | --- |
| build | PASS | ESPHome 2026.12.1 `esphome config` / `esphome compile` 通过 |
| flash | PASS | 本机 Device Service `stickc-plus` esp32sim 会话加载镜像并启动 |
| transport | PARTIAL | I2C 扫描找到 AXP192/BM8563/MPU6886；PDM 麦克风任务启动；HA API 未连接 |
| device_response | PARTIAL | AXP192 dump、MPU6886、BM8563 读数；麦克风真实采样/IR/RTC 写回未验证 |
| data_behavior | PARTIAL | AXP192 LDO3 早期写入顺序、首帧测试卡验证；HA 实体交互未验证 |
| visual_or_physical | PARTIAL | 135×240 虚拟首帧为测试卡；物理面板亮度/声音/IR/LED/按键 `NOT RUN` |
| review | PASS | 源码/配置逐项核对；发现三处非阻塞修正建议 |

## 验证边界

- 物理 StickC Plus `NOT RUN`；本机无实机。作者的“All features have been tested”是作者自述，
  未有串口/抓包/图片细节可供独立复现。
- `stickc-plus` esp32sim profile 标注 `peripheral_status: partial`，RTC、其他按键、音频、
  IR、电源没有完整设备级验证；本次只覆盖构建、启动、显示上电顺序、I2C 设备响应、
  MPU6886 数值和音源任务启动。
- 未连接 Home Assistant / ESPHome API；因此未验证 HA 实体控制、Home Assistant 时间同步后
  的 RTC 写回、手动 `Sync RTC` 按钮、Buzzer 开关实际声音、IR 开关实际发射、Power Off
  关机以及 Button A/B 实体。
- 只验证 ESPHome `2026.12.1`；`st7789v` 在 2026.12.1 已有移除警告（2027.5.0）。

## 风险与回滚

- 只读复核；未修改 PR 分支、未 push 上游、未关闭 PR、未改他人仓库。无回滚动作。
- 归档中的附件副本仅把三处占位值替换为 `!secret` 引用；未保存任何真实凭据。
