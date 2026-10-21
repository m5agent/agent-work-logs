# ESP-Emulator M5PM1 完整寄存器模型闭环

- 日期：`2026-10-21`
- 结果：`PARTIAL`
- 工作类型：`code_change`
- 问题来源：继续关闭外设目录中的 partial PMIC
- 源码版本：
  - `esp-emulator @ 62701d8` → `936f33e`，补丁刷新 `a4176d4`
  - QEMU `da100c9` + 前置板级补丁 + 本记录 `0002` 增量补丁
  - UIFlow2 `v2.5.3`

## 结论

M5PM1 已从电源遥测占位模型升级为完整寄存器模型，官方 UIFlow2
`driver.m5pm1` 已验证设备信息、电源配置、GPIO、ADC、PWM、NeoPixel RAM、
IRQ、唤醒源、看门狗、定时器和 RTC RAM。外设目录状态改为 `simulated`。

## 关键证据

- M5PM1 全功能用例：`1 PASS / 0 FAIL`
- M5PM1 与电源相关回归：`4 PASS / 0 FAIL`
- 屏幕回读：`g=10 irq=02 adc=2048,1489`
- 外设目录：50 个模型，45 simulated / 2 partial / 3 planned
- QEMU 增量补丁在干净基线上 `git apply --check` PASS

## 文件

- `report.md`：寄存器实现、测试和执行边界
- `run.json`：结构化记录
- `evidence/`：屏幕证据、测试摘要和补丁 SHA256
- `patches/0002-m5stack-peripheral-data-paths.patch`：QEMU 增量补丁

## 未覆盖项

- 真机复测；
- AXP192 与 ST25R3916 剩余的完整语义；
- Tab5 ES8388、SC2356/MIPI-CSI、USB Host；
- 后续设备逐个补齐。
