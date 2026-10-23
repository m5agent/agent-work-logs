# CoreS3 unified QEMU runtime 报告

## 背景

- 来源：用户要求固件审查面对的是完整模拟设备，不能把 QEMU 板级外设和独立
  `esp-emu` 网络/BLE lane 拼接后称为一台模拟机。
- 现象或需求：同一份固件、同一个 QEMU guest 应同时运行显示、触摸、电源、
  IMU、音频、WiFi 和 BLE，并通过一个 Device Service lease 输出统一证据。
- 目标：在 StickS3 之后完成 CoreS3，再按热门设备继续迁移；Tab5 暂不处理。

## 结论

- 状态：`PASS`，scope 为 `simulation-only-not-hardware-validation`。
- 关键判断：CoreS3 可复用 StickS3 已验证的 ESP32-S3 MAC/DMA 数据面；缺口在
  CoreS3 HCI-UART 探针、Device Service profile、QOM 状态登记、并发 HTTP
  端口和失败会话资源释放。
- 改动范围：CoreS3 unified probe/runner、Device Service profile 与 evidence、
  AXP2101/BMI270 runtime state、独立 CoreS3 HTTP fixture 端口、失败会话清理、
  runtime coverage、OpenAPI 和网络架构文档。

## 证据

### 代码或配置

```text
Device Service profile: uiflow2-cores3-unified
Guest machine: m5cores3
WiFi NIC: misc.esp32s3.wifi at 0x60033000
BLE transport: UART1 H4 -> Bumble controller + external peer
Controlled HTTP: port 18081 (StickS3 remains 18080)
QOM: /machine/axp2101, /machine/bmi270
```

CoreS3 测试镜像保留完整 16 MiB flash 布局，只替换匹配的 HCI-UART 应用和
LittleFS user files。统一固件内部关闭 SoC BT controller，把 NimBLE host 的
H4 数据经 UART1 送到 host-side Bumble controller。

### 执行

- 环境：macOS Apple Silicon；QEMU 9.2.2；UIFlow2 v2.5.3；Bumble；无真机。
- 构建：CoreS3 UIFlow2 HCI-UART 应用构建成功，组合成 16 MiB 完整镜像。
- standalone：一个 `m5cores3` QEMU、一个 WiFi user-net、一个 Bumble
  controller/peer、一个受控 HTTP fixture。
- Device Service：上传完整镜像，创建 `runtime=qemu-ble` session，在同一个
  session 查询 `/network`、`/frame.png`、`/input`、`/device-state`、`/evidence`。
- 停止：`DELETE ...?purge=0`，停止后仍可读取 session、frame、device state 和事件。

## 验证结果

| 层级 | 状态 | 依据 |
| --- | --- | --- |
| build | PASS | CoreS3 HCI-UART app 和 16 MiB 完整镜像构建完成 |
| flash | PASS | Device Service 校验完整镜像并作为唯一 MTD drive 启动 |
| transport | PASS | WiFi DMA/DHCP/HTTP、UART1 H4、BLE NUS 数据均真实收发 |
| device_response | PASS | HTTP 200；BLE write 后有 guest RX 和 notify ACK |
| data_behavior | PASS | 触摸前后 frame hash 改变；AXP2101/BMI270 QOM 可读；PCM 非静音 |
| visual_or_physical | PASS | 320x240 非黑帧，触摸后 16794 -> 16782 非黑像素且哈希改变；仅仿真 |
| review | PASS | 137/137 单测；coverage/catalog/profile 校验；patch replay |
| delivery | PASS | 源码已推送；本记录随后由 publish 脚本推送 |

Device Service 的 `/network` 返回
`kind=m5stack-cores3-unified-qemu-proof`、`status=PASS`。evidence ZIP 包含
serial、frame、audio PCM、QOM snapshot、network JSON、BLE peer log 和 manifest。

## 验证边界

- 没有真机执行，因此不满足外部公开发布所需的实机验证门。
- 公网 DNS、TLS、证书校验、真实 WebSocket/API 和任意 Internet 访问未验证；
  `10.0.2.15` 和受控 HTTP 只能证明 QEMU user-net 到本地 fixture 的数据面。
- WiFi 只有单固定信道开放虚拟 AP；没有 WPA2/WPA3、错误密码、多信道、RF
  rate/RSSI 或共存模型。
- BLE 是 HCI-UART offload 加外部 Bumble controller/peer；不是原生
  ESP32-S3 controller/radio，也未验证 pairing/security/throughput。
- 本轮没有重跑 67 个外设 case 和全部设备 UI 矩阵；CoreS3 此前外设数据面的
  既有验证不作为本轮完整回归结果。
- 除 StickS3 和 CoreS3 外，其余热门设备仍是 `NOT RUN`；不得从相同 SoC
  推断整机 PASS。

## 风险与回滚

- `misc.esp32s3.wifi` 依赖 `qemu-core2-openmac-wifi/0001` 导入的共享 WLAN
  状态机；当前 patch SHA256 为
  `027e3a4a39bd68b9c86ed260b4a2155c8229421627307f578cdc22bac8cc16c2`。
- 在临时基线 worktree 中按 `0003 -> openmac -> 0019` 顺序 forward apply
  PASS，随后 reverse check 也 PASS。
- HTTP fixture 端口按设备显式分配，避免 CoreS3 与 StickS3 并发时争用
  `18080`。若继续增加设备，应继续分配独立端口或改为可注入的 guestfwd。
- 回滚：回退源码提交
  `4c21eba288d07e13e795ba42328315ea30a8b2dd`；不修改或回退共享 QEMU
  worktree 中其他任务的外设改动。
- 未执行不可逆硬件操作。
