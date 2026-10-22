# Core2 HCI-UART BLE GATT 双向数据面

- 日期：`2026-10-23`
- 结果：`PASS`
- 工作类型：`code_change`
- 问题来源：用户要求推进非 Tab5 热门设备的 WiFi/BLE 真实数据面，并验证公开固件/模拟器差异
- 源码版本：`m5agent/m5stack-esp-emulator @ ffe7225ded4078122502b74caada2e4302eefc3c`
- 环境：macOS Apple Silicon；QEMU 9.2.2；Core2 UIFlow2 v2.5.3 HCI-UART 测试构建；Bumble；无真机

## 结论

Core2 UIFlow2 的 NimBLE host 已通过 QEMU 的真实 UART1 FIFO/chardev 建立
H4 字节流，并连接一个 Bumble controller。同一 Bumble link 上的第二个
peer 完成：

- 扫描并发现 `M5-CORE2-HCI`；
- 建立 BLE connection；
- 发现 NUS service；
- 订阅 TX characteristic；
- 向 RX 写入 `M5_CORE2_HCI`；
- guest 收到 payload 并回 notify `ACK:M5_CORE2_HCI`；
- 外部 peer 收到并校验 notify。

最终连续 `5/5` 次完整流程 PASS。这不是固定 HCI event，也不是 Python
marker 注入；ACL/GATT 数据由 guest、Bumble controller/link 和外部 peer
共同完成。

结论边界是 **HCI-offload 数据面**。原生 ESP32 Bluetooth radio/controller
模型、RF、共存、配对/安全和真机行为仍未完成。

## 关键证据

- 源码提交：`ffe7225ded4078122502b74caada2e4302eefc3c`
- 公开 Core2 UIFlow2 base SHA256：
  `b228c0e2d877e77a8a352e917ed84f4da8ea92d15b25e28f431a2999620fe3c4`
- HCI-UART app BIN SHA256：
  `6b69f2588a4574fdb00426f3cb6348fca393c598df361306d050f29b81b53433`
- HCI-UART app ELF SHA256：
  `7e34893f57966309330c1ceaa2cf68b3c98bd0c4909176437ea9ceac5f45651d`
- 完整 16 MiB 测试镜像 SHA256：
  `2830d1b79cd1ac23572f60e1895487f91b4bed48937cb8591e7d6b1709c939af`
- 连续复跑：`5/5 PASS`
- 平台测试：`126/126 PASS`
- runtime coverage：`RUNTIME_COVERAGE_OK`
- peripheral catalog：`PERIPHERAL_CATALOG_OK`

## 文件

- `report.md`：根因、实现、验证、边界与回滚
- `run.json`：结构化记录
- `evidence/firmware-summary.json`：镜像、ELF、配置和关键 SHA256
- `evidence/repeatability.json`：五次运行与 marker 汇总
- `evidence/ble-probe-summary.log`：外部 peer 协议级摘要
- `evidence/serial-summary.log`：guest 串口 marker 摘要
- `evidence/test-results.txt`：平台和静态检查结果

## 未覆盖项

- 原生 ESP32 BT radio/controller：`NOT RUN`
- RF 距离、时序、共存和性能：`NOT RUN`
- BLE 配对、加密、安全和生产吞吐：`NOT RUN`
- 长稳、多连接和异常断开矩阵：`NOT RUN`
- 真机：`NOT RUN`
