# StickS3 unified QEMU runtime 报告

## 背景

- 来源：用户指出此前把 QEMU 板级 lane 与独立网络 lane 分开测试，不能证明一台完整模拟设备。
- 现象或需求：同一固件应在一个 QEMU guest 中同时运行显示、按键、IMU、音频、WiFi 和 BLE。
- 目标：通过一个 Device Service lease 产出统一证据，同时保留串口、framebuffer、QOM、网络和外部 peer。

## 结论

- 状态：`PASS`，scope 为 simulation-only。
- 关键判断：S3 的缺口不只是 PHY stub；还需要 S3 专用 MAC/DMA 寄存器、
  RX descriptor、RX metadata、TX descriptor、中断事件和 QEMU user-net 连接。
- 改动范围：新增 QEMU `misc.esp32s3.wifi`；复用 OpenMAC WLAN frame
  state machine；新增统一 StickS3 probe、standalone runner、Device Service
  profile、受控 HTTP fixture、合并 evidence 和文档。

## 证据

### 代码或配置

```text
QEMU device: misc.esp32s3.wifi at 0x60033000
RX registers: 0x88 / 0x8c / 0x90
TX register: 0xd08
IRQ event/clear: 0x60033c3c / 0x60033c40
Device Service: runtime=qemu-ble
Profile: uiflow2-sticks3-unified
BLE: NimBLE H4 over UART1 to Bumble
```

S3 RX metadata 使用 IDF 5.5.4 对应的 52-byte layout；S3 的 address/BSSID match
bits 位于公开头文件保留的 word 0 高位。模型按真实 descriptor 读写 guest
RAM，并把中断送入 `ETS_WIFI_MAC_INTR_SOURCE`。

### 执行

- 环境：macOS Apple Silicon；QEMU 9.2.2；UIFlow2 v2.5.3；Bumble；无真机。
- 构建：StickS3 UIFlow2 HCI-UART 构建成功；app size `0x4bb8f0`。
- 统一 runner：一个 QEMU、一个固定 AP、一个 Bumble controller、一个 HTTP fixture。
- Device Service：上传完整 8 MiB 镜像，创建 `runtime=qemu-ble` session，
  在同一 session 查询 `/network`、`/device-state`、`/frame.png`、`/input`
  和 `/evidence`。

## 验证结果

| 层级 | 状态 | 依据 |
| --- | --- | --- |
| build | PASS | HCI-UART app、bootloader 和 8 MiB 镜像构建/校验成功 |
| flash | PASS | Device Service 完整镜像校验后作为唯一 MTD drive 启动 |
| transport | PASS | WiFi DMA、DHCP、HTTP、UART1 H4 和 BLE NUS 数据均真实收发 |
| device_response | PASS | `scan=1`、DHCP `10.0.2.15`、HTTP 200、BLE GATT write+notify ACK |
| data_behavior | PASS | A 键前后 frame hash 改变；IMU/Power QOM；PCM 非静音 |
| visual_or_physical | PASS | 135x240 非黑帧 `8076`/`8054` 非黑像素、31 色；仅仿真 |
| review | PASS | OpenAPI、API 文档、runtime coverage 和 patch replay 检查 |
| delivery | PASS | 源码提交已推送；本记录随后由 publish 脚本推送 |

## 验证边界

- WiFi 只有单固定信道开放虚拟 AP；没有 WPA2/WPA3、wrong-password、多信道、
  DNS、公网、真实 PHY/rate/RSSI 或 RF 时序。
- BLE 使用 NimBLE HCI-UART 测试构建和 Bumble；不是原生 ESP32-S3
  controller/radio，也不验证 pairing/security/throughput。
- 13 设备 UI 矩阵为 `12 PASS + Core2 FAIL`。Core2 串口到 `CORE2_LOOP`
  且收到触摸事件，但既有触摸后像素断言未通过；本记录不声称修复 Core2。
- 没有真机执行；不满足外部公开发布所需的实机验证门。

## 风险与回滚

- QEMU patch 依赖 `qemu-core2-openmac-wifi` 导入的共享 WLAN 文件；顺序已写入
  patch README。
- patch 已通过 forward apply check 和当前 worktree reverse check。
- 回滚：对该 worktree 反向应用 `patches/0001-esp32s3-wifi-mac.patch`，并回退源码提交
  `6ca9f83d941a88d2e777c9aa6d188abb9f1ce950`。
- 未执行不可逆硬件操作。
