# PaperColor unified QEMU runtime

- 日期：`2026-10-23`
- 结果：`PASS`
- 工作类型：`code_change`
- 问题来源：用户要求热门 M5Stack 设备在单 QEMU guest 中同时完成板级外设、WiFi 和 BLE 验证
- 源码版本：`m5agent/m5stack-esp-emulator @ d79487cf19191c42a06294be06cc2acdf146144f`
- 环境：macOS Apple Silicon；QEMU 9.2.2；PaperColor UIFlow2 v2.5.3 HCI-UART 测试镜像；无真机

## 结论

PaperColor 已通过一个 Device Service lease、一个固件和一个
`m5papercolor` QEMU guest 同时完成 400x600 Spectra 6 画面、GPIO 按键、
M5PM1 电源、SHT40 温湿度、ES8311/AW8737A 音频 PCM、WiFi
scan/association/DHCP、受控 HTTP，以及外部 Bumble peer 的 BLE NUS
connect/discover/subscribe/write/guest-RX/notify。

这是 simulation-only 的统一设备 `PASS`。WiFi 是单固定信道开放虚拟 AP；
BLE 是 HCI-UART offload，不是原生 ESP32-S3 radio/controller。

## 关键证据

- 完整 16 MiB 镜像 SHA256：
  `10bdf592c27b2e10aa798fd8a536ae8646b5339813934030e4d65f49b0285b65`
- UIFlow2 HCI-UART app SHA256：
  `a23f66471360043c4c96cb42a8d1acbde6dbf8a1fe1a9a1c9c469e7765e86078`
- standalone runner：当前镜像 `3/3 PASS`
- Device Service session：`399c73711fc54e0aaf68e89d76e5f4da`
- Device Service evidence ZIP SHA256：
  `5a01b8fa5ce274e349123010df928e752989089553154bedc117293791f7e561`
  （已脱敏合成 BLE peer 地址和本地 socket 端口；原始 ZIP SHA256
  `c8b3d505f5def1052478297669fed5797e8f3110ef4f82755e621cb3a5ae7ffc`）
- 按键前后 PNG SHA256：
  `7c49bed41479158d086fec93d4434b9f274b3c971ab9a255ab62475f479e82b8`
  -> `fc23074e9445f8ed5b94cc5df2dbf4c929f2cff4093b7582ea1fb32ac68756c6`
- 帧统计：`218470` -> `218487` 非黑像素，5 种颜色
- 音频 PCM：`67584` bytes，`65544` 个非零字节，SHA256
  `7b5dfb25b3cdb2a98cacbdd4821b17473b432eabc5717192c7adf6593e16d8c8`
- device state：`vbat-mv=4000`、SHT40 `25 C / 50%`
- WiFi DHCP：`10.0.2.15`；受控 `/unified` HTTP `200`
- BLE：`M5-PAPERCOLOR-UNIFIED`，写入 `M5_PAPERCOLOR_U`，
  通知 `ACK:M5_PAPERCOLOR_U`
- 平台测试：`141/141 PASS`
- runtime coverage、peripheral catalog、QEMU profiles：`PASS`

## 文件

- `report.md`：根因、构建、执行、边界和回滚
- `run.json`：结构化记录
- `evidence/image-provenance.json`：镜像分层、哈希和构建配置
- `evidence/standalone-primary/`：首次 PASS 的串口、脱敏 BLE peer、画面和 PCM
- `evidence/standalone-repeat/`：第二次独立 PASS
- `evidence/standalone-clean/`：隔离提交工作树上的第三次 PASS
- `evidence/device-service/`：lease evidence ZIP（BLE 地址/端口已脱敏）、网络、状态、画面和生命周期

## 未覆盖项

- 真机：`NOT RUN`；
- 公网 DNS、TLS、证书校验和任意 Internet 访问：`NOT RUN`；
- WPA2/WPA3、多信道、RF 距离/吞吐/共存：`NOT RUN`；
- 原生 ESP32-S3 Bluetooth controller/radio：`NOT RUN`；
- full 67-case matrix 和全部设备 UI matrix：本轮 `NOT RUN`；
- NanoC6/Nesso N1 和 Core2 的统一实例迁移：尚未完成；
- Tab5：按本轮要求继续排除。
