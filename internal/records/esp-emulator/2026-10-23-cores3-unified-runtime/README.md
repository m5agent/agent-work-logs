# CoreS3 unified QEMU runtime

- 日期：`2026-10-23`
- 结果：`PASS`
- 工作类型：`code_change`
- 问题来源：用户要求把 WiFi/BLE 与板级外设放到同一个 QEMU guest，而不是用独立 lane 拼接成完整设备
- 源码版本：`m5agent/m5stack-esp-emulator @ 4c21eba288d07e13e795ba42328315ea30a8b2dd`
- 环境：macOS Apple Silicon；QEMU 9.2.2；CoreS3 UIFlow2 v2.5.3 HCI-UART 测试镜像；无真机

## 结论

CoreS3 已通过一个 Device Service lease、一个固件和一个 `m5cores3` QEMU
guest 同时完成 320x240 画面、触摸重绘、AXP2101 电源状态、BMI270 IMU、
AW88298 音频 PCM、WiFi scan/association/DHCP、受控 HTTP，以及外部
Bumble peer 的 BLE NUS connect/discover/subscribe/write/guest-RX/notify。

这是 simulation-only 的统一设备 `PASS`。WiFi 是单固定信道开放虚拟 AP；
BLE 使用 HCI-UART offload，不是原生 ESP32-S3 射频/controller 模型。

## 关键证据

- 完整 16 MiB 测试镜像 SHA256：
  `089fbc7859550ed5c2a263c7fa2f47e623a03bcac86233653bbb8cc1fb8715a3`
- CoreS3 standalone runner：当前镜像在统一代码路径上 `2/2 PASS`
- Device Service session：`40dfc974e9e0414faf432bb3ad132285`
- Device Service evidence ZIP SHA256：
  `2307286ea3660735ed8a24778aa68e8c08a8384d8b7b0306e8f373d89f78b628`
- 触摸前后 PNG SHA256：
  `8f6e5fe86e78574fca8d474da20f3c565261768179e03170cd3e8626fa1b6e69`
  -> `d7c6a5349ede1df9e26d807c5a6d0ae3b19d76440ee88883820a92a026171b9c`
- AXP2101：`vbat-mv=4000`、`vin-mv=5000`、`charging=true`、
  `battery-level=87`、`speaker-enabled=true`
- BMI270：`accel-z=1`，QOM 探针无错误
- WiFi DHCP：`10.0.2.15`；受控 `/unified` HTTP 请求 `200`
- BLE：NUS discovery/subscription/write，guest 收到
  `M5_CORES3_UNIFIED`，返回 `ACK:M5_CORES3_UNIFIED`
- 平台测试：`137/137 PASS`
- runtime coverage、peripheral catalog、QEMU profiles：`PASS`
- S3 WiFi patch 在临时基线 worktree 上 forward/reverse `git apply`：`PASS`

## 文件

- `report.md`：实现、根因、执行、边界和回滚
- `run.json`：结构化记录
- `evidence/standalone/`：当前镜像的 standalone runner 证据、串口、BLE peer 和画面
- `evidence/device-service/`：一个 lease 的 evidence ZIP、状态、网络、生命周期和画面
- `patches/0001-esp32s3-wifi-mac.patch`：复用的 ESP32-S3 WiFi MAC/DMA patch

## 未覆盖项

- 真机：`NOT RUN`；
- 公网 DNS、TLS、证书校验和任意 Internet 访问：`NOT RUN`；
- WPA2/WPA3、错误密码、多信道、RF 距离/吞吐/共存：`NOT RUN`；
- 原生 ESP32-S3 Bluetooth controller/radio：`NOT RUN`；
- 67 个外设完整矩阵和 13 设备 UI 完整回归：本轮 `NOT RUN`；
- Cardputer ADV、StopWatch、NanoC6/Nesso N1、Core2 的统一实例迁移：
  尚未开始；
- Tab5：按本轮要求继续排除。
