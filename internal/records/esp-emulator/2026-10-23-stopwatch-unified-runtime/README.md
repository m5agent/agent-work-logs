# StopWatch unified QEMU runtime

- 日期：`2026-10-23`
- 结果：`PASS`
- 工作类型：`code_change`
- 问题来源：用户要求热门 M5Stack 设备在单 QEMU guest 中同时完成板级外设、WiFi 和 BLE 验证
- 源码版本：`m5agent/m5stack-esp-emulator @ 3c573947e03c6be832161ed7a04f1c4affa9229d`
- 环境：macOS Apple Silicon；QEMU 9.2.2；StopWatch UIFlow2 v2.5.3 HCI-UART 测试镜像；无真机

## 结论

StopWatch 已通过一个 Device Service lease、一个固件和一个 `m5stopwatch`
QEMU guest 同时完成 466x466 画面、CST820 触摸、M5PM1 电源、M5IOE1 G10
功放使能、BMI270 IMU、ES8311/AW8737A 音频 PCM、WiFi
scan/association/DHCP、受控 HTTP，以及外部 Bumble peer 的 BLE NUS
connect/discover/subscribe/write/guest-RX/notify。

这是 simulation-only 的统一设备 `PASS`。WiFi 是单固定信道开放虚拟 AP；
BLE 是 HCI-UART offload，不是原生 ESP32-S3 radio/controller。

## 关键证据

- 完整 16 MiB 镜像 SHA256：
  `088560f0ee3829db5259b17f9be82e31e665b0c5a7f92345e9569e48ca6aca68`
- UIFlow2 HCI-UART app SHA256：
  `375596e3ec2640c5bc7b39e6722d67b774591c18f660f4692bce54c27c4e63ca`
- standalone runner：当前镜像 `3/3 PASS`
- Device Service session：`ce5c66211bc3480b9b500cac657e2541`
- Device Service evidence ZIP SHA256：
  `dd0f13d7021e418f67ad1f2a6ae27d3151d6141fb8bf5b352723519d4227a43c`
  （已脱敏合成 BLE peer 地址和本地 socket 端口；原始 ZIP SHA256
  `0636116d67cabc7c784c9c293ef43f9ec120d1fc6757222cce3fbc4e9bc018ac`）
- 触摸前后 PNG SHA256：
  `64bc53d8089f67d74926dab7329470a700557083f5a30672ab3882012c88ba78`
  -> `f2d1cc0d1f6c614a833433f451571988c8a8ffcecb4219e02988c3efbf88aa50`
- 音频 PCM：`67584` bytes，`66956` 个非零字节，SHA256
  `9521989ae0e96870cfbbfd49fa8dcec59f3279554d5ff20f99dedb7a0c3d8c23`
- device state：`vbat-mv=4000`、`m5ioe1.pa-enabled=true`、
  `bmi270.accel-z=1`
- WiFi DHCP：`10.0.2.15`；受控 `/unified` HTTP `200`
- BLE：`M5-STOPWATCH-UNIFIED`，写入 `M5_STOPWATCH_U`，
  通知 `ACK:M5_STOPWATCH_U`
- 平台测试：`137/137 PASS`
- runtime coverage、peripheral catalog、QEMU profiles：`PASS`

## 文件

- `report.md`：根因、改动、执行、边界和回滚
- `run.json`：结构化记录
- `evidence/image-provenance.json`：镜像分层、哈希和构建配置
- `evidence/standalone-primary/`：首次 PASS 的串口、脱敏 BLE peer、画面和 PCM
- `evidence/standalone-repeat/`：第二次独立 PASS
- `evidence/standalone-clean/`：隔离提交工作树上的第三次 PASS
- `evidence/device-service/`：lease evidence ZIP（BLE 地址已脱敏）、网络、状态、画面和生命周期
- `patches/0001-m5ioe1-pa-output-state.patch`：M5IOE1 G10 PA 状态补丁

## 未覆盖项

- 真机：`NOT RUN`；
- 公网 DNS、TLS、证书校验和任意 Internet 访问：`NOT RUN`；
- WPA2/WPA3、多信道、RF 距离/吞吐/共存：`NOT RUN`；
- 原生 ESP32-S3 Bluetooth controller/radio：`NOT RUN`；
- full 67-case matrix 和全部设备 UI matrix：本轮 `NOT RUN`；
- NanoC6/Nesso N1 和 Core2 的统一实例迁移：尚未完成；
- Tab5：按本轮要求继续排除。
