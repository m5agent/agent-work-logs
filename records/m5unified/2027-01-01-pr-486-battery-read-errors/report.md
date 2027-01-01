# M5Unified #486 电量读取错误上报与 AXP2101 0xA4 保护评审 报告

## 背景

- 来源：https://github.com/m5stack/M5Unified/pull/486（作者 ainyan03）
- 现象或需求：`getBatteryLevel()` 在 I2C / ESP-IDF ADC 读失败时与 0% 无法区分，AXP2101 寄存器 `0xA4` 大于 100 的异常值也未保护。
- 目标：只读评审 PR head，核对错误返回值在各 PMIC/ADC 路径的一致性、既有 API 兼容性与文档，并通过可执行验证尽量覆盖运行时行为。

## 结论

- 状态：`PARTIAL`（virtual-device validation + host-level test + build；实机 NOT RUN）
- 根因或关键判断：无阻塞问题。读失败改为 `-1` 与头文件契约一致；AXP192 `readBatteryVoltage()` 保留原 `(buf[0] << 4 | buf[1]) * 1.1 mV` 组合方式，INA226 `readBusVoltage()` 保留大端有符号 `* 0.00125 V` 换算并沿用 `_init` 保护，PowerHub 路径保留寄存器 `0x30` 小端有符号 `int16_t` 除以 2 的缩放；`_getBatteryAdcRaw()` 仍把失败折叠为 0 供 `getBatteryVoltage()` 兼容旧行为，`getBatteryLevel()` 通过新辅助函数区分失败。
- 改动范围：`Power_Class.hpp/.inl`、`AXP192_Class.hpp/.inl`、`AXP2101_Class.hpp/.inl`、`INA226_Class.hpp/.inl`；无新增头文件、ABI 布局变化或对外接口删除。

## 证据

### 代码或配置

- AXP2101：`getBatteryLevel()` 读 `0xA4` 失败或 `> 100` 返回 `-1`；`setExtOutput(true)` 的保护改为调用该函数，负值直接拒绝。
- AXP192：新增 `readBatteryVoltage(float*)`，I2C 失败或空指针返回 false 且不修改输出；`getBatteryVoltage()` 失败仍返回 0 V。
- INA226：新增 `readBusVoltage(float*)`，未初始化、空指针或 I2C 失败返回 false 且不修改输出；`getBusVoltage()` 保持原行为。
- PowerHub：`Power_Class::getBatteryLevel()` 直接读 `0x30` 两字节并按 `int16_t / 2` 换算，读失败返回 `-1`。
- ADC：新增 `_readBatteryAdcRaw(int32_t*)`，ESP-IDF oneshot/legacy 路径检查 ADC 调用返回值，`calloc` 失败返回 false；Arduino `analogReadMilliVolts()` 路径无法区分失败与 0 mV，文档已说明。

### 执行

- 环境：macOS arm64；M5GFX 0.3.3（`30f6446`）；Arduino CLI（esp32 3.3.13、m5stack 3.3.10-a）；clang++ C++17 + ASan/UBSan。
- 构建：
  - `examples/Test/build_test`：FQBN `m5stack:esp32:m5stack_core`、`m5stack:esp32:m5stack_cores3`、`esp32:esp32:esp32p4` 均通过。
  - 探针固件：FQBN `m5stack:esp32:m5stack_core2`（merged 16777216 B，SHA256 `3db93d61cbd2fa5e4611acec48f68fb1fee7a7cbeb0fcb8786924a230c4d561d`）与 `esp32:esp32:esp32p4`（merged 4194304 B，SHA256 `a88462ed139822f6a07f00c1cf5c38274ea077282b99e44e0d85397bc5aa5f26`）构建通过。
- Host 测试：编译 PR head 中实际修改的 `AXP2101_Class.inl`、`AXP192_Class.inl`、`INA226_Class.inl`（mock I2C、ASan/UBSan），`PASS (0 failures)`。
- 虚拟设备（esp32sim）：Core2 `runtime_variant=axp2101`（session `65c2f3d626d14615a9bfece148e6b713`）、Core2 `runtime_variant=axp192`（session `7fed66dfe06e418fb1f3255ed2dcff7b`）、Tab5 `runtime_variant=auto`（session `6d66348a834944c19a99390c97763a2f`）。

## 验证结果

| 层级 | 状态 | 依据 |
| --- | --- | --- |
| build | PASS | ESP32 / ESP32-S3 / ESP32-P4 `build_test` 与 Core2/P4 探针固件构建通过 |
| transport | PASS | 虚拟设备 UART 串口输出与 QOM 注入均被固件观察 |
| device_response | PASS | Core2 AXP2101/AXP192 与 Tab5 INA226：正常读数、坏地址 I2C 失败、空指针/输出不修改 |
| data_behavior | PASS | Core2 AXP2101 正常 75% → 坏地址 -1、setExtOutput false；AXP192 3899 mV → 67%、坏地址 Power level -1；Tab5 bus 7399 mV → 35%，注入 8400/6600/7799 mV → 100/0/67%，坏地址 -1 |
| visual_or_physical | NOT RUN | 未做实机验证；电量、ADC、充电与负载条件无物理测量 |

## 验证边界

- 实机硬件验证 `NOT RUN`。
- PowerHub 与 ESP-IDF ADC（含 `calloc` 失败和 ADC 返回码检查）只做了代码核对；虚拟设备没有对应 PowerHub profile，也没有 ADC 读失败注入，未在虚拟设备上执行。
- AXP2101 寄存器 `0xA4 > 100` 的越界保护由 host mock 覆盖（101/127/128/255 → -1）；虚拟 Core2 模型忽略 `0xA4` 写入（写入 150 后仍读回 75），因此未在虚拟设备上注入越界值。
- Arduino `analogReadMilliVolts()` 路径无法区分失败与 0 mV，按 PR 文档保持返回有效值；未做运行时验证。
- 评审时 GitHub CI 为 36 项通过、1 项（`esp32:esp32:esp32s3 (4.0.0)`）仍在排队。

## 风险与回滚

- 本次为只读评审，未修改上游仓库、未 push、未关闭 PR。
- 行为变化是预期的：AXP2101 的 `101..127` 由原正数改为 `-1`，`setExtOutput(true)` 会拒绝越界读数；调用方若未处理 `-1` 会看到负值，但这是 PR 要修复的契约。
