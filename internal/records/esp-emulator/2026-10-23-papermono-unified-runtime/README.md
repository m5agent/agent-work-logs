# PaperMono unified QEMU runtime

## 结论

`PASS`，仅限 `simulation-only-not-hardware-validation`。

PaperMono 现在可以通过一个 Device Service lease、一个完整 16 MiB 固件和一个
QEMU guest，同时运行 480x800 SSD1677 显示、触摸、按键、
M5PM1/IP2315、BMI270、RX8130、RGB、GPIO42 扬声器、WiFi DHCP/HTTP
和 UART1 H4 BLE。

源码结果提交：`af9b44e3e2b35d9daacd25f882e0120c79225b3b`。
完整镜像 SHA256：
`d628edf99407785a4251f575a501d43b2c3bc7a1e1c690f938ca721f93278655`。

## 关键证据

- standalone 统一 runner 连续 `3/3 PASS`；
- 480x800 帧非黑，注入触摸和 `A` 键后画面改变；
- WiFi scan、关联、DHCP 和受控 HTTP `200` 通过；
- 外部 Bumble 完成 scan、connect、NUS discover/subscribe/write，
  guest 收到 `M5_PAPERMONO_U` 并回 `ACK:M5_PAPERMONO_U`；
- 独立外设矩阵 PaperMono `6/6 PASS`；
- 平台测试 `142/142 PASS`；
- Device Service session
  `a2a55a5a0180444599db43584062594f` 的 `/network` 返回 `PASS`；
- `purge=0` 停止后仍可读取历史、末帧和设备状态。

## 文件

- [`report.md`](report.md)：根因、修改、命令、边界和回滚；
- [`run.json`](run.json)：机器可读结果；
- [`evidence/image-provenance.json`](evidence/image-provenance.json)：镜像分段哈希；
- [`evidence/standalone-primary/`](evidence/standalone-primary/)：完整 standalone evidence、
  红acted serial/BLE log、前后帧和 PCM；
- [`evidence/standalone-repeat1/`](evidence/standalone-repeat1/) 与
  [`evidence/standalone-repeat2/`](evidence/standalone-repeat2/)：复跑证据；
- [`evidence/matrix/summary.redacted.json`](evidence/matrix/summary.redacted.json)：设备矩阵；
- [`evidence/device-service/`](evidence/device-service/)：服务端 network、frame、state、
  event、session 和 evidence bundle。

## 未覆盖

真机、公网 DNS/TLS、WPA2/WPA3、RF 行为、原生 BLE controller/radio、
同一统一 guest 内的 NFC/LoRa/microphone/SD，以及当前里程碑的 full 67-case
matrix 均未验证。
