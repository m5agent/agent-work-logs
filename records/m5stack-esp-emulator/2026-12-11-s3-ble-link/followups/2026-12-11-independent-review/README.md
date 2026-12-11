# ESP32-S3 原生 BLE 独立复核

- 日期 `2026-12-11`
- 结果 `PASS`（原生 GATT 与 HID 点击，virtual-device validation）· `PARTIAL`（RUNTIME-10）
- 工作类型 `pr_review`
- 来源 [esp32sim #68](https://github.com/m5agent/esp32sim/pull/68) · [平台 #468](https://github.com/m5agent/m5stack-esp-emulator/pull/468)
- 源码及运行时身份见 [运行记录](run.json)。
- 环境为隔离的 esp32sim Device Service、原控制器库和虚拟 LE 1M 对端。

CoreS3 读回 `Hello World says Neil`。StickS3 的 AirMouseS3 v1.0 在 CCCD
写入后，BtnA 按下与松开分别产生 `01000000` 和 `00000000`，输入前零报告。
NanoC6 加密、错钥和三个共存用例复验通过。Tab5 使用官方 2.12.6、启用
modem sleep，在同一连接相隔 60.3 个来宾秒两次读回 `00`。

- [完整报告](report.md)
- [运行记录](run.json)
- [虚拟设备摘要与 ZIP SHA-256](evidence/independent-review-summary.json)
- [关闭 BLE 的对照基准](evidence/no-ble-performance-summary.json)

S3 Data Length Update、SMP 配对、加密 ATT、IMU、完整 HOGP 主机、浏览器 S3 BLE、
真机及物理射频未执行。RUNTIME-10 继续跟踪其余路径。
