# PaperMono unified QEMU runtime 报告

## 背景

- 来源：用户要求固件审查平台在同一 QEMU guest 中运行板级外设、WiFi 和
  BLE，而不是拼接多个模拟进程。
- 前序：StickS3、CoreS3、Cardputer ADV、StopWatch、AtomS3R 和
  PaperColor 已按同一契约完成。
- 目标：PaperMono 使用一个完整固件、一个 QEMU guest 和一个 Device
  Service lease，同时证明电子纸/触摸/按键/电源/IMU/RTC/RGB/音频、WiFi
  HTTP 和外部 BLE GATT。

## 结论

- 状态：`PASS`，scope 为 `simulation-only-not-hardware-validation`。
- PaperMono HCI-UART 镜像保留公开完整底板中的 NVS/PHY，叠加同源
  bootloader、partition table、app、system FS 和统一探针 VFS。
- WiFi 使用 QEMU ESP32-S3 MAC/DMA 与单固定信道开放虚拟 AP；BLE 使用
  UART1 H4 offload 到外部 Bumble controller/peer。
- 未新增 QEMU 器件 patch；复用既有 PaperMono、I2S、WiFi MAC 和
  HCI-UART 数据面。

## 根因与修正

### 构建

首次 PaperMono HCI 构建在 UIFlow2 `M5Unified` qstr 阶段失败。Makefile
命令行的 `CMAKE_ARGS` 覆盖了默认值，连带丢失 `-DUSER_C_MODULES`。
构建时显式保留：

```text
-DMICROPY_BOARD_VARIANT=hciuart
-DUSER_C_MODULES=<repo>/cmodules/cmodules.cmake
```

随后 app 和文件系统构建成功。

### 探针启动

早期统一探针在 `M5.begin()` 前导入 PaperMono RGB 辅助模块；该模块不在
最终 VFS 中，ImportError 发生在审计 UART 建立之前，因此串口没有应用
标记。最终探针移除构建外依赖，先用官方 `M5.Led` API完成 RGB 路径；
模块级 RGB 寄存器回读继续由独立 `papermono-rgb` 外设矩阵覆盖。

### 输入

standalone runner 三次均在第一次触摸和按键注入后产生 guest marker 与
帧变化。Device Service 第一次触摸请求被 API 接受但 guest 未产生 marker；
重复一次触摸后 guest 输出坐标并重绘。该次服务会话按“重复触摸后通过”
记录，不把主机 API 的 `accepted=true` 当作设备侧输入证据。

## 改动范围

- 新增 `tests/uiflow2/unified_papermono/` 探针、镜像合成器、runner 和证据；
- Device Service 增加 `uiflow2-papermono-unified` profile、HTTP 18086、
  ready/BLE/HTTP markers 和 PaperMono runtime state；
- coverage、QEMU profile、OpenAPI 与统一运行时文档更新；
- 源码提交
  `af9b44e3e2b35d9daacd25f882e0120c79225b3b`。

## 构建环境

```text
macOS Apple Silicon
ESP-IDF 5.5.4
UIFlow2 2.5.3
QEMU 9.2.2 worktree 32d86576e783988fef1a489cb362dfda92a7aeda
UIFlow2 board M5STACK_PaperMono
variant hciuart
```

HCI 配置：

```text
CONFIG_BT_CONTROLLER_DISABLED=y
CONFIG_BT_NIMBLE_TRANSPORT_UART=y
CONFIG_BT_NIMBLE_TRANSPORT_UART_PORT=1
CONFIG_BT_NIMBLE_UART_RX_PIN=32
CONFIG_BT_NIMBLE_UART_TX_PIN=33
CONFIG_BT_NIMBLE_HCI_UART_BAUDRATE=921600
CONFIG_BT_NIMBLE_HCI_UART_FLOW_CTRL=0
```

审计 UART 为 UART0 TX/RX=GPIO43/44。它与电子纸 SPI、共享 I2C、
触摸 IRQ、按键、扬声器、PDM 和 LoRa SPI 管脚不冲突。

## 镜像

```text
base image: f3da049b65b5a3899d3484594e3bede92a0928e5217fa260925951a777447b05
app:        d0973fa503d98cc4b17856e6b00887d908075ca656eb1212d58e184fe569135f
result:     d628edf99407785a4251f575a501d43b2c3bc7a1e1c690f938ca721f93278655
size:       16777216 bytes
```

完整分段偏移、大小和 SHA256 见
[`evidence/image-provenance.json`](evidence/image-provenance.json)。

## 执行

### standalone

一个 `m5papermono` QEMU、一个 WiFi user-net、一个 Bumble
controller/peer、一个受控 HTTP fixture。runner 使用 QEMU `-snapshot`，
避免 guest flash 写入改变源镜像哈希。

连续运行 `3/3 PASS`。每次均检查：

- 480x800 非黑帧，触摸和按键后帧 SHA256 改变；
- M5PM1 `vbat-mv=4000`、IP2315 charging、BMI270 QOM；
- RX8130 guest 读写与走时；
- RGB 官方 API、GPIO42 非静音 PCM；
- WiFi scan/关联/DHCP 与 HTTP 200；
- Bumble NUS 双向数据。

### 外设矩阵

`run_peripheral_matrix.py --device papermono`：`6/6 PASS`。覆盖
peripherals、buzzer、PDM mic、RGB、NFC 和 SX1262 LoRa。它们各自在
独立设备用例中通过，不据此声称都已经在统一 guest 内并行运行。

### Device Service

完整 16 MiB 镜像经 artifact/firmware API 上传，创建：

```json
{
  "device_id": "papermono",
  "runtime": "qemu-ble",
  "network": {
    "profile": "uiflow2-papermono-unified",
    "attempts": 2
  }
}
```

session `a2a55a5a0180444599db43584062594f` 的 `/network` 返回
`kind=m5stack-papermono-unified-qemu-proof`、`status=PASS`。
帧、设备状态、事件、serial 和 evidence ZIP 均从同一 session 获取。
`POST /stop` 使用 `purge=0`，停止后历史、末帧和设备状态可读。

## 验证结果

| 层级 | 状态 | 依据 |
| --- | --- | --- |
| build | PASS | HCI app、system/user FS 和 16 MiB 镜像 |
| flash | PASS | Device Service 校验完整镜像并复制到 session 隔离 flash |
| transport | PASS | WiFi DMA/DHCP/HTTP、UART1 H4、BLE NUS |
| device_response | PASS | HTTP 200、guest BLE RX、notify ACK、触摸/按键 marker |
| data_behavior | PASS | 帧变化、IMU/RTC/电源状态、PCM 非静音 |
| visual_or_physical | PASS | 480x800 三色非黑帧，触摸和按键后变化；仅仿真 |
| review | PASS | 142/142 单测、coverage/catalog/profile 校验 |
| delivery | PASS | 源码 `af9b44e` 已推送 |

## 验证边界

- 没有真机执行，不满足外部公开发布所需的实机验证门。
- 公网 DNS、TLS 和任意 Internet 访问未验证；DHCP 与受控 HTTP 只证明
  QEMU user-net 到本地 fixture 的数据面。
- WiFi 为单固定信道开放 AP；没有 WPA2/WPA3、多信道或 RF 模型。
- BLE 为 HCI-UART offload 加外部 Bumble，不是原生 ESP32-S3
  controller/radio。
- SSD1677 波形只按 QEMU 面板模型验证；没有真实刷新时间、温度补偿或
  灰度测量。
- Device Service 第一次触摸注入未产生 guest 反馈，重复触摸后通过；
  standalone 三次首触均通过。
- 当前里程碑 full 67-case matrix 未由本记录重跑。

## 风险与回滚

- GPIO32/33 固定给 HCI UART；若后续外设占用，需要同步修改固件配置、
  QEMU chardev 和测试。
- GPIO43/44 用于审计 UART；不能同时分配给板级外设。
- 回滚源码提交：
  `af9b44e3e2b35d9daacd25f882e0120c79225b3b`。
- 本记录未执行不可逆硬件操作。
