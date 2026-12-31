# m5stack/esphome #19 CoreMatrix TM1680 LED matrix display review

- 日期：`2026-12-31`
- 结果：`PARTIAL`（`virtual-device validation` + `host-level test` + `code-level verification`；无实机 `hardware validation`）
- 工作类型：`pr_review`
- 问题来源：https://github.com/m5stack/esphome/pull/19
- 源码版本：`m5stack/esphome @ b256731674786f39df87e0b754bad425ee19524d`（PR head），base `m5-dev @ e373ddcfe19e00bdc3915162489988971fc1f1ae`
- 环境：macOS arm64；CPython 3.13.15；ESPHome 2026.11.0-dev；ESP-IDF 5.5.6；本机 Device Service 的 `corematrix` esp32sim profile（16x16 TM1680 点阵）

## 结论

PR #19 新增 `m5stack_tm1680` display 平台。帧布局、像素位序、TM1680 初始化/亮度命令与官方 M5GFX `Panel_TM1680` 驱动一致；虚拟 CoreMatrix 上 7 个阶段的帧捕获确认了点阵输出、亮度 0.5 调光、亮度 0 关屏、重新开屏和 `set_hex` 校验/渲染均按预期工作。

但发现两项需要作者处理的问题：

1. `esphome/components/m5stack_tm1680/__init__.py` 缺少 `DOMAIN = "m5stack_tm1680"` 常量。`script/ci-custom.py m5stack_tm1680` 报错，CI 的 `test_every_component_defines_its_domain` 失败列表包含 `m5stack_tm1680`。
2. 默认配置不会点亮点阵：`duty_` 初始为 0，`setup()` 不初始化外设也不打开电源，`update()` 渲染 lambda 后 `flush_()` 在 `duty_ == 0` 时直接返回；必须由用户额外调用 `id(matrix).set_level(1.0)` 才会写入并上电。PR 示例既没有调用 `set_level`，其中的 `power_switch` 还是无实际动作的 optimistic template switch；而 CoreMatrix 的 TM1680 电源由 M5IOE1 IO4（`PYB_LEDS_EN`）门控。虚拟设备实测：正常 lambda 连续绘制 7 s 后帧仍全黑，调用 `set_level(1.0)` 后立即显示；探针中把 `power_switch` 接到 M5IOE1 pin 3 的 GPIO switch 后，上电与断电状态均正确。

## 关键证据

- 协议与源码核对：`evidence/02-protocol-and-code-review.md`
- 配置校验：`evidence/03-config-validation.md`
- 静态检查：`evidence/04-static-checks.txt`
- 构建与固件导入：`evidence/05-build-summary.txt`（factory.bin 309200 bytes，SHA256 `6a46c44701c5c5d711212db77cd7e91a5fe0864ef06eacc618a41a55dd48b1b6`）
- 虚拟设备串口与帧：`evidence/06-session-serial.log`、`evidence/07-virtual-device-summary.md`、`evidence/frames/`
- CI 归因：`evidence/08-ci-triage.md`

## 文件

- `report.md`：完整评审报告
- `run.json`：结构化记录
- `evidence/`：PR 元数据、协议核对、配置/静态检查、构建摘要、串口日志、16x16 帧与 CI 归因
- `code/`：CoreMatrix 探针配置、会话运行脚本与导入/会话摘要

## 未覆盖项

- 无实体 CoreMatrix：`hardware validation` `NOT RUN`；真实 TM1680 光学亮度、I2C 波形、供电和热行为未验证。
- 未做 I2C 总线故障注入，`set_level()` 与 `flush_()` 的写失败告警分支仅代码级核对。
- 探针使用 `esp32-c61-devkitc1-n8r2` 板型并覆盖 `flash_size: 16MB`（仓库当前没有 `m5stack-corematrix` 板卡定义）；固件在 `corematrix` 的 esp32sim profile 中正常启动并驱动 TM1680 模型。
- 未在实体设备上验证 PMIC/M5IOE1 上电时序；虚拟设备只验证了 M5IOE1 IO4 使能后 TM1680 可写与点阵帧输出。
