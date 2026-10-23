# PaperColor unified QEMU runtime 报告

## 背景

- 来源：用户要求固件审查平台在同一 QEMU guest 中运行板级外设、WiFi 和
  BLE，而不是拼接多个模拟进程。
- 前序：StickS3、CoreS3、Cardputer ADV、StopWatch、AtomS3R 已按同一契约完成。
- 目标：PaperColor 使用一个完整固件、一个 QEMU guest 和一个 Device
  Service lease，同时证明 e-paper/按键/电源/传感器/音频、WiFi HTTP 和外部
  BLE GATT。

## 结论

- 状态：`PASS`，scope 为 `simulation-only-not-hardware-validation`。
- 关键根因：
  - PaperColor 的 e-paper DC 是 GPIO43。
  - 初始统一探针把审计日志 UART0 TX 也放在 GPIO43；UART 初始化后 DC
    被重映射，绘图命令只留下白色底图。
  - 日志改到 GPIO44/45 后，完整 Spectra 6 画面和按键局部刷新恢复正常。
- 改动范围：PaperColor 统一探针/runner、Device Service profile、
  PaperColor runtime state、coverage、OpenAPI 和运行时文档。无需新增
  QEMU patch。

## 证据

### 代码或配置

```text
Device Service profile: uiflow2-papercolor-unified
Guest machine: m5papercolor
WiFi NIC: misc.esp32s3.wifi
BLE transport: UART1 H4 on GPIO32/33 -> Bumble
Band name: M5-PAPERCOLOR-UNIFIED
Band payload: M5_PAPERCOLOR_U
Controlled HTTP: port 18085
Power QOM: /machine/m5pm1
Sensor QOM: /machine/sht40
EPD DC: GPIO43
Audit UART TX/RX: GPIO44/45
```

PaperColor HCI-UART 构建使用 `CONFIG_BT_CONTROLLER_DISABLED=y`，NimBLE
host 经 UART1 H4 与外部 Bumble controller 通信。完整 16 MiB 镜像保留
PaperColor flash 布局，替换 HCI-UART bootloader、app、system FS 和 probe
VFS。

### 执行

- 环境：macOS Apple Silicon；QEMU 9.2.2；UIFlow2 v2.5.3；Bumble；
  无真机。
- standalone：一个 `m5papercolor` QEMU、一个 WiFi user-net、一个 Bumble
  controller/peer、一个受控 HTTP fixture。
- 连续复跑：原始工作区 `2/2 PASS`，隔离提交工作树再 `1/1 PASS`。
- Device Service：上传完整镜像，创建 `runtime=qemu-ble` session，在同一
  session 查询 frame、key input、device-state、network 和 evidence。
- 停止：`DELETE ...?purge=0`，停止后仍可读取历史、末帧和设备状态。

## 验证结果

| 层级 | 状态 | 依据 |
| --- | --- | --- |
| build | PASS | PaperColor HCI-UART app 和 16 MiB 完整镜像构建成功 |
| flash | PASS | Device Service 校验完整镜像并作为唯一 MTD drive 启动 |
| transport | PASS | WiFi DMA/DHCP/HTTP、UART1 H4、BLE NUS 均真实收发 |
| device_response | PASS | HTTP 200；BLE write 后 guest RX 和 notify ACK |
| data_behavior | PASS | 按键前后 frame hash 改变；M5PM1/SHT40 QOM 正确；PCM 非静音 |
| visual_or_physical | PASS | 400x600 五种颜色非黑帧，按键后 218470 -> 218487 非黑像素；仅仿真 |
| review | PASS | 141/141 单测；coverage/catalog/profile 校验 |
| delivery | PASS | 源码提交 `d79487c` 已推送 |

Device Service `/network` 返回
`kind=m5stack-papercolor-unified-qemu-proof`、`status=PASS`。evidence ZIP
包含 serial、frame、audio PCM、QOM snapshot、network JSON、BLE peer log
和 manifest。

## 验证边界

- 没有真机执行，不满足外部公开发布所需的实机验证门。
- 公网 DNS、TLS、证书校验和任意 Internet 访问未验证；`10.0.2.15` 与受控
  HTTP 只证明 QEMU user-net 到本地 fixture 的数据面。
- WiFi 为单固定信道开放虚拟 AP；没有 WPA2/WPA3、错误密码、多信道或 RF
  模型。
- BLE 为 HCI-UART offload 加外部 Bumble controller/peer，不是原生
  ESP32-S3 controller/radio。
- Spectra 6 波形仅按 QEMU 面板模型验证，不包含真实刷新时间、颜色偏差或
  温度补偿。
- 本轮没有重跑 full peripheral 和全部 UI matrix。
- 不得从同为 ESP32-S3 推断 NanoC6/Nesso N1、Core2 或 Tab5 通过。

## 风险与回滚

- GPIO43 不得用于 PaperColor 调试 UART；当前固定使用 GPIO44/45。
- HCI UART1 固定使用 GPIO32/33；若后续外设占用这些引脚，需要重新选择并
  更新探针、UART 配置和 QEMU chardev。
- 回滚：回退源码提交
  `d79487cf19191c42a06294be06cc2acdf146144f`。本里程碑没有新增 QEMU
  patch，复用现有 S3 WiFi MAC/DMA 前置补丁。
- 未执行不可逆硬件操作。
