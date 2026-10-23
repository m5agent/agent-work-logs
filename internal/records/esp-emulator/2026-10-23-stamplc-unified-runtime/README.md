# StamPLC 单 QEMU 板级/WiFi/BLE 统一运行时

- 日期：`2026-10-23`
- 结果：`PASS`
- 工作类型：`code_change`
- 问题来源：继续推进热门设备统一模拟运行时，先不做 Tab5
- 源码版本：`m5agent/m5stack-esp-emulator @ 7e099d369bee5abede09dc2d30087f87f26ffa1e`
- 环境：macOS Apple Silicon；ESP-IDF 5.5.4；UIFlow2 2.5.3；QEMU 9.2.2 development worktree；Bumble；无真机

## 结论

StamPLC 现在可以通过一个 Device Service lease、一个完整 8 MiB 上传镜像和
一个 QEMU guest，同时运行 240x135 ST7789 显示、按键/RGB、
AW9523 继电器/光耦输入、INA226、LM75、RX8130、TWAI CAN、
PWR-485、G44 蜂鸣器、WiFi DHCP/受控 HTTP 和 UART1 HCI BLE NUS。

官方管脚资料确认 UART2 已固定为 PWR-485 G0/G39/G46，因此 BLE 使用
UART1 与 StamPLC-Bus 的 custom G40/G41，避免和 I2C、SPI、CAN、
RS-485、按键、RTC、蜂鸣器及 LCD 冲突。

本结论仅为 simulation-only，不满足真机验证门。

## 关键证据

- standalone unified runner 连续 `3/3 PASS`；
- StamPLC 设备外设矩阵 `6/6 PASS`；
- 平台测试 `144/144 PASS`；
- `RUNTIME_COVERAGE_OK`、`PERIPHERAL_CATALOG_OK`；
- Device Service 上传镜像 SHA256
  `e2cb2140e303551cc2a33915ddb0e5d8880f5c85e0e1fee90837f8d0c28dd2d3`；
- 一个 `qemu-ble` lease 的 `/network` 返回
  `kind=m5stack-stamplc-unified-qemu-proof`、`status=PASS`；
- 按键注入后屏幕 `KEY:0` 变为 `KEY:1`，PNG SHA256 改变；
- Device Service evidence ZIP 为 `3114246` bytes，包含 serial、QEMU
  logs、BLE peer、画面、蜂鸣器 PCM、QOM、network evidence、隔离 flash
  和 manifest。

## 文件

- [`report.md`](report.md)：官方管脚依据、根因、执行、验证与边界
- [`run.json`](run.json)：机器可读结果
- [`evidence/image-provenance.json`](evidence/image-provenance.json)：镜像分段哈希
- [`evidence/standalone-primary/`](evidence/standalone-primary/)：统一 runner 证据摘要
- [`evidence/matrix/`](evidence/matrix/)：StamPLC 外设矩阵摘要
- [`evidence/device-service/`](evidence/device-service/)：Device Service 网络、状态、画面与摘要
- [`evidence/manifest.redacted.txt`](evidence/manifest.redacted.txt)：证据哈希清单

## 未覆盖项

- 真机 StamPLC 与真实继电器触点、隔离输入、CAN/RS-485 收发器和蜂鸣器；
- 公网 DNS/TLS/任意 Internet 访问；
- WPA2/WPA3、多信道、漫游或 RF 范围/吞吐；
- 原生 ESP32-S3 WiFi PHY/Bluetooth controller/radio；
- 当前里程碑 full 67-case matrix 未由本记录重跑。
