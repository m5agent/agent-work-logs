# StopWatch unified QEMU runtime 报告

## 背景

- 来源：用户要求固件审查平台在同一 QEMU guest 中运行板级外设、WiFi 和
  BLE，而不是拼接多个模拟进程。
- 前序：StickS3、CoreS3、Cardputer ADV 已按同一契约完成。
- 目标：StopWatch 使用一个完整固件、一个 QEMU guest 和一个 Device Service
  lease，同时证明显示/触摸/电源/IMU/音频、WiFi DHCP/HTTP 和外部 BLE GATT。

## 结论

- 状态：`PASS`，scope 为 `simulation-only-not-hardware-validation`。
- 关键根因：
  - StopWatch 的 AW8737A 功放使能来自 M5IOE1 G10
    `GPIO_OUT_H(0x06)` bit 1。
  - M5PM1 的 G3 `GPIO_OUT(0x11)` bit 3 是 StickS3 路径；用它检查
    StopWatch 会得到错误的 `pa-enabled=false`。
  - 原探针在 WiFi/BLE 完成前启动 1 秒 tone，最终 QOM 采样时音频已停止。
    修复后由真实 `Speaker.tone()` 保持音频 PA 会话，并从 M5IOE1 读取状态。
- 改动范围：M5IOE1 QOM PA 状态、StopWatch 统一探针/runner、Device Service
  profile、StopWatch runtime state、coverage、OpenAPI 和运行时文档。

## 证据

### 代码或配置

```text
Device Service profile: uiflow2-stopwatch-unified
Guest machine: m5stopwatch
WiFi NIC: misc.esp32s3.wifi
BLE transport: UART1 H4 on GPIO32/33 -> Bumble
Band name: M5-STOPWATCH-UNIFIED
Band payload: M5_STOPWATCH_U
Controlled HTTP: port 18083
Power QOM: /machine/m5pm1
PA QOM: /machine/m5ioe1 pa-enabled
IMU QOM: /machine/bmi270
```

完整镜像保留 StopWatch 16 MiB flash 布局，替换匹配的 HCI-UART
bootloader、app、system FS 和 probe VFS。应用使用
`CONFIG_BT_CONTROLLER_DISABLED=y`，NimBLE host 经 UART1 H4 与外部
Bumble controller 通信。

### 执行

- 环境：macOS Apple Silicon；QEMU 9.2.2；UIFlow2 v2.5.3；Bumble；
  无真机。
- standalone：一个 `m5stopwatch` QEMU、一个 WiFi user-net、一个 Bumble
  controller/peer、一个受控 HTTP fixture。
- 连续复跑：原始工作区 `2/2 PASS`，隔离提交工作树再 `1/1 PASS`。
- Device Service：上传完整镜像，创建 `runtime=qemu-ble` session，在同一
  session 查询 frame、touch input、device-state、network 和 evidence。
- 停止：`DELETE ...?purge=0`，停止后仍可读取历史、末帧和设备状态。

## 验证结果

| 层级 | 状态 | 依据 |
| --- | --- | --- |
| build | PASS | StopWatch HCI-UART app 和 16 MiB 完整镜像构建成功 |
| flash | PASS | Device Service 校验完整镜像并作为唯一 MTD drive 启动 |
| transport | PASS | WiFi DMA/DHCP/HTTP、UART1 H4、BLE NUS 均真实收发 |
| device_response | PASS | HTTP 200；BLE write 后 guest RX 和 notify ACK |
| data_behavior | PASS | 触摸前后 frame hash 改变；PA/vbat/IMU QOM 正确；PCM 非静音 |
| visual_or_physical | PASS | 466x466 非黑帧，触摸后 18397 -> 18375 非黑像素且哈希改变；仅仿真 |
| review | PASS | 137/137 单测；coverage/catalog/profile 校验 |
| delivery | PASS | 源码提交 `3c57394` 已推送 |

Device Service `/network` 返回
`kind=m5stack-stopwatch-unified-qemu-proof`、`status=PASS`。evidence ZIP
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
- 不得从同为 ESP32-S3 推断 NanoC6/Nesso N1、Core2 或 Tab5 通过。

## 风险与回滚

- M5PM1 与 M5IOE1 的 PA 属性不能互换；StopWatch 必须读取
  `/machine/m5ioe1 pa-enabled`。
- QEMU 补丁依赖现有 M5IOE1 模型和 S3 WiFi MAC/DMA 前置补丁。
- 回滚：回退源码提交
  `3c573947e03c6be832161ed7a04f1c4affa9229d`；QEMU 侧可 reverse-apply
  `0001-m5ioe1-pa-output-state.patch`，不要重置共享 QEMU worktree。
- 未执行不可逆硬件操作。
