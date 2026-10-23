# Cardputer ADV unified QEMU runtime 报告

## 背景

- 来源：用户不接受板级 QEMU 与独立网络/BLE lane 拼接后称为完整模拟机。
- 需求：同一固件、同一 QEMU guest 同时运行显示、键盘、IMU、音频、WiFi
  和 BLE，并通过一个 Device Service lease 输出统一证据。
- 顺序：StickS3、CoreS3 之后，第三个热门设备为 Cardputer ADV。

## 结论

- 状态：`PASS`，scope 为 `simulation-only-not-hardware-validation`。
- 根因/关键判断：
  - Cardputer ADV 的 GPIO33-38 被 ST7789V2 显示链路占用，原计划 UART1
    GPIO32/33 会与屏幕冲突；改为 GPIO15/16。
  - 过长 BLE advertising name 超过广播负载，导致 `OSError(-18)`。
  - 超过默认 attribute 长度的 BLE payload 无法触发 guest GATTS write；
    改为 `M5_CPTR_ADV` 后 NUS 双向数据闭环。
  - Cardputer 的 MicroPython console 不直接落在 UART0 capture 上；统一探针
    显式使用 UART0 输出审计 marker。
- 改动范围：Cardputer unified probe/runner、Device Service profile、
  BMI270 runtime state、runtime coverage、OpenAPI 和统一运行时文档。

## 证据

### 代码或配置

```text
Device Service profile: uiflow2-cardputer-adv-unified
Guest machine: m5cardputeradv
WiFi NIC: misc.esp32s3.wifi at 0x60033000
BLE transport: UART1 H4 on GPIO15/16 -> Bumble
Band name: M5-CPTR-ADV-UNIFIED
Band payload: M5_CPTR_ADV
Controlled HTTP: port 18082
QOM: /machine/bmi270
```

完整镜像保留官方 8 MiB flash 布局，替换匹配的 HCI-UART bootloader、app、
system FS 和 probe VFS。应用使用 `CONFIG_BT_CONTROLLER_DISABLED=y`，
NimBLE host 经 UART1 H4 与外部 Bumble controller 通信。

### 执行

- 环境：macOS Apple Silicon；QEMU 9.2.2；UIFlow2 v2.5.3；Bumble；无真机。
- 构建：使用 `USER_C_MODULES=cmodules/cmodules.cmake` 构建 HCI-UART app。
- standalone：一个 `m5cardputeradv` QEMU、一个 WiFi user-net、一个 Bumble
  controller/peer、一个受控 HTTP fixture。
- Device Service：上传完整镜像，创建 `runtime=qemu-ble` session，在同一
  session 查询 frame、input、device-state、network 和 evidence。
- 停止：`DELETE ...?purge=0`，停止后仍可读取历史、末帧和设备状态。

## 验证结果

| 层级 | 状态 | 依据 |
| --- | --- | --- |
| build | PASS | Cardputer ADV HCI-UART app 和 8 MiB 完整镜像构建成功 |
| flash | PASS | Device Service 校验完整镜像并作为唯一 MTD drive 启动 |
| transport | PASS | WiFi DMA/DHCP/HTTP、UART1 H4、BLE NUS 均真实收发 |
| device_response | PASS | HTTP 200；BLE write 后 guest RX 和 notify ACK |
| data_behavior | PASS | `key:a` 前后 frame hash 改变；BMI270 QOM 可读；PCM 非静音 |
| visual_or_physical | PASS | 240x135 非黑帧，按键后 8372 -> 8350 非黑像素且哈希改变；仅仿真 |
| review | PASS | 139/139 单测；coverage/catalog/profile 校验 |
| delivery | PASS | 源码已推送；本记录随后由 publish 脚本推送 |

Device Service `/network` 返回
`kind=m5stack-cardputer-adv-unified-qemu-proof`、`status=PASS`。evidence ZIP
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
- 本轮没有重跑 full peripheral 和全部 UI matrix。
- 不得从同为 ESP32-S3 推断 StopWatch、NanoC6/Nesso N1 或 Core2 通过。

## 风险与回滚

- HCI UART 必须避开 Cardputer ADV 的 GPIO33-38 显示总线，当前固定为
  GPIO15/16。
- BLE name 与 payload 受 legacy advertising / default attribute length
  约束；更长内容需要扩展广播和协商 MTU。
- QEMU S3 NIC 依赖 `qemu-core2-openmac-wifi/0001` 与
  `0019-esp32s3-wifi-mac.patch`；patch SHA256 为
  `027e3a4a39bd68b9c86ed260b4a2155c8229421627307f578cdc22bac8cc16c2`。
- 回滚：回退源码提交
  `fd90fd7426185bf85a8214c5f00ca0339444d7a4`；不重置共享 QEMU worktree。
- 未执行不可逆硬件操作。
