# ESP-Emulator IO 扩展器与 Nesso 电源外设闭环

- 日期：`2026-10-21`
- 结果：`PARTIAL`
- 工作类型：`code_change`
- 问题来源：继续把现有及后续虚拟主机的显示、触摸之外外设升级为寄存器级模型
- 源码版本：
  - `esp-emulator @ aff5061` → `62701d8`
  - QEMU `da100c9` + 前置板级补丁 + 本记录增量补丁
  - UIFlow2 `v2.5.3`

## 结论

本轮把 AW9523、PI4IOE5V6408 和 M5IOE1 从“能识别/能点亮”提升为可验证的
寄存器级外设，并补上 Nesso N1 的 BQ27220 电量计、AW32001 充电器和双
PI4IOE 路径。最终外设矩阵为 `46 PASS`，完整设备矩阵为
`13 PASS / 1 EXCLUDED / 0 FAIL`。

## 关键证据

- 外设矩阵：46/46 PASS
- 设备矩阵：13 PASS，CardputerZero EXCLUDED，0 FAIL
- CoreS3：AW9523 输出锁存回读 `out=1`，注入输入 `in=0`
- StopWatch：M5IOE1 输出、输入、ADC、PWM 为 `1 / 0 / 2048 / 2048`
- Nesso N1：双 PI4IOE、按键中断、`4000 mV / 87% / charging`
- 外设目录：50 个模型，44 simulated / 3 partial / 3 planned
- 两份 QEMU patch：干净基线 `git apply --check` PASS

## 文件

- `report.md`：实现、验证层级、边界和回滚
- `run.json`：结构化记录
- `evidence/`：脱敏矩阵、三张屏幕证据和 patch SHA256
- `patches/`：ESP32-S3 外设增量补丁与 ESP32-C6 板级补丁

## 未覆盖项

- 所有目标型号的真机复测；
- M5PM1、AXP192 和 ST25R3916 的剩余完整寄存器/传输语义；
- Tab5 ES8388、SC2356/MIPI-CSI 和 USB Host 数据面；
- 后续新增设备的逐器件补齐与实机验收。
