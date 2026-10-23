# Nesso N1 单 QEMU 板级外设与 UART1 HCI BLE

- 日期：`2026-10-23`
- 结果：`PASS`
- 工作类型：`code_change`
- 问题来源：C6 热门设备同实例网络/BLE 推广，Tab5 暂不处理
- 源码版本：`m5agent/m5stack-esp-emulator @ 04c1451cd2d77e1554af008202e8a447fdb7ff28`
- 基础版本：`dc5ae76d5003cf41a0d9277f2560d85b704f268b`
- 环境：macOS Apple Silicon；ESP-IDF 5.5.4；UIFlow2 2.5.3；
  Espressif QEMU C6 `febae182e132e4055529be423a818225ebddaa3a`；
  Bumble；无物理 DUT

## 结论

Nesso N1 现在可以在一个 QEMU C6 guest 中同时运行：

- 135x240 ST7789 显示、触摸和按键；
- 双 PI4IOE5V6408；
- BQ27220 电池计与 AW32001 充电状态；
- BMI270 加速度/陀螺仪；
- SX1262 LoRa TX/RX 回环；
- GPIO9 RMT NEC IR；
- GPIO11 I2S/GDMA 蜂鸣器；
- UART1 H4 HCI BLE 与外部 Bumble NUS GATT peer。

独立 runner rebase 后连续 `3/3 PASS`；Device Service
`profile=nesso-unified` 的一个 lease 也返回 `status=PASS`，并保留串口、
画面、QOM、IR、PCM、BLE peer 和 network evidence。

本结论是 virtual-device validation。QEMU C6 WiFi 和 stock UIFlow2
`hardware.RGB()` 均为 `NOT RUN`，不宣称 C6 原生 radio/RF。

## 关键证据

- 完整镜像 SHA256
  `9638cd4d678979da99a62f7122d312df98b48e80a6e9f7306360fe8f67c59c92`；
- 独立 runner 触摸重绘前后像素变化，帧尺寸 `135x240`；
- RMT NEC 解码为 `0x56/0xA3`；
- 蜂鸣器 PCM `230400` bytes、`61725` 个非零样本、峰峰值 `65535`；
- BLE scan/connect/NUS subscribe/write/guest RX/notify ACK 全通过；
- Device Service evidence ZIP SHA256
  `c884baa1e88c485b274182bb407af12db2331452c64c8c61e4f3b466a6c099d0`；
- full 67-case matrix 首轮 `65 PASS / 2 FAIL`；StamPLC 单独重跑 PASS，
  Core2 第一次重跑 FAIL、第二次重跑 PASS，仍按 `PARTIAL` 记录；
- 平台测试 `160/160 PASS`；
- Nesso 原有设备组 `5/5 PASS`；
- `RUNTIME_COVERAGE_OK`、`PERIPHERAL_CATALOG_OK`。

## 文件

- [`report.md`](report.md)：实现、执行、证据、边界和回滚
- [`run.json`](run.json)：机器可读结果
- [`evidence/test-results.txt`](evidence/test-results.txt)：测试与命令结果
- [`evidence/image-provenance.json`](evidence/image-provenance.json)：
  固件分段与完整镜像哈希
- [`evidence/hci-sdkconfig.fragment`](evidence/hci-sdkconfig.fragment)：
  HCI UART 构建配置
- [`evidence/device-service.summary.json`](evidence/device-service.summary.json)：
  Device Service lease 摘要
- [`evidence/full-matrix.summary.json`](evidence/full-matrix.summary.json)：
  full matrix 首轮与重跑边界

## 未覆盖项

- 当前 QEMU C6 machine 的 WiFi：`NOT RUN`；
- 原生 C6 Bluetooth controller/radio、RF、安全、距离和共存：`NOT RUN`；
- stock Nesso UIFlow2 `hardware.RGB()`：返回 `None`，`NOT RUN`；
- 物理 Nesso N1：`NOT RUN`；
- full matrix 的两个失败均为既有非 C6 间歇项，不把重跑成功改写成
  首轮 `67/67`；
- 非 UIFlow2 固件是否使用相同 HCI UART 配置：`NOT RUN`。
