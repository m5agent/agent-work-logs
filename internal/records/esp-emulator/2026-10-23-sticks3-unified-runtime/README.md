# StickS3 unified QEMU runtime

- 日期：`2026-10-23`
- 结果：`PASS`
- 工作类型：`code_change`
- 问题来源：用户要求停止把独立网络 lane 当完整模拟机，必须在同一 QEMU guest 中同时验证板级外设、WiFi 和 BLE
- 源码版本：`m5agent/m5stack-esp-emulator @ 6ca9f83d941a88d2e777c9aa6d188abb9f1ce950`
- 环境：macOS Apple Silicon；QEMU 9.2.2；StickS3 UIFlow2 v2.5.3 HCI-UART 构建；无真机

## 结论

StickS3 已用一份 8 MiB 镜像、一个 `m5sticks3` QEMU 进程和一个 Device Service
lease 同时完成显示屏首帧、A 键重绘、M5PM1 电源、BMI270 IMU、ES8311
扬声器 PCM、WiFi scan/association/DHCP、受控 HTTP，以及外部 Bumble
controller/peer 的 BLE NUS connect/discover/subscribe/write/guest-RX/notify。

这是 simulation-only 的统一设备 `PASS`。WiFi 是单固定信道的开放虚拟 AP；
BLE 使用 HCI-UART offload，不是原生 ESP32-S3 射频/controller 模型。WPA2/WPA3、
RF 安全/距离/性能和真机均未验证。

## 关键证据

- 源码结果提交：`6ca9f83d941a88d2e777c9aa6d188abb9f1ce950`
- StickS3 完整测试镜像 SHA256：
  `b5bb931910dfcbf0f1ecced5562e367a9f67f2085a0e7ddf7204fe776bef56c6`
- 测试镜像大小：`8388608` bytes
- Device Service session：`193ef78a014b408192c2f3e91bed2a53`
- Device Service evidence ZIP SHA256：
  `7852950e0da03799e2e3a43f9b5f8a73b0caf58c0e70d14157a0fc2827f7e121`
- QEMU S3 WiFi patch SHA256：
  `027e3a4a39bd68b9c86ed260b4a2155c8229421627307f578cdc22bac8cc16c2`
- 音频 PCM：`68608` bytes，`65036` 个非零字节，SHA256
  `3d762cf7d1347821bb3fc5dbbbe07b83f49adaea2cf6593994c1de54636678c2`
- standalone runner：连续 `3/3 PASS`
- StickS3 外设矩阵：`5/5 PASS`
- 平台测试：`134/134 PASS`
- 13 设备 UI 矩阵：`12 PASS + Core2 FAIL`；Core2 失败为既有触摸后像素断言，
  串口已到 `CORE2_LOOP` 且收到触摸事件

## 文件

- `report.md`：实现、根因、执行过程、边界和回滚
- `run.json`：结构化记录
- `evidence/device-service-evidence.zip`：一个 lease 的完整证据包
- `evidence/device-service-manifest.json`：证据包 manifest
- `evidence/harness-evidence.json`：standalone QEMU runner 汇总
- `evidence/session-events.json`：Device Service 生命周期
- `evidence/ble-probe.log`：外部 BLE peer
- `evidence/http-fixture.json`：受控 HTTP 请求
- `evidence/speaker.pcm`：扬声器 PCM 样本
- `evidence/test-results.txt`：回归摘要
- `patches/0001-esp32s3-wifi-mac.patch`：ESP32-S3 WiFi MAC/DMA 补丁

## 未覆盖项

- 真机：`NOT RUN`；
- WPA2/WPA3、wrong-password、重连和 DHCP 续租：`NOT RUN`；
- 原生 ESP32-S3 WiFi PHY / Bluetooth controller：`NOT RUN`；
- 多信道扫描、RF 距离/吞吐/共存：`NOT RUN`；
- 除 StickS3 外的 CoreS3、Cardputer ADV、StopWatch、NanoC6/Nesso N1 和 Core2
  统一实例回归：`NOT RUN`。
