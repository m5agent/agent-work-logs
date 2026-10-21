# ESP-Emulator AXP192 / Core2 legacy 兼容路径闭环

- 日期：`2026-10-21`
- 结果：`PARTIAL`
- 工作类型：`code_change`
- 问题来源：继续关闭外设目录中的 partial PMIC
- 源码版本：
  - `esp-emulator @ 936f33e` → `12c54ba`，补丁刷新 `9b3a45d`
  - QEMU `da100c9` + 前置板级补丁 + 本记录 `0002` 增量补丁
  - UIFlow2 `v2.5.3`

## 结论

新增 `M5SW_CORE2_PMIC=axp192` 兼容选择，让同一 Core2 UIFlow2 固件走
legacy AXP192 总线路径。SoftI2C 测试验证芯片 ID、状态、电池电压、充放电
电流和充电状态；默认 AXP2101/INA3221 路径回归通过。

## 关键证据

- AXP192 用例：`1 PASS / 0 FAIL`
- Core2 音频、电源、IMU、AXP192 回归：`4 PASS / 0 FAIL`
- 屏幕回读：`id=3 st=24 mv=3899 ma=300`
- 外设目录：50 个模型，46 simulated / 1 partial / 3 planned
- QEMU 增量补丁干净基线 `git apply --check` PASS

## 文件

- `report.md`：实现、测试和边界
- `run.json`：结构化记录
- `evidence/`：屏幕证据、测试摘要和 patch SHA256
- `patches/0002-m5stack-peripheral-data-paths.patch`：QEMU 增量补丁

## 未覆盖项

- 真机复测；
- ST25R3916 SPI/NFCCap；
- Tab5 ES8388、SC2356/MIPI-CSI 和 USB Host。
