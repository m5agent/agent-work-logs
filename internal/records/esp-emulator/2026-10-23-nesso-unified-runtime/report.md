# Nesso N1 单 QEMU 板级外设与 UART1 HCI BLE 报告

## 背景

Nesso N1 的显示/触摸、PI4IOE、电源、IMU、LoRa、IR 和蜂鸣器已有独立
外设用例，但 BLE 仍在另一条 HCI lane。目标是把这些数据面合入一个 C6
guest，并通过一个 Device Service lease 产出统一证据。

QEMU C6 没有 WiFi MAC/PHY 数据面，因此本轮不把 WiFi 计入同实例闭环。

## 根因与实现

### HCI UART

复用 NanoC6 的 C6 UART timeout/FIFO-reset 修复，为 Nesso 新增 hciuart
固件 variant：

```text
CONFIG_BT_CONTROLLER_DISABLED=y
CONFIG_BT_NIMBLE_TRANSPORT_UART=y
CONFIG_BT_NIMBLE_TRANSPORT_UART_PORT=1
CONFIG_BT_NIMBLE_UART_RX_PIN=16
CONFIG_BT_NIMBLE_UART_TX_PIN=17
CONFIG_BT_NIMBLE_HCI_UART_BAUDRATE=921600
CONFIG_BT_NIMBLE_HCI_UART_HW_FLOWCTRL=0
```

QEMU 串口映射：

```text
serial0 = null
serial1 = UART1 HCI socket
serial2 = USB-Serial-JTAG console
```

### 外设联合探针

UIFlow2 `main.py` 依次完成：

1. ST7789 初始化与动态 UI；
2. PI4IOE 外部电源、RF switch/LNA、SX1262 reset rails；
3. BQ27220/AW32001 电源状态；
4. BMI270 采样；
5. SX1262 `M5LORA` TX/RX 回环；
6. RMT NEC `0x56/0xA3`；
7. Speaker 3500 Hz tone、I2S TX 和 cyclic GDMA；
8. BLEUARTServer；
9. 触摸/按键输入与 UI 重绘。

### 数据值修正

BQ27220 的 QOM `battery-level=96` 经 M5Unified 映射后 UIFlow2 API 返回
`100`。联合探针按 API 实际输出验证 `(100, 4300, 1)`，不对 QOM 原始值
和 API 值做混淆。

### RGB 边界

stock Nesso UIFlow2 `hardware.RGB()` 返回 `None`，且现有 Nesso 外设目录
没有将该 API 记为已模拟。因此 RGB 从联合 PASS 中移除并明确记录为
`NOT RUN`。

## 改动范围

源码提交：`04c1451cd2d77e1554af008202e8a447fdb7ff28`

- 新增 Nesso HCI UART 板级 variant；
- 新增 `tests/uiflow2/unified_nesso/` 构建、runner 和 evidence；
- Device Service 新增 `nesso-unified` profile；
- 自动注入 BQ27220/AW32001/BMI270 QOM，发送触摸/按键，截取前后帧；
- `/network` 验证串口 markers、BLE peer、RMT NEC、蜂鸣器 PCM 和帧；
- runtime coverage、OpenAPI、设备 profile 与文档更新。

## 验证结果

| 层级 | 状态 | 依据 |
| --- | --- | --- |
| build | PASS | 16 MiB HCI app + LittleFS image |
| flash | PASS | Device Service 校验并挂载完整镜像 |
| transport | PASS | UART1 H4、SPI2/SX1262、RMT、I2S、Touch/I2C |
| device_response | PASS | 双 PI4IOE、BQ27220/AW32001、BMI270、SX1262 寄存器/数据 |
| data_behavior | PASS | LoRa 回环、NEC 解码、PCM、BLE NUS ACK、触摸重绘 |
| visual_or_physical | PASS (virtual) | 135x240 非黑帧，触摸后画面变化 |
| delivery | PASS | 源码、Device Service 与工作记录 |

统计：

- 独立 runner：`3/3 PASS`；
- Device Service：`PASS`，一个 guest；
- Nesso 原有设备组：`5/5 PASS`；
- 平台测试：`160/160 PASS`。
- full matrix 首轮：`65 PASS / 2 FAIL`；
- StamPLC 重跑：第 1 次 `PASS`；
- Core2 重跑：第 1 次 `FAIL`、第 2 次 `PASS`。

## 验证边界

- C6 QEMU WiFi 未实现，`NOT RUN`；
- BLE 为 HCI-offload，不是原生 C6 controller/radio；
- 不声明 RF 范围、安全、共存或吞吐；
- stock `hardware.RGB()` 在当前固件返回 `None`，不纳入 PASS；
- 没有物理 Nesso N1 证据；
- full matrix 仍保留首轮 `65/67`，不能改写成 `67/67`；两个失败均为
  既有非 C6 间歇项。

## 风险与回滚

新增 profile 只对 `nesso-n1` 生效，C6 HCI 串口映射沿用已验证路径。
回滚方式为 revert 源码提交 `04c1451`。未执行不可逆硬件操作；所有测试
使用隔离 virtual flash。
