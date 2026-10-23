# Cardputer ADV unified QEMU runtime

- 日期：`2026-10-23`
- 结果：`PASS`
- 工作类型：`code_change`
- 问题来源：用户要求热门 M5Stack 设备在单 QEMU guest 中同时完成板级外设、WiFi 和 BLE 验证
- 源码版本：`m5agent/m5stack-esp-emulator @ fd90fd7426185bf85a8214c5f00ca0339444d7a4`
- 环境：macOS Apple Silicon；QEMU 9.2.2；Cardputer ADV UIFlow2 v2.5.3 HCI-UART 测试镜像；无真机

## 结论

Cardputer ADV 已通过一个 Device Service lease、一个固件和一个
`m5cardputeradv` QEMU guest 同时完成 240x135 画面、TCA8418 键盘重绘、
BMI270 IMU、ES8311/NS4150B 音频 PCM、WiFi scan/association/DHCP、
受控 HTTP，以及外部 Bumble peer 的 BLE NUS
connect/discover/subscribe/write/guest-RX/notify。

这是 simulation-only 的统一设备 `PASS`。WiFi 是单固定信道开放虚拟 AP；
BLE 是 HCI-UART offload，不是原生 ESP32-S3 radio/controller。

## 关键证据

- 完整 8 MiB 镜像 SHA256：
  `4225708360dc517a752aad6efe6fdbe3b99def8e7f30b31c6b6977055ba194ba`
- HCI-UART app SHA256：
  `1ba1a4131c84a2b84584fbc097a295aca2b2b9a59d2038e165a25b7665c41396`
- standalone runner：当前镜像 `2/2 PASS`
- Device Service session：`52525c7012bc4647ac88e8b2c5bf8e26`
- Device Service evidence ZIP SHA256：
  `f49f12144f1d0e08edc5236f3fa77c536a207345a22327a9b9f6446e9f186a11`
- 键盘前后 PNG SHA256：
  `d1b730ad3f2c6091ced1677da48df8344827478e981aedd6d8db1d0836c303c1`
  -> `781575ac8f1aa1090820df17006befd1825c674647aaf939d972098e0e19ecfd`
- 音频 PCM：`33280` bytes，`33113` 个非零字节，SHA256
  `18144d056a21247b13702aeabeadf6b41bbdfb9cd8082daf63be41ca9383b666`
- BMI270：`accel-z=1`，device-state 无错误
- WiFi DHCP：`10.0.2.15`；受控 `/unified` HTTP `200`
- BLE：`M5-CPTR-ADV-UNIFIED`，写入 `M5_CPTR_ADV`，
  通知 `ACK:M5_CPTR_ADV`
- 平台测试：`139/139 PASS`
- runtime coverage、peripheral catalog、QEMU profiles：`PASS`

## 文件

- `report.md`：问题、根因、构建、执行、边界和回滚
- `run.json`：结构化记录
- `evidence/image-provenance.json`：镜像分层、哈希和构建配置
- `evidence/standalone/`：standalone runner、串口、BLE peer、画面和 PCM
- `evidence/device-service/`：lease evidence ZIP、状态、网络、生命周期和画面
- `patches/0001-esp32s3-wifi-mac.patch`：复用的 ESP32-S3 WiFi MAC/DMA patch

## 未覆盖项

- 真机：`NOT RUN`；
- 公网 DNS、TLS、证书校验和任意 Internet 访问：`NOT RUN`；
- WPA2/WPA3、多信道、RF 距离/吞吐/共存：`NOT RUN`；
- 原生 ESP32-S3 Bluetooth controller/radio：`NOT RUN`；
- full 67-case matrix 和全部设备 UI 矩阵：本轮 `NOT RUN`；
- StopWatch、NanoC6/Nesso N1、Core2 的统一实例迁移：尚未完成；
- Tab5：按本轮要求继续排除。
