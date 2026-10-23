# NanoC6 单 QEMU 板级外设与 UART1 HCI BLE

- 日期：`2026-10-23`
- 结果：`PASS`
- 工作类型：`code_change`
- 问题来源：热门设备同实例 WiFi/BLE 推广，Tab5 暂不处理
- 源码版本：`m5agent/m5stack-esp-emulator @ 5ab6251c18f06e7414701c494d406ed6071b2d33`
- 基础版本：`22836687aa30f5fc170669fbfaeb95cf26b6b5af`
- 环境：macOS Apple Silicon；ESP-IDF 5.5.4；UIFlow2 2.5.3；
  Espressif QEMU C6 `febae182e132e4055529be423a818225ebddaa3a`；
  Bumble；无物理 DUT

## 结论

NanoC6 现在可以在一个 QEMU C6 guest 中同时运行 GPIO9 按键、GPIO7
蓝灯、GPIO19/20 WS2812、GPIO3 RMT IR 和 GPIO16/17 UART1 H4 HCI BLE。
外部 Bumble peer 完成 scan、connect、NUS discovery、subscribe、write、
guest receive 和 notify ACK。

此前 HCI 一直卡在 `BLEUARTServer` 初始化超时。字节级 trace 证明 guest
持续发送 HCI Reset，Bumble 也持续返回正确的 Command Complete，但 C6
UART1 没有产生 RX timeout 中断。根因是 C6 UART 的 timeout/FIFO-reset
寄存器布局与 C3 不同；修复后独立 runner 连续 `3/3 PASS`。

Device Service 新增 `runtime=qemu-ble`,
`network.profile=nanoc6-hci-ble`。一个 lease 的 `/network` 返回
`kind=m5stack-nanoc6-board-hci-ble-qemu-proof`，且明确记录
`wifi=NOT RUN`，不把 C6 网络 lane 冒充同实例 WiFi。

本结论是 virtual-device validation，不是物理硬件验证。

## 关键证据

- 平台测试 `157/157 PASS`；
- NanoC6 HCI runner 在 rebase 后连续 `3/3 PASS`；
- NanoC6 原有 RGB/按键/IR runner `PASS`；
- Profile 测试构建完整镜像 SHA256
  `6335a6d18d9a6c43f0dcda67e9692beed5a72a9e6ca18e1830dc91d25e87efc9`；
- RMT 抓包同时解码 WS2812 `00ff00` 与 NEC `0x56/0xA3`；
- Device Service 上传同一个 4 MiB 镜像，并在一个 C6 guest 中返回
  `status=PASS`、`guest_process_count=1`、`wifi=NOT RUN`；
- Device Service evidence ZIP SHA256
  `3feb4e8f06772a334c3848e943866ca966f2239d3ffc3e32a3fb957983e8e457`；
- full 67-case matrix 首轮 `65 PASS / 2 FAIL`；StamPLC 单独重跑 PASS，
  Core2 第一次重跑 FAIL、第二次重跑 PASS，仍按 `PARTIAL` 记录；
- `RUNTIME_COVERAGE_OK`、`PERIPHERAL_CATALOG_OK`。

## 文件

- [`report.md`](report.md)：根因、实现、验证、边界与回滚
- [`run.json`](run.json)：机器可读结果
- [`patches/0001-c6-uart-timeout-registers.patch`](patches/0001-c6-uart-timeout-registers.patch)：
  QEMU C6 UART 修复
- [`evidence/test-results.txt`](evidence/test-results.txt)：测试命令与结果
- [`evidence/standalone.summary.json`](evidence/standalone.summary.json)：
  独立 runner 连续通过摘要
- [`evidence/device-service.summary.json`](evidence/device-service.summary.json)：
  Device Service lease 摘要
- [`evidence/image-provenance.json`](evidence/image-provenance.json)：
  固件分段与完整镜像哈希
- [`evidence/hci-sdkconfig.fragment`](evidence/hci-sdkconfig.fragment)：
  HCI UART 构建配置
- [`evidence/full-matrix.summary.json`](evidence/full-matrix.summary.json)：
  full matrix 首轮与重跑边界

## 未覆盖项

- QEMU ESP32-C6 WiFi：`NOT RUN`，当前 C6 machine 没有 WiFi MAC/PHY 数据面；
- 原生 C6 Bluetooth controller/radio、RF 范围/安全/共存：`NOT RUN`；
- 物理 NanoC6 与真实 RGB、IR、按键和 BLE：`NOT RUN`；
- full matrix 的两个失败均为既有非 C6 间歇项，不把重跑成功改写成
  首轮 `67/67`；
- 非 UIFlow2 的通用 C6 固件是否具备相同 HCI UART 配置：`NOT RUN`。
