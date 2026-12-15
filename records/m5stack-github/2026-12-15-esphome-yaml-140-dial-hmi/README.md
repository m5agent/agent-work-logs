# m5stack/esphome-yaml #140 M5Dial v1.1 LVGL HMI 只读复核

- 日期：`2026-12-15`
- 结果：`PARTIAL`（virtual-device validation：配置/构建与虚拟设备启动、输入链路 `PASS`；CI firmware targets 检查 `FAIL`；显示/UI、HA 配网与控制 `NOT RUN`）
- 工作类型：`pr_review`
- 问题来源：<https://github.com/m5stack/esphome-yaml/pull/140>
- 源码版本：`m5stack/esphome-yaml` @ `2ea8359da486e01e4621f965019046ac60932b05`（base），
  `allen1279960730/esphome-yaml` `feat/dial-v1-1-hmi` @ `e90efbceefa9d7d28895cf733f89b925612903df`（PR head）
- 环境：macOS arm64 主机；ESPHome `2026.11.3` 本地 venv（ESP-IDF `5.5.6`）；
  本机 Device Service `dial` profile（esp32sim，`m5stack-dial`，ESP32-S3FN8，8 MiB flash，GC9A01 240x240）

## 结论

构建声明可复现：PR head 在 ESPHome 2026.11.3 下配置通过、完整编译通过，
静态 RAM `115,183 B`、应用镜像 `2,228,096 B`、OTA 槽剩余 46% 均与 PR 表格一致；
虚拟 M5Dial 能启动到 `setup() finished successfully!`，I2C 总线发现 `0x28/0x38/0x51`，
FT6336U 触摸驱动与 PCF8563 RTC 初始化，编码器输入也被虚拟控制器真实送到 GPIO。

但有两项需要在合并前处理：

1. **阻断项：未登记 CI firmware target。** 新增
   `examples/hmi/dial-v1-1-hmi.factory.yaml` 未写入 `.ci/firmware-targets.toml`，
   仓库自带发现脚本直接报错 `factory config is not listed in firmware-targets.toml`
   （`.ci/scripts/firmware_ci.py` 要求所有 tracked `examples/**/*.factory.yaml` 都在表内）。
   由于该 PR 来自 fork，自托管 PR workflow 被跳过，所以 PR 页面上看不到这个失败。
2. **行为不一致：`build_flags: ["-DUSE_WIFI_AP_PERSISTENT"]` 绕过 schema 并改变了
   15 分钟 provisioning window 的 AP 行为。** 该宏是 `wifi` 组件在 `ap_mode: ALWAYS_ON`
   时内部生成的实现宏；手动在 `board/core.yaml:9` 定义后，配置仍显示 `ap_mode: FALLBACK`，
   验证器也警告“窗口结束会关闭 AP”，但实际 `provisioning` 关闭回调不会执行 `disable_ap_()`。
   把 provisioning timeout 缩短到 20 s 的本地对照运行中：保留该宏时只打印
   `Window expired; cycle power to reopen window`；仅删除该宏后还会打印
   `Provisioning window closed; disabling AP`。若确实要常开 AP，应改用配置项
   `wifi: ap: ap_mode: ALWAYS_ON` 并说明；若按文档保持 15 分钟窗口，应删除该宏。

另有一个次要建议：factory 固定了 `esphome.name: m5dialv1-1-esphome` 但未像
`tab5-hmi.factory.yaml` 那样设置 `name_add_mac_suffix: true`，同网段多台设备会在
mDNS/OTA 命名上冲突。

## 关键证据

- 构建或运行：`evidence/build-summary.txt`、`evidence/firmware-sha256.txt`、
  `evidence/config-key-facts.txt`
- 虚拟设备执行：`evidence/pr-vd-serial-redacted.txt`（启动/初始化/资源日志）、
  `evidence/device-inputs.txt`（编码器/按键/触摸回执与 controller 状态）、
  `evidence/frame-summary.txt`（PR 与最小 mipi_spi 对照均为全零帧）
- 行为对照：`evidence/provisioning-window-variant.txt`（20 s 超时变体 A/B 串口摘录）
- 仓库检查与主机测试：`evidence/ci-target-check.txt`、`evidence/host-interaction-test.txt`
- 采集时间：2026-12-15 09:35–09:43 CST；串口摘录已脱敏 MAC 与 soft-AP IP。
- artifact/firmware：`firmware.factory.bin` `2,293,632 B`，sha256
  `285715f79e589bd326eda365cb9e2719915b5cd324822af20957eb840391e2aa`；
  本地 `dial` 归一化后 `firmware_id` `7dee3946560bb81db358d7b0e1b7d4c01e67e299ba85938244f5f7ac2ebcf2c9`。

## 文件

- `report.md`：完整报告
- `run.json`：结构化记录
- `evidence/`：构建摘要、脱敏串口、变体对照、CI 检查与主机测试输出
- `patches/`：不适用（只读复核，未向 PR 推送代码）
- `code/`：不适用（本地最小 `dial-display-baseline.yaml` 仅作对照，未提交）

## 未覆盖项

- **hardware `NOT RUN`**：无 M5Dial 实机；作者的实机配网、重启后 PSK 持久化、HA 控制与
  16.7/51 ms 级交互声明均为作者报告，未独立复现。
- **显示与 UI `NOT RUN`**：esp32sim `dial` profile 的 `frame.png` 对本 PR 镜像与最小
  `mipi_spi` 对照都返回 240x240 全零 PNG（248 字节，sha256 相同），因此像素渲染、
  触摸/旋钮驱动的 UI 导航与页面行为无法在本机虚拟设备判定；该全零现象同时出现在对照上，
  不归因于本 PR。
- **Home Assistant / 配网 / 控制 `NOT RUN`**：未连接 Home Assistant Core；首次连接
  key provisioning、Noise PSK 持久化、light/fan/climate/media_player/camera 控制动作、
  music helper 与 camera worker/JPEG 解码均未运行时验证。
- **OTA `NOT RUN`**：未验证认证/明文 OTA 与回滚。
- **strapping 引脚与硬件外设 `NOT RUN`**：GPIO46（HOLD）掉电维持、GPIO3 蜂鸣器/strapping、
  AP 到期后实机可达性、RFID/NFC 未启用行为均未在实机验证。
- 图标资源再分发许可仍未确认；字体 `fonts/OFL.txt` 随包提供但未做逐字许可审计。
