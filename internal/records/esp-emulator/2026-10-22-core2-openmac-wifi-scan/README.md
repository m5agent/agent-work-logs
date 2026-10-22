# Core2 OpenMAC stock WiFi 扫描 bring-up

- 日期：`2026-10-22`
- 结果：`PARTIAL`
- 工作类型：`code_change`
- 问题来源：用户要求把非 Tab5 热门设备的 WiFi/BLE 真正移植到模拟链路，并验证 arbitrary firmware 边界
- 源码版本：`m5agent/m5stack-esp-emulator @ 0aeed95a7376034190a0b151388135e860dbd33e`
- follow-up 源码版本：`m5agent/m5stack-esp-emulator @ 50bb3a5530ed9a746690bbf45928c7896ab5e88b`
- 环境：macOS Apple Silicon；QEMU 9.2.2 临时副本；官方 Core2 UIFlow2 v2.5.3；无真机

## 结论

参考 `esp32-open-mac/qemu` 的经典 ESP32 WiFi 模型已经移植为一个可选
QEMU 9.2.2 补丁。stock Core2 UIFlow2 现在可以：

- 将 `network.WLAN(network.STA_IF)` 激活；
- 调用真实 `scan()` 并返回 3 个虚拟 AP；
- 在 QEMU 侧观察到 probe request、beacon 和 probe response。

扫描结果为 `4/4 PASS`。follow-up 进一步修复 QEMU NIC reentrancy guard，
使 stock firmware 完成 association、DHCP、IP 配置和受控 HTTP。因此后半段
数据面已从“bridge 崩溃”推进为 `PASS`：

- WiFi scan：`PASS`；
- 802.11 association：`PASS`；
- DHCP/IP：`PASS`，地址 `10.0.2.15/24`；
- 受控 HTTP：`PASS`，收到 `HTTP/1.0 200 OK`；
- DNS/公网：`NOT RUN`；
- BLE：`NOT RUN`；
- 真机：`NOT RUN`。

## 关键证据

- 平台测试：`121/121 PASS`；
- QEMU patch apply check：`PASS`；
- Core2 stock UIFlow2 scan：`4/4 PASS`，每次 `CORE2_WIFI_SCAN_OK 3`；
- 含 DHCP/HTTP 的完整 harness：`4/5 PASS`；唯一失败是 WiFi active
  之前已知的间歇 cache panic；
- follow-up probe SHA256：
  `6045c71a8de7f3d41867d986af30523164de25194d0ed75397f3910366de35af`；
- follow-up QEMU SHA256：
  `6ef757205836f970dde459e9d18f636e073e56870a3f3e340d5650286a1588ac`；
- 当前 QEMU patch SHA256：
  `2ddf1d17daaae5fe9d2bb6f1851d7303156167d35f7f1b54b99cb068baece70e`；
- harness firmware SHA256：
  `89b205046c018140f29101c3e2c6fc4f8a3a0d3c23292dcef1d734092ca584d5`；
- temporary QEMU SHA256：
  `49c499b0b5d18254c24b25d6b26d19711c09f14060ffd50fa9dbbb888fe1c67f`；
- QEMU patch SHA256：
  `c436787a1b0103b137f3febb1a3bde3a4b0d60873eecc0db12e3307bb3d70278`。

## 文件

- `report.md`：移植、验证、根因和边界
- `run.json`：结构化记录
- `evidence/serial-summary.log`：已删除 synthetic BSSID 的串口摘要
- `evidence/qemu.stdout`：probe/beacon 侧日志
- `evidence/qemu.stderr`：harness 终止信息
- `evidence/run-summary.json`：哈希与结果
- `evidence/test-results.txt`：回归结果
- `evidence/follow-up-serial-summary.log`：DHCP/IP/HTTP 串口摘要
- `evidence/follow-up-qemu.stdout` / `.stderr`：follow-up QEMU 日志
- `evidence/follow-up-run-summary.json`：新哈希与结果
- `evidence/test-results-follow-up.txt`：follow-up 回归结果

## 未覆盖项

- DNS 和公网访问：`NOT RUN`；
- BLE controller：`NOT RUN`；
- Device Service Core2 network profile：`NOT RUN`，目录仍保持
  `network_status=not-supported`；
- 真机射频、连接和兼容性：`NOT RUN`；
- 默认 QEMU checkout 尚未应用该 patch，当前证据来自隔离临时构建。
