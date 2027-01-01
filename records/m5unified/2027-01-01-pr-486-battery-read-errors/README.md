# M5Unified #486 电量读取错误上报与 AXP2101 0xA4 保护评审

- 日期：`2027-01-01`
- 结果：`PARTIAL`
- 工作类型：`pr_review`
- 问题来源：https://github.com/m5stack/M5Unified/pull/486
- 源码版本：`m5stack/M5Unified` base `3c9a501e76bb21210e20eac2e40e29f768f71398`，PR head `9ac151e13774590ddc8e187717582239e28a753c`
- 环境：macOS arm64、Arduino CLI + esp32 3.3.13 / m5stack 3.3.10-a、M5GFX `30f6446`（0.3.3）、clang++ C++17 + ASan/UBSan、虚拟 Core2 / Tab5

## 结论

未发现阻塞问题。PR 把 `getBatteryLevel()` 的 I2C 与 ESP-IDF ADC 读失败改为返回 `-1`，并为 AXP2101 寄存器 `0xA4` 读失败或大于 100 增加保护；AXP192、INA226、PowerHub 的电压换算与原实现一致。通过虚拟设备验证了 Core2（AXP2101/AXP192 变体）和 Tab5（INA226 注入与 I2C 失败），并用 host 测试覆盖 AXP2101 越界值及三个新增辅助函数的失败/空指针路径。

## 关键证据

- 虚拟设备：Core2 AXP2101 正常 75%，坏地址 `0x7F` 时 `Axp2101.getBatteryLevel()` / `Power.getBatteryLevel()` 返回 `-1`，`setExtOutput(true)` 返回 false；Core2 AXP192 正常 3899 mV → 67%，坏地址时 `Power.getBatteryLevel()` 返回 `-1`、`setExtOutput(true)` 返回 false；Tab5 INA226 正常与 QOM 注入 8400/6600 mV 得到 100/0%，坏地址时 `Power.getBatteryLevel()` 返回 `-1`。
- Host 测试：`PASS (0 failures)`，覆盖 AXP2101 `0/57/100`、越界 `101/127/128/255` 与 I2C 失败，AXP192/INA226 换算与旧 getter 一致、空指针与 I2C 失败不修改输出、INA226 未初始化保护。
- 构建：Arduino 下 ESP32、ESP32-S3、ESP32-P4 的 `build_test` 编译通过；Core2/P4 探针固件构建通过。

## 文件

- `report.md`：完整报告
- `run.json`：结构化记录
- `evidence/`：串口、host 测试与构建摘要
- `code/`：host 测试与虚拟设备探针源码
- `patches/`：不适用（只读评审，未修改上游）

## 未覆盖项

- 实机硬件验证 `NOT RUN`。
- PowerHub 与 ESP-IDF ADC 读失败路径只做了代码核对；虚拟设备未提供对应读失败注入。
- AXP2101 越界寄存器值只在 host mock 中验证；虚拟 Core2 的 AXP2101 模型忽略 `0xA4` 写入（仍读回 75），无法在虚拟设备上注入 `>100`。
- 评审时 PR CI 为 36 项通过、1 项（`esp32:esp32:esp32s3 (4.0.0)`）仍在排队。
