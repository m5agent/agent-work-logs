# Core2 HCI GATT Device Service 与公开固件 intake

- 日期：`2026-10-23`
- 结果：`PASS`
- 工作类型：`code_change`
- 问题来源：用户要求把 Core2 BLE 数据面接入 Device Service，并实际改用公开固件推进后续审查
- 源码版本：`m5agent/m5stack-esp-emulator @ 2048f085af8dca2c851978755676d153acb57c38`
- 环境：macOS Apple Silicon；QEMU 9.2.2；Core2 UIFlow2 HCI-UART；Bumble；公开 M5Burner CDN；无真机

## 结论

Device Service 新增 `runtime=qemu-ble` / `profile=core2-hci-gatt`。同一个
QEMU lease 现在会：

- 启动 Bumble external controller；
- 将 QEMU UART1 接到 H4 chardev；
- 等待 guest ACK 与外部 peer PASS；
- 保留 serial、frame、QOM、peer log 和 hashed network evidence；
- stop 使用 `purge=0` 后 history 与 `/network` 仍可读取。

真实 `/api/v1` 验证 session 为
`e54f9bc821c44f90937d0883c1d74218`，网络证据 `PASS`。

同时修复公开 M5Burner 当前社区固件下载：

- 新版本优先使用公开 metadata 的 `binFileName` 和
  `/firmware/<binFileName>` CDN URL；
- 旧版本继续回退到 `/community/.../version+1` URL；
- static analysis 支持 classic ESP32 `0x1000` bootloader、稀疏镜像和空白
  OTA slot。

六个热门设备的公开候选均下载并静态分析 `PASS`。

## 关键证据

- HCI GATT direct runner：`5/5 PASS`
- Device Service `core2-hci-gatt`：`PASS`
- 平台测试：`130/130 PASS`
- runtime coverage：`RUNTIME_COVERAGE_OK`
- peripheral catalog：`PERIPHERAL_CATALOG_OK`
- 公开固件下载与静态分析：`6/6 PASS`
- 320x240 PNG frame 可读；`/machine` QOM 可读
- evidence ZIP SHA256：
  `4deb7ca2ef41f0cd9a9ad9dbf01c2f3359fefbf5c81e8488dfae4070e3fa30c4`

## 文件

- `report.md`：实现、端到端验证、下载器修复和边界
- `run.json`：结构化记录
- `evidence/service-network.json`：Device Service `/network` 证据
- `evidence/service-summary.json`：session/frame/QOM/ZIP 摘要
- `evidence/firmware-downloads.json`：六个公开固件的 URL、大小、SHA256 和静态分析结果
- `evidence/test-results.txt`：回归结果

## 未覆盖项

- 六个公开固件的实际启动/UI/网络数据面：`NOT RUN`
- Bruce/SecuriSuite/Nesso_base 等应用的真实 WiFi/BLE 行为：`NOT RUN`
- BLE pairing/security/RF/coexistence：`NOT RUN`
- 真机：`NOT RUN`
