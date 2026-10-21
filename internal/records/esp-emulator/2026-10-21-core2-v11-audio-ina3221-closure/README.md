# ESP-Emulator Core2 v1.1 音频与电源监控闭环

- 日期：`2026-10-21`
- 结果：`PARTIAL`
- 工作类型：`code_change`
- 问题来源：用户要求显示/触摸之外的现有及后续设备外设全部接入真实控制器、总线和数据面
- 源码版本：
  - `esp-emulator @ e9f8fc1` → `2de6999`
  - QEMU base `da100c9` + 项目前置板级补丁 + 本记录 `0002` 增量补丁
  - UIFlow2 `v2.5.3`

## 结论

本轮修正了 Core2 的硬件档案并补齐三条缺失数据面：

- Core2 固件 SKU `K010-V11` 对应 v1.1 硬件，使用 AXP2101 + INA3221，
  不是旧版 Core2 的 AXP192；
- NS4168 扬声器通过 ESP32 I2S1 linked-list DMA 输出，宿主抓到 32768 字节
  非静音 PCM，峰峰值 46091，AXP2101 ALDO3 功放使能断言通过；
- SPM1423 PDM 麦克风通过 I2S0 RX 描述符注入 PCM，官方 `Mic.record()`
  录到非静音数据；
- INA3221 通过 ESP32 I2C0 返回 die ID `0x3220`，QOM 注入
  `4800 mV / 240 mA` 后，总线/分流寄存器严格按芯片 LSB 编码回读。

全量回归为 `36 PASS` 外设矩阵，`13 PASS / 1 EXCLUDED / 0 FAIL` 设备矩阵。
总体仍为 `PARTIAL`，因为本轮没有真机复测，CAN/RS485、蜂鸣器、USB Host、
Tab5 高带宽外设等仍未闭环。

## 关键证据

- 外设矩阵：`{"PASS": 36}`
- 设备矩阵：`{"BLOCKED": 0, "EXCLUDED": 1, "FAIL": 0, "PASS": 13}`
- Core2 扬声器 PCM：32768 bytes，非零样本 16356，峰峰值 46091
- Core2 麦克风：录制缓冲非静音，UI 成功标记出现
- AXP2101：`/machine/axp2101 speaker-enabled=true`
- INA3221：ID `0x3220`，bus raw `600`，shunt raw `60`
- QEMU `0002` 增量补丁：干净基线 `git apply --check` PASS

## 文件

- `report.md`：根因、实现、测试和边界
- `run.json`：结构化记录
- `evidence/`：脱敏矩阵、PCM 统计和三张屏幕证据
- `patches/0002-m5stack-peripheral-data-paths.patch`：QEMU 增量补丁

## 未覆盖项

- 所有目标型号的真机复测；
- CAN/RS485、蜂鸣器；
- USB Host 虚拟端点；
- Tab5 SC2356/MIPI-CSI、ES8388 和 ST7123 完整数据面；
- ESP32-C6 RMT/IR、ST25R3916 SPI/NFCCap。
