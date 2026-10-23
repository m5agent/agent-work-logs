# StackChan 单 QEMU 板级/WiFi/BLE 统一运行时

- 日期：`2026-10-23`
- 结果：`PASS`
- 工作类型：`code_change`
- 问题来源：继续推进热门设备统一模拟运行时，先不做 Tab5
- 源码版本：`m5agent/m5stack-esp-emulator @ 01e1281fcfeecab162c03674c373a014e6df3f81`
- 环境：macOS Apple Silicon；ESP-IDF 5.5.4；UIFlow2 2.5.3；QEMU 9.2.2 development worktree；Bumble；无真机

## 结论

StackChan 现在可以通过一个 Device Service lease、一个完整 16 MiB 上传镜像和
一个 QEMU guest，同时运行 320x240 ILI9342 显示、FT6336/Si12T 触摸、
GC0308 相机、BMI270/BMM150、AXP2101/AW9523/M5IOE1、INA226、LTR553、
PCF8563、双 SCS 舵机、ES7210/AW88298 音频、ST25R3916 NFC、NEC IR、
WiFi DHCP/受控 HTTP 以及 UART2 HCI BLE NUS。

关键修复是 QEMU 没有把 ESP32-S3 UART2 接到第三个 serial chardev。
StackChan 的 UART1 必须保留给舵机，因此 HCI 改走 UART2 GPIO31/32；
补齐 chardev 后，NimBLE 不再出现 `HCI wait for ack returned 19`，
外部 Bumble peer 可以完成 scan/connect/NUS write/notify。

本结论仅为 simulation-only，不满足真机验证门。

## 关键证据

- standalone unified runner 连续 `3/3 PASS`；
- StackChan 设备外设矩阵 `8/8 PASS`；
- 平台测试 `143/143 PASS`；
- `RUNTIME_COVERAGE_OK`、`PERIPHERAL_CATALOG_OK`；
- Device Service 上传镜像 SHA256
  `6ae3db16bc25ab4f2dd64c13ec808100252b51d545a92d1642ae16004d25103e`；
- 一个 `qemu-ble` lease 的 `/network` 返回
  `kind=m5stack-stackchan-unified-qemu-proof`、`status=PASS`；
- 注入屏幕触摸和 Si12T 体感触摸后，画面从 `TOUCH:init BODY:init`
  变为 `TOUCH:pass BODY:pass`；
- Device Service evidence ZIP 为 `16933933` bytes，包含 serial、QEMU
  logs、BLE peer、画面、扬声器 PCM、麦克风输入、NEC IR 收发、QOM、
  network evidence、隔离 flash 和 manifest。

## 文件

- [`report.md`](report.md)：根因、修改、执行、验证与边界
- [`run.json`](run.json)：机器可读结果
- [`patches/0021-esp32s3-uart2-chardev.patch`](patches/0021-esp32s3-uart2-chardev.patch)：QEMU UART2 修复
- [`evidence/image-provenance.json`](evidence/image-provenance.json)：镜像分段哈希
- [`evidence/standalone-primary/`](evidence/standalone-primary/)：统一 runner 证据摘要
- [`evidence/matrix/`](evidence/matrix/)：StackChan 外设矩阵摘要
- [`evidence/device-service/`](evidence/device-service/)：Device Service 网络、状态、画面与摘要
- [`evidence/manifest.redacted.txt`](evidence/manifest.redacted.txt)：证据哈希清单

## 未覆盖项

- 真机 StackChan 与真实摄像头、舵机机械运动、扬声器、麦克风和 RF；
- 公网 DNS/TLS/任意 Internet 访问；
- WPA2/WPA3、多信道、漫游或 RF 范围/吞吐；
- 原生 ESP32-S3 WiFi PHY/Bluetooth controller/radio；
- 当前里程碑 full 67-case matrix 未由本记录重跑。
