# ESP-Emulator StamPLC CAN/RS485/蜂鸣器与传感器闭环

- 日期：`2026-10-21`
- 结果：`PARTIAL`
- 工作类型：`code_change`
- 问题来源：继续补齐所有主控的现场总线、执行器和传感器数据面
- 源码版本：
  - `esp-emulator @ 2de6999` → `aff5061`
  - QEMU base `da100c9` + 项目前置板级补丁 + 本记录 `0002` 增量补丁
  - UIFlow2 `v2.5.3`

## 结论

本轮关闭了 StamPLC 剩余的 CAN、RS485、蜂鸣器，以及 Core2 MPU6886、
StamPLC LM75 数据面：

- CAN：TWAI 控制器连接 QEMU CAN-bus 虚拟节点，官方 `hardware.CAN`
  发送并接收 `ID=0x123 / M5CAN!`；
- RS485：UART2 半双工路径连接字节级虚拟对端，`PWR485.write/read`
  完整回读 `M5RS485`；
- 蜂鸣器：官方 `Speaker.tone(3500, 250)` 生成 G44 I2S 1-bit ΔΣ 比特流，
  宿主抓到非静音 PCM；
- MPU6886：修复大端样本高低字节顺序，官方 `Imu` API 精确回读
  accel/gyro 注入值；
- LM75：验证 `0x2580` 原始寄存器和 `37.5 °C` 的 11-bit 温度编码。

全量结果：`41 PASS` 外设矩阵，`13 PASS / 1 EXCLUDED / 0 FAIL` 设备矩阵。
总体仍为 `PARTIAL`，因为本轮未做真机复测，USB Host、Tab5 高带宽外设等
仍未闭环。

## 关键证据

- 外设矩阵：`{"PASS": 41}`
- 设备矩阵：`{"BLOCKED": 0, "EXCLUDED": 1, "FAIL": 0, "PASS": 13}`
- CAN：`id=0x123 data=M5CAN!`
- RS485：`data=M5RS485`
- 蜂鸣器 PCM：65536 bytes，非零样本 18432，峰峰值 60855
- MPU6886：`a=0.25,-0.50,0.75 g=10.0,-20.0,30.0`
- LM75：raw `0x2580`，解码 `37.5 °C`
- 外设目录：49 个模型，38 simulated / 8 partial / 3 planned
- QEMU `0002` 增量补丁：干净基线 `git apply --check` PASS

## 文件

- `report.md`：实现、根因、测试和边界
- `run.json`：结构化记录
- `evidence/`：脱敏矩阵、PCM 统计和五张屏幕证据
- `patches/0002-m5stack-peripheral-data-paths.patch`：QEMU 增量补丁

## 未覆盖项

- 所有目标型号的真机复测；
- USB Host 虚拟端点；
- Tab5 ES8388、SC2356/MIPI-CSI 和 ST7123 完整数据面；
- ST25R3916 SPI/NFCCap、RGB LED 的其余 RMT/WS2812 实现；
- 8 个 `partial` PMIC/IO/RGB/NFC 模型的剩余寄存器语义。
