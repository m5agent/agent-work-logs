# m5stack/esphome#15 Unit/Module AIN4-20mA 组件新增评审

- 日期：`2026-12-28`
- 结果：`PARTIAL`
- 工作类型：`pr_review`
- 问题来源：https://github.com/m5stack/esphome/pull/15
- 已发布回复：https://github.com/m5stack/esphome/pull/15#issuecomment-8136057463
- 源码版本：`m5stack/esphome @ 39f74ad7b18749587b5a557c808106239d5a0668`（PR head），base `m5-dev @ e373ddcfe19e00bdc3915162489988971fc1f1ae`
- 环境：macOS arm64；CPython 3.13.15；ESPHome 2026.11.0-dev；ESP-IDF 5.5.6；本机 Device Service（`atoms3r` esp32sim profile + `ain4-20ma` Unit 模型，`custom` 端口）

## 结论

PR #15 新增 `m5stack_ain4_20ma` 组件，支持 Unit AIN4-20mA（U162）与 Module13.2 AIN4-20mA。
寄存器映射与 M5Stack 官方 UIFlow2 Unit/Module 驱动、Arduino 库及内部固件一致：0x55 地址、
0x00/0x20/0x30 按通道每 2 字节、uint16 小端，电流与校准按 0.01 mA 编码，0xFE 固件版本，
校准后 500 ms 恢复读取。未发现阻塞问题。

在 AtomS3R 虚拟设备挂接 AIN4-20mA Unit 模型实测：固件版本 1/7 正确记录；注入电流
12.5/20.0/4.0 mA 与 ADC 2500/4095/0 时，组件发布 12.50/20.00/4.00 mA 与 2500/4095/0，
寄存器回读一致；`m5stack_ain4_20ma.calibrate` 写入 0x30=0x04B0（1200）并经固件直接回读确认，
读数在 500 ms 后恢复。组件三目标（esp8266-ard、rp2040-ard、esp32-idf）构建通过。

唯一非阻塞观察：schema 与 C++ 允许 `reference_current` 为 0.01–655.35 mA，而官方
Unit/Module 驱动把校准输入限制在 4–20 mA。校准值会写入 Unit 自身 flash 并用于 V/A 系数，
建议将范围收紧到 4.0–20.0 mA，避免误操作导致现场标定因子错误。

## 关键证据

- 协议对照：`evidence/02-protocol-crosscheck.md`。
- 构建与静态检查：`evidence/04-build-summary.txt`（本地 esp32-idf 组件构建 1 passed；
  PR CI 组件批次 `3 passed, 0 failed`，随后在 ccache 后置步骤因 runner 缺失 ccache 退出 127）。
- 配置校验：`evidence/03-config-valid.log`（`Configuration is valid!`）。
- 虚拟设备：`evidence/06-session-a-serial.log`、`07-session-b-serial.log`、`08-session-c-serial.log`
  记录 12.5 / 20.0 / 4.0 mA 三组注入、固件版本 1 与 7、ADC 原始值、0x30 校准前后回读。
- 模型边界：`evidence/05-units-virtual-model-notes.md`。
- CI 既有失败归因：本 PR 的 pytest 失败来自 base 的 `lp5562` 测试导入与全仓组件清单断言；
  lint 失败来自 m5-dev 既有文件；下游 device-builder 失败为 `xiao_ble` 清单不同步；
  均与本组件无关，失败输出中未出现 `m5stack_ain4_20ma`。

## 文件

- `report.md`：完整报告
- `run.json`：结构化记录
- `evidence/`：配置、构建摘要、串口日志、协议核对和模型边界
- `code/`：可重建的 AtomS3R 探针配置、会话运行脚本和注入参数

## 未覆盖项

- 无实体 Unit/Module：hardware validation NOT RUN；4-20 mA 环路电气精度、隔离、ADC 线性、
  跳线供电模式与真实 flash 掉电保持均未验证。
- Device Service 的 `ain4-20ma` 模型只实现通道 0 与 0x30 校准写，通道 1–3（Module13.2）与
  0x32/0x34 等寄存器未建模；通道 1–3 仅完成与官方 Module 驱动的代码级对照。
- 模型把 `current-ma` 限制在 4–20 mA，组件 `<3.6 mA` / `>30 mA` 告警分支无法在虚拟设备触发，
  仅代码级核对。
- 本地环境未安装 clang-format，`script/clang-format` NOT RUN；PR CI 的 clang-format hook
  在本 PR 改动文件上无失败记录，但全仓 hook 因既有文件失败。
