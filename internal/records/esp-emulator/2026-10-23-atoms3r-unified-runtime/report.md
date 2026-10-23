# AtomS3R unified QEMU runtime 报告

## 背景

- 来源：用户要求固件审查平台在同一 QEMU guest 中运行板级外设、WiFi 和
  BLE，而不是拼接多个模拟进程。
- 前序：StickS3、CoreS3、Cardputer ADV、StopWatch 已按同一契约完成。
- 目标：AtomS3R 使用一个完整固件、一个 QEMU guest 和一个 Device Service
  lease，同时证明显示/按键/IMU/磁力计/RGB、WiFi DHCP/HTTP 和外部 BLE GATT。

## 结论

- 状态：`PASS`，scope 为 `simulation-only-not-hardware-validation`。
- 关键判断：
  - AtomS3R 与其他 S3 板共享 `misc.esp32s3.wifi` MAC/DMA 模型。
  - GPIO32/33 与 128x128 显示、GPIO41 按键和内部 I2C 设备不冲突，可直接
    作为 UART1 H4 到 Bumble。
  - LP5562 由固件经外部 I2C1 写入 PWM，再通过 `/machine/lp5562` 读取
    `0x80/0x40/0x20`；不是 Python 侧伪造状态。
  - BMM150 和 BMI270 分别从真实 I2C 数据路径读取并由 runtime-state probe
    输出。
- 改动范围：AtomS3R 统一探针/runner、Device Service profile、AtomS3R
  runtime state、coverage、OpenAPI 和运行时文档。无需新增 QEMU patch。

## 证据

### 代码或配置

```text
Device Service profile: uiflow2-atoms3r-unified
Guest machine: m5atoms3r
WiFi NIC: misc.esp32s3.wifi
BLE transport: UART1 H4 on GPIO32/33 -> Bumble
Band name: M5-ATOMS3R-UNIFIED
Band payload: M5_ATOMS3R_U
Controlled HTTP: port 18084
IMU QOM: /machine/bmi270
Magnetometer QOM: /machine/bmm150
RGB QOM: /machine/lp5562
```

AtomS3R HCI-UART 构建使用 `CONFIG_BT_CONTROLLER_DISABLED=y`，NimBLE host
经 UART1 H4 与外部 Bumble controller 通信。完整 8 MiB 镜像保留 AtomS3R
flash 布局，替换 HCI-UART bootloader、app、system FS 和 probe VFS。

### 执行

- 环境：macOS Apple Silicon；QEMU 9.2.2；UIFlow2 v2.5.3；Bumble；
  无真机。
- standalone：一个 `m5atoms3r` QEMU、一个 WiFi user-net、一个 Bumble
  controller/peer、一个受控 HTTP fixture。
- 连续复跑：原始工作区 `2/2 PASS`，隔离提交工作树再 `1/1 PASS`。
- Device Service：上传完整镜像，创建 `runtime=qemu-ble` session，在同一
  session 查询 frame、key input、device-state、network 和 evidence。
- 停止：`DELETE ...?purge=0`，停止后仍可读取历史、末帧和设备状态。

## 验证结果

| 层级 | 状态 | 依据 |
| --- | --- | --- |
| build | PASS | AtomS3R HCI-UART app 和 8 MiB 完整镜像构建成功 |
| flash | PASS | Device Service 校验完整镜像并作为唯一 MTD drive 启动 |
| transport | PASS | WiFi DMA/DHCP/HTTP、UART1 H4、BLE NUS 均真实收发 |
| device_response | PASS | HTTP 200；BLE write 后 guest RX 和 notify ACK |
| data_behavior | PASS | 按键前后 frame hash 改变；IMU/磁力计/LP5562 QOM 正确 |
| visual_or_physical | PASS | 128x128 非黑帧，按键后 4190 -> 4168 非黑像素且哈希改变；仅仿真 |
| review | PASS | 139/139 单测；coverage/catalog/profile 校验 |
| delivery | PASS | 源码提交 `40b98d1` 已推送 |

Device Service `/network` 返回
`kind=m5stack-atoms3r-unified-qemu-proof`、`status=PASS`。evidence ZIP
包含 serial、frame、QOM snapshot、network JSON、BLE peer log 和 manifest。

## 验证边界

- 没有真机执行，不满足外部公开发布所需的实机验证门。
- 公网 DNS、TLS、证书校验和任意 Internet 访问未验证；`10.0.2.15` 与受控
  HTTP 只证明 QEMU user-net 到本地 fixture 的数据面。
- WiFi 为单固定信道开放虚拟 AP；没有 WPA2/WPA3、错误密码、多信道或 RF
  模型。
- BLE 为 HCI-UART offload 加外部 Bumble controller/peer，不是原生
  ESP32-S3 controller/radio。
- IR 只保留既有寄存器/时序模拟；实物距离和方向特性未验证。
- 本轮没有重跑 full peripheral 和全部 UI matrix。
- 不得从同为 ESP32-S3 推断 NanoC6/Nesso N1、Core2 或 Tab5 通过。

## 风险与回滚

- HCI UART 固定使用 GPIO32/33；若后续接入外设占用这两个引脚，需要重新
  选择并更新 UART 配置与 QEMU chardev。
- LP5562 和 BMM150 的 runtime-state 路径必须保持稳定：`/machine/lp5562`
  和 `/machine/bmm150`。
- 回滚：回退源码提交
  `40b98d1ef71a01e3909b206cbae610df1554619d`。本里程碑没有新增 QEMU
  patch，复用现有 S3 WiFi MAC/DMA 前置补丁。
- 未执行不可逆硬件操作。
