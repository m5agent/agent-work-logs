# ESP-Emulator 音频、SPI SD、舵机与传感器数据面闭环

- 日期：`2026-10-21`
- 结果：`PARTIAL`
- 工作类型：`code_change`
- 问题来源：用户要求继续补齐所有主控的显示/触摸之外外设，并保证后续新增设备也必须接入完整数据面
- 源码版本：
  - `esp-emulator @ a73a1cb` → `e9f8fc1`
  - QEMU base `da100c9` + 项目前置板级补丁 + 本记录 `0002` 增量补丁
  - UIFlow2 `v2.5.3`

## 结论

本轮在仿真层完成并通过了 33 个外设矩阵用例和 13 台虚拟主机全量回归：

- I2S TX PCM 抓取和 I2S RX PCM 注入已覆盖 StickS3、StopWatch、CoreS3、
  StackChan、Cardputer-ADV、PaperColor 和 PaperMono PDM；
- Cardputer-ADV 与 PaperColor 的 SPI microSD 完成初始化、单块写入/回读和
  原始镜像扇区校验；
- StackChan SCS 舵机通过真实 UART1 完成 PING、扭矩、位置写入/回读；
- LTR553 从 `PARTIAL` 修到 `PASS`；
- PaperColor SHT4X 完成测量命令、温湿度转换和 CRC8。

总体仍为 `PARTIAL`：没有真机复测，USB Host、CAN/RS485、蜂鸣器、Tab5
MIPI-CSI/ES8388 等仍未闭环。

## 关键证据

- 外设矩阵：`{"PASS": 33}`
- 设备矩阵：`{"BLOCKED": 0, "EXCLUDED": 1, "FAIL": 0, "PASS": 13}`
- StickS3 扬声器 PCM：65536 bytes，非零样本 18410，峰峰值 2881
- CoreS3 扬声器 PCM：32768 bytes，非零样本 9197，峰峰值 11523
- Cardputer-ADV SD：512 字节块 100 写入/回读一致，原始镜像扇区匹配
- PaperColor SD：512 字节块 100 写入/回读一致，原始镜像扇区匹配
- StackChan 舵机：X/Y 回读 `500/300`
- LTR553：`M5.Als` 从 320 随注入更新到 640
- SHT4X：默认 `25 °C / 50 %RH` 解码和 CRC 通过

## 文件

- `report.md`：实现、根因、测试矩阵、验证边界与后续工作
- `run.json`：结构化记录
- `evidence/`：脱敏矩阵、PCM 统计和代表性屏幕证据
- `patches/0002-m5stack-peripheral-data-paths.patch`：QEMU 增量补丁

## 未覆盖项

- 所有目标型号的真机复测；
- USB Host 虚拟端点；
- CAN/RS485、蜂鸣器；
- Tab5 SC2356/MIPI-CSI、ES8388 和 ST7123 完整数据面；
- ESP32-C6 RMT/IR、ST25R3916 SPI/NFCCap。
