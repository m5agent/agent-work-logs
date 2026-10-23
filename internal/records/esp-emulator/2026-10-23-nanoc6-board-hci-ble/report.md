# NanoC6 单 QEMU 板级外设与 UART1 HCI BLE 报告

## 背景

目标是在不处理 Tab5 的前提下，继续把热门设备推进到更完整的单实例模拟机。
NanoC6 已有 UIFlow2、GPIO、WS2812 和 RMT IR 支持，但 HCI UART BLE
在构造 `BLEUARTServer` 时返回：

```text
OSError: [Errno 116] ETIMEDOUT
```

本轮要求在同一 C6 guest 中保留已有板级外设，并关闭外部 Bumble GATT
数据面。C6 QEMU WiFi 不在本轮伪造范围内。

## 根因

### C6 UART RX timeout/interrupt

首次失败时串口已经输出：

```text
NANOC6_HCI_BOARD 140
NANOC6_HCI_RGB 1 00FF00
NANOC6_HCI_BLUE 1
NANOC6_HCI_IR 0x56 0xA3
NANOC6_HCI_BUTTON_READY
```

给 Bumble transport 增加 H4 packet trace 后，两侧观察到：

```text
guest -> Bumble  01 03 0c 00
Bumble -> guest  04 0e 04 01 03 0c 00
```

同样的 Reset/Command Complete 交换连续出现 10 次，说明 controller 和
Bumble 都正常，问题在 C6 UART RX 没把 6 字节回包作为中断事件交给 host
驱动。

后续确认 C6 与 C3 UART 寄存器布局不同：

- `UART_CONF1 (0x24)` 只承载 FIFO 阈值；
- `UART_CONF0_SYNC (0x20)` 的 bit22/23 是 RX/TX FIFO reset；
- `UART_MEM_CONF (0x60)` 是 memory power；
- `UART_TOUT_CONF (0x64)` 承载 `RX_TOUT_EN` 和 `RX_TOUT_THRHD`。

旧 C6 device 空继承 C3 handler，因而没有把 C6 `TOUT_CONF` 应用到
`rx_tout_ena/rx_tout_thres`，短 HCI 回包停在 FIFO 中，HCI host 最终超时。

修复为 C6 自己实现 read/write：

- 正确处理 `CONF0_SYNC` FIFO reset；
- 按 8-bit `CONF1` 字段计算 FIFO 阈值；
- 按 `TOUT_CONF` 更新 RX timeout 并重新调度中断；
- 保留 C3/parent 的其他寄存器行为。

### Device Service 串口序号

首轮接入 Device Service 时曾把 HCI chardev 放在第一个 `-serial`，对应
UART0；固件 HCI 实际使用 UART1。修正后的 C6 映射为：

```text
serial0 = null
serial1 = HCI socket
serial2 = USB-Serial-JTAG console file
```

修正后一个 lease 可自动注入 GPIO9 按键并完成 BLE GATT。

## 改动范围

源码提交：`5ab6251c18f06e7414701c494d406ed6071b2d33`

主要改动：

- 新增 QEMU C6 UART timeout/FIFO-reset 模型；
- 新增 `tests/uiflow2/nanoc6_hci_ble/` 构建、runner 与 evidence；
- `ble_probe.py` 增加环境门控 H4 packet trace；
- RMT 解码器允许同一次 capture 中包含多个 WS2812/NEC 帧；
- Device Service 增加 `nanoc6-hci-ble` profile、C6 串口映射、QOM 按键注入、
  RMT 解码、evidence 和 OpenAPI 文档；
- runtime coverage 增加 `nanoc6-hci-ble` external case。

## 构建与执行

构建配置：

```text
CONFIG_BT_CONTROLLER_DISABLED=y
CONFIG_BT_NIMBLE_TRANSPORT_UART=y
CONFIG_BT_NIMBLE_TRANSPORT_UART_PORT=1
CONFIG_BT_NIMBLE_UART_RX_PIN=16
CONFIG_BT_NIMBLE_UART_TX_PIN=17
CONFIG_BT_NIMBLE_HCI_UART_BAUDRATE=921600
CONFIG_BT_NIMBLE_HCI_UART_FLOW_CTRL=0
```

执行：

```text
PYTHONPATH=.work/py python3 tests/uiflow2/nanoc6_hci_ble/run_test.py \
  --image /tmp/m5-nanoc6-hci-ble.bin \
  --out-dir <out> \
  --timeout 60
```

Device Service：

```text
POST /api/v1/artifacts
POST /api/v1/firmware
POST /api/v1/sessions
GET  /api/v1/sessions/{id}/network
GET  /api/v1/sessions/{id}/evidence
POST /api/v1/sessions/{id}/stop
```

Session body：

```json
{
  "device_id": "nanoc6",
  "firmware_id": "<4 MiB image SHA256>",
  "runtime": "qemu-ble",
  "ready_timeout_seconds": 60,
  "network": {
    "profile": "nanoc6-hci-ble",
    "attempts": 3
  }
}
```

## 验证结果

| 层级 | 状态 | 依据 |
| --- | --- | --- |
| build | PASS | HCI app、segmented image 和 4 MiB complete image 可复现 |
| flash | PASS | Device Service 校验并挂载完整镜像 |
| transport | PASS | HCI Reset 与 Command Complete 双向 trace；UART1 IRQ 修复 |
| device_response | PASS | Bumble controller 返回标准 HCI events |
| data_behavior | PASS | NUS scan/connect/subscribe/write/notify 和 guest RX ACK |
| visual_or_physical | PASS (virtual) | RMT 解码 WS2812 绿色与 NEC `0x56/0xA3` |
| review | PASS | OpenAPI、runtime coverage 和平台测试通过 |

关键统计：

- 独立 runner：`3/3 PASS`；
- 平台测试：`157/157 PASS`；
- NanoC6 原有 peripheral runner：`PASS`；
- Device Service：一个 lease `PASS`；
- full matrix 首轮：`65 PASS / 2 FAIL`；
- StamPLC 重跑：第 1 次 `PASS`；
- Core2 重跑：第 1 次 `FAIL`、第 2 次 `PASS`；
- RMT capture：328 bytes，SHA256
  `666821946b3596fe483a011b6517c5e96ebddabd87d73a164a1a43b8a742b118`。

## 验证边界

本记录只声明 C6 板级外设和 UART1 HCI-offload BLE 同实例可运行。

- WiFi 为 `NOT RUN`，因为 QEMU C6 machine 没有 WiFi MAC/PHY 数据面；
- BLE controller 是 Bumble HCI-offload，不是 ESP32-C6 原生 controller/radio；
- 没有验证 RF、安全、距离、吞吐、共存或真实天线行为；
- full matrix 仍保留首轮 `65/67`，不能改写成 `67/67`；两个失败均为
  既有非 C6 间歇项；
- 没有物理 NanoC6 验证。

## 风险与回滚

风险主要来自 C6 UART 模型对其他 C6 固件行为的影响。改动只覆盖 C6
device 子类，不改变 C3/S3。回滚方式为 revert 源码提交，或反向应用
`patches/0001-c6-uart-timeout-registers.patch` 并重建 QEMU。

未执行不可逆硬件操作；测试使用隔离 virtual flash 副本。
