# ESP-Emulator 音频、SPI SD、舵机与传感器数据面闭环报告

## 背景

用户要求所有现有和后续 M5Stack 虚拟主机不仅模拟显示和触摸，还要模拟
IMU、摄像头、音频、PDM、SD、NFC、LoRa、红外、舵机、扩展 IO 等外设。
数据必须经过真实控制器、总线和芯片模型，不能由 Python 测试代码直接伪造
API 返回值。

## 根因与关键判断

### UART1 无法启动

IDF `uart_get_baudrate()` 会检查 ESP32-S3 系统级 UART1 时钟门控。原 QEMU
时钟模型把 `PERIP_CLK_EN0/1` 和 `PERIP_RST_EN0/1` 都读成 0，导致
UIFlow2 `Scscl` 初始化失败。补齐复位默认值和读写语义后，UART1 正常启动。

### 音频 GDMA 只有静音

I2S/Speaker 首次写入前 DMA 缓冲本来为空。原模型一次消费整圈描述符并清除
`START`，扬声器任务没有机会回填后续 PCM。新模型逐描述符完成并持续产生
`OUT_EOF`；RX 方向逐描述符写入注入 PCM 并产生 `IN_SUC_EOF`。

### SPI SD 初始化失败

GP-SPI 原先只支持单 slave/64 字节路径，且 SD SPI 响应缺少正确的 NCR、
R1/R2/R7 偏移、CRC16 和 ACMD 状态。新增 SD SPI 状态机并拆分 Cardputer
LCD/SD、PaperColor EPD/SD 的控制器后，`machine.SDCard` 完成真实块读写。

### LTR553 / SHT4X

LTR553 四字节 ALS burst 原先没有在板上初始化后正确回读；补齐寄存器语义后
`M5.Als` 可随 QOM 注入变化。SHT4X 的原模型缺少两段 CRC8 和正确的温湿度
转换，本轮一并修复。

## 改动范围

- ESP32-S3 UART 系统时钟/复位门控；
- StackChan SCSCL UART 舵机模型；
- I2S TX/RX、循环 GDMA 描述符和 PCM 文件注入/抓取；
- GP-SPI SD SPI 命令/数据状态机、CRC16 和原始镜像后端；
- LTR553、SHT4X 寄存器/CRC 语义；
- Cardputer-ADV、PaperColor 独立 SPI 控制器和板级外设挂接；
- 33 项外设自动矩阵、PCM/磁盘校验脚本和 13 台设备全量回归。

## 执行与证据

```bash
PYTHONPATH=.work/py python3 tests/uiflow2/run_peripheral_matrix.py \
  --out-dir /tmp/m5-uiflow2-peripheral-matrix-full2
```

结果：`{"PASS": 33}`。

```bash
PYTHONPATH=.work/py python3 tests/uiflow2/run_device_matrix.py \
  --out-dir /tmp/m5-uiflow2-device-matrix-final
```

结果：`{"BLOCKED": 0, "EXCLUDED": 1, "FAIL": 0, "PASS": 13}`。

主机侧还校验了音频 PCM 非零样本/峰峰值，以及 Cardputer-ADV 和 PaperColor
原始 SD 镜像的扇区 100 内容。所有证据见 `evidence/`。

## 验证结果

| 层级 | 状态 | 依据 |
| --- | --- | --- |
| build | PASS | QEMU、UIFlow2 测试镜像和外设矩阵均构建成功 |
| flash | PASS | 设备矩阵 13 个 ESP32 虚拟主机 esptool 写入并逐字节校验 |
| transport | PASS | UART、I2C、GP-SPI、I2S、GDMA 均产生真实寄存器/协议行为 |
| device_response | PASS | SCS、SD SPI、ES8311/ES7210/AW88298/AW8737A、SHT4X 等响应有效 |
| data_behavior | PASS | PCM 文件非静音、SD 扇区变化、舵机位置和传感器值随注入变化 |
| visual_or_physical | PASS | 对应设备分辨率的成功画面已保存 |
| real hardware | NOT RUN | 本轮证据全部来自 QEMU 仿真 |

## 验证边界

USB Host、CAN/RS485、蜂鸣器、Tab5 MIPI-CSI/ES8388、ESP32-C6 RMT/IR 和
ST25R3916 SPI/NFCCap 尚未完成，不应据此宣称所有外设全部实机可用。
仿真 PASS 不是真机 PASS。

## 风险与回滚

本次没有擦除或修改真实设备。回滚源码提交 `e9f8fc1`，或在 QEMU checkout
反向应用 `patches/0002-m5stack-peripheral-data-paths.patch`。
