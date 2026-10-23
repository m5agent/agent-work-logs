# AtomS3R unified QEMU runtime

- 日期：`2026-10-23`
- 结果：`PASS`
- 工作类型：`code_change`
- 问题来源：用户要求热门 M5Stack 设备在单 QEMU guest 中同时完成板级外设、WiFi 和 BLE 验证
- 源码版本：`m5agent/m5stack-esp-emulator @ 40b98d1ef71a01e3909b206cbae610df1554619d`
- 环境：macOS Apple Silicon；QEMU 9.2.2；AtomS3R UIFlow2 v2.5.3 HCI-UART 测试镜像；无真机

## 结论

AtomS3R 已通过一个 Device Service lease、一个固件和一个 `m5atoms3r`
QEMU guest 同时完成 128x128 画面、GPIO41 按键、BMI270 加速度/陀螺仪、
BMM150 磁力计、LP5562 RGB PWM、WiFi scan/association/DHCP、受控 HTTP，
以及外部 Bumble peer 的 BLE NUS
connect/discover/subscribe/write/guest-RX/notify。

这是 simulation-only 的统一设备 `PASS`。WiFi 是单固定信道开放虚拟 AP；
BLE 是 HCI-UART offload，不是原生 ESP32-S3 radio/controller。

## 关键证据

- 完整 8 MiB 镜像 SHA256：
  `142f4e4baccf9602b8231ccf1922079d5c56c4f50650fbdf41ee14da88a1f129`
- UIFlow2 HCI-UART app SHA256：
  `a3e5e13749596532a01931a8ae2cb9daacd3c697b3f63a188da6a14afc00eb7b`
- standalone runner：当前镜像 `3/3 PASS`
- Device Service session：`e896cad588044b5e9636eb9846eb1b3c`
- Device Service evidence ZIP SHA256：
  `7960062905d395c807bbdc21e92d52bba8b1878a91c2b3d3468b537b5bedad78`
  （已脱敏合成 BLE peer 地址和本地 socket 端口；原始 ZIP SHA256
  `2d1b1286c9470a1b1bead7128ef9303aec68ae22d1b926ca39fb9724d5d9883b`）
- 按键前后 PNG SHA256：
  `7735ab364a72faf7e080f7446b6fa1ef8add2f05e67fab9076daf83b41430772`
  -> `9868ea68ecf0094b149611f1c5382296549177a7346439daed2cafab5a692d56`
- device state：`accel-z=1`、`gyro-z=0`、BMM150 `mag=(0,0,0)`、
  LP5562 PWM RGB `(128,64,32)`
- WiFi DHCP：`10.0.2.15`；受控 `/unified` HTTP `200`
- BLE：`M5-ATOMS3R-UNIFIED`，写入 `M5_ATOMS3R_U`，
  通知 `ACK:M5_ATOMS3R_U`
- 平台测试：`139/139 PASS`
- runtime coverage、peripheral catalog、QEMU profiles：`PASS`

## 文件

- `report.md`：构建、根因/关键判断、执行、边界和回滚
- `run.json`：结构化记录
- `evidence/image-provenance.json`：镜像分层、哈希和构建配置
- `evidence/standalone-primary/`：首次 PASS 的串口、脱敏 BLE peer 和画面
- `evidence/standalone-repeat/`：第二次独立 PASS
- `evidence/standalone-clean/`：隔离提交工作树上的第三次 PASS
- `evidence/device-service/`：lease evidence ZIP（BLE 地址/端口已脱敏）、网络、状态、画面和生命周期

## 未覆盖项

- 真机：`NOT RUN`；
- 公网 DNS、TLS、证书校验和任意 Internet 访问：`NOT RUN`；
- WPA2/WPA3、多信道、RF 距离/吞吐/共存：`NOT RUN`；
- 原生 ESP32-S3 Bluetooth controller/radio：`NOT RUN`；
- IR 实物距离和方向特性：`NOT RUN`；
- full 67-case matrix 和全部设备 UI matrix：本轮 `NOT RUN`；
- NanoC6/Nesso N1 和 Core2 的统一实例迁移：尚未完成；
- Tab5：按本轮要求继续排除。
