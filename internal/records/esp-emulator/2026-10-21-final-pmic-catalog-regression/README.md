# ESP-Emulator PMIC 最终回归与目录拆分

- 日期：`2026-10-21`
- 结果：`PARTIAL`
- 工作类型：`hardware_test`（仿真回归）
- 源码版本：`esp-emulator @ 8d757e1`
- 固件：UIFlow2 `v2.5.3`

## 结论

最终外设矩阵为 `48 PASS / 0 FAIL`，完整设备矩阵为
`13 PASS / 1 EXCLUDED / 0 FAIL`。外设目录为 51 个模型：
47 simulated、0 partial、4 planned。

`ST25R3916` 已按传输拆分为已验证的 I2C 模型和仍待实现的 SPI/NFCCap
模型，不再用同一个 partial 状态混淆当前设备完成度。

## 关键证据

- 外设矩阵：48/48 PASS
- 设备矩阵：13 PASS，CardputerZero EXCLUDED
- M5PM1：`g=10 irq=02 adc=2048,1489`
- AXP192：`id=3 st=24 mv=3899 ma=300`
- 剩余 planned：ES8388、SC2356、USB Host、ST25R3916 SPI

## 文件

- `report.md`：执行和边界
- `run.json`：结构化结果
- `evidence/`：脱敏外设/设备矩阵和目录统计

## 未覆盖项

- 真机复测；
- ES8388、SC2356/MIPI-CSI、USB Host；
- ST25R3916 SPI/NFCCap。
