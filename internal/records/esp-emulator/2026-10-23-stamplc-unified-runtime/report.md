# StamPLC unified QEMU runtime 报告

## 背景

- 来源：继续把热门 M5Stack 设备推进为同一 lease、同一固件、同一 QEMU
  guest 内同时运行板级外设、WiFi 和 BLE。
- 前置：StickS3、CoreS3、Cardputer ADV、StopWatch、AtomS3R、
  PaperColor、PaperMono 和 StackChan 已按同一契约完成。
- 目标：StamPLC 使用一个完整 8 MiB 镜像，同时证明显示、按键/RGB、
  继电器/光耦输入、电源监测、温度、RTC、CAN、RS-485、蜂鸣器、WiFi
  HTTP 和外部 BLE GATT。

## 官方管脚依据

M5Stack 官方 StamPLC 产品资料确认：

- UART2：PWR-485 TX/BOOT G0、RX G39、direction G46；
- CAN：G42/G43；
- 系统 I2C：G15/G13，中断 G14，复位 G3；
- SPI LCD/SD：G7/G8/G9，LCD RS G6、CS G12；
- buzzer：G44；
- StamPLC-Bus custom pins：G40/G41。

因此 UART2 不能用于 HCI。测试构建把 NimBLE host 放到 UART1 H4，
使用 custom G40/G41。该选择保留 RS-485 与 CAN 在同一个 guest 内工作。
查询结果来自 M5Stack 官方 MCP `filter_type=product`。

## 结论

- 状态：`PASS`，scope 为 `simulation-only-not-hardware-validation`。
- StamPLC HCI 镜像保留公开完整底板中的 NVS/PHY，叠加同源 bootloader、
  partition table、app、system FS 和统一探针 VFS。
- WiFi 使用 QEMU ESP32-S3 MAC/DMA 与单固定信道开放虚拟 AP；BLE 使用
  UART1 H4 offload 到外部 Bumble controller/peer。
- 未新增 QEMU 器件 patch；复用已有 StamPLC、TWAI CAN、UART2 PWR-485、
  I2S buzzer、WiFi MAC 和 HCI-UART 数据面。

## 根因与修正

### HCI UART 选择

不能沿用 StackChan 的 UART2 HCI，因为 StamPLC UART2 已被 PWR-485 占用。
新增 `M5STACK_StamPLC-hciuart` variant，将 NimBLE 配置为 UART1、
GPIO40/41、921600 baud、无硬件流控。

### stamina QOM 路径

StamPLC board glue 同时创建两个 PI4IOE 和多个 I2C 器件，child QOM 名称
包含地址后缀。既有矩阵仍使用 `/machine/ina226`、`/machine/lm75` 和
`/machine/aw9523`，导致 QOM set 报 `Device not found`。

修正为：

```text
/machine/ina226-40
/machine/lm75-48
/machine/aw9523-59
/machine/rx8130-32
```

设备选择后，既有三例失败单跑全部 PASS，随后设备组完整 `6/6 PASS`。

### 驱动初始化时序

standalone runner 与 Device Service 均在 guest 发出
`UNIFIED_STAMPLC_IO_CONFIG_READY` 后暂停 CPU，写入 LM75、INA226、
AW9523 和 RX8130 状态，再继续运行，确保 guest 驱动程序读到注入值。

## 改动范围

- 新增 `tests/uiflow2/unified_stamplc/` 探针、runner、镜像合成器和证据；
- 新增 `uiflow2-stamplc-unified` Device Service profile、HTTP 18088、
  CAN/RS485 peer 环境和自动 QOM 注入；
- 增加 StamPLC runtime state、coverage、OpenAPI、设备目录和运行时文档；
- 修正 StamPLC 外设矩阵的带地址 QOM 路径；
- 源码提交
  `7e099d369bee5abede09dc2d30087f87f26ffa1e` 已推送到公开仓库
  `m5agent/m5stack-esp-emulator` 的 `main`。

## 构建环境

```text
macOS Apple Silicon
ESP-IDF 5.5.4
UIFlow2 2.5.3
QEMU 9.2.2 worktree da100c909249926b9f4458f18e4f2d216d08f51a
UIFlow2 board M5STACK_StamPLC
variant hciuart
```

关键 HCI 配置：

```text
CONFIG_BT_CONTROLLER_DISABLED=y
CONFIG_BT_NIMBLE_TRANSPORT_UART=y
CONFIG_BT_NIMBLE_TRANSPORT_UART_PORT=1
CONFIG_BT_NIMBLE_UART_RX_PIN=40
CONFIG_BT_NIMBLE_UART_TX_PIN=41
CONFIG_BT_NIMBLE_HCI_UART_BAUDRATE=921600
CONFIG_BT_NIMBLE_HCI_UART_FLOW_CTRL=0
CONFIG_ESP_INT_WDT_TIMEOUT_MS=10000
```

## 镜像

```text
base image: ab684b9d79d5fc5527be9450c18bee46171ae1b93716492be8aeeede50511470
bootloader: 994d47c08a5c001f61affc7f1d2b3b9f6d1b7f5204b6b45711141c9d839d6ec9
partition:  072d4487e1f5ca2add807b53355f493bbe08612c8eb22bb9bd1f6d57f7d2894d
app:        0f4a1ca5331c7bd4495de0632ce8de1e9239231bda6044724d1ed1374f1b833d
system FS:  d7106060ebd6377583607dc6d8c1363a3b1659ae83a24d7d3da02c2a7f2683e7
result:     e2cb2140e303551cc2a33915ddb0e5d8880f5c85e0e1fee90837f8d0c28dd2d3
size:       8388608 bytes
```

完整分段偏移和大小见
[`evidence/image-provenance.json`](evidence/image-provenance.json)。

## 执行

### standalone

一个 `m5stamplc` QEMU、一个 WiFi user-net、一个 Bumble
controller/peer、一个受控 HTTP fixture、一个 CAN echo peer 和一个
PWR-485 byte peer。runner 使用 `-snapshot`，避免 guest flash 写入改变
源镜像哈希。

连续 `3/3 PASS`。每次检查：

- 240x135 非黑帧，`key:a` 后屏幕 KEY 从 0 变 1；
- AW9523 relay/input、PI4IOE RGB；
- LM75 `37.5C`，INA226 `4.00V/0.25A`，RX8130 日期时间；
- TWAI CAN `0x123/M5CAN!` 与 PWR-485 `M5RS485` loopback；
- G44 buzzer 非静音 PCM；
- WiFi scan、关联、DHCP 与受控 HTTP 200；
- Bumble NUS discovery/subscribe/write、guest RX 和 notify ACK。

### 外设矩阵

首次设备组结果为 `3 PASS / 3 FAIL`，三个失败都由旧 QOM 路径不存在导致。
修正带地址路径后，失败三例单跑 `3/3 PASS`；完整 StamPLC 组随后
`6/6 PASS`，覆盖 peripherals、CAN、RS-485、buzzer、LM75 和 onboard IO。

### 平台回归

```text
platform unit tests: 144/144 PASS
RUNTIME_COVERAGE_OK
PERIPHERAL_CATALOG_OK
```

### Device Service

完整 8 MiB 镜像经 artifact/firmware API 上传，创建一个
`runtime=qemu-ble` lease：

```json
{
  "device_id": "stamplc",
  "runtime": "qemu-ble",
  "ready_marker": "UNIFIED_STAMPLC_READY",
  "network": {
    "profile": "uiflow2-stamplc-unified",
    "attempts": 2
  }
}
```

session `0b4c30f38d054075a8019f065ddbb922`：

- `/network` 返回 `kind=m5stack-stamplc-unified-qemu-proof`、
  `status=PASS`、`hci_transport=UART1 H4`；
- `/frame.png` 在 `key:a` 前后改变；
- `/device-state` 返回 temperature、power-monitor、rtc、io-expander 和
  front-panel；
- evidence ZIP `3114246` bytes，SHA256
  `19f09d737a4e0eb14659690abece833b0c5407f42b9459af157669ed19e0c50b`；
- `stop purge=0` 后会话、末帧和设备态保留。

## 验证结果

| 层级 | 状态 | 依据 |
| --- | --- | --- |
| build | PASS | HCI app、system/user FS、完整 8 MiB 镜像 |
| flash | PASS | Device Service 校验完整镜像并复制到 session 隔离 flash |
| transport | PASS | WiFi DMA/DHCP/HTTP、UART1 H4、CAN、UART2 RS-485 |
| device_response | PASS | HTTP 200、guest BLE RX、notify ACK、按键/总线 marker |
| data_behavior | PASS | 帧变化、LM75/INA226/RTC QOM、CAN/RS-485 回环、PCM |
| visual_or_physical | PASS | 240x135 非黑帧与按键后状态改变；仅仿真 |
| review | PASS | 144/144 单测、coverage/catalog/profile 校验 |
| delivery | PASS | 源码 `7e099d3` 已推送公开 `main` |

## 验证边界

- 没有真机执行，不满足外部公开发布所需的实机验证门。
- 公网 DNS、TLS 和任意 Internet 访问未验证；DHCP 与受控 HTTP 只证明
  QEMU user-net 到本地 fixture 的数据面。
- WiFi 为单固定信道开放 AP；没有 WPA2/WPA3、多信道或 RF 模型。
- BLE 为 HCI-UART offload 加外部 Bumble，不是原生 ESP32-S3
  controller/radio。
- 继电器、光耦输入、CAN 收发器和 RS-485 只验证协议/寄存器/数据面，
  没有真实电气隔离、触点、终端电阻、线缆或噪声验证。
- 当前里程碑 full 67-case matrix 未由本记录重跑。

## 风险与回滚

- GPIO40/41 固定给 HCI UART；若扩展端口需要复用，应同步修改固件、
  QEMU serial 连接和测试。
- 设备组矩阵中的 I2C 模型 QOM 路径带地址后缀；不要把 StackChan 的
  `/machine/ina226` 等无后缀路径复制到 StamPLC。
- 回滚源码提交：
  `7e099d369bee5abede09dc2d30087f87f26ffa1e`。
- 本记录未执行不可逆硬件操作。
