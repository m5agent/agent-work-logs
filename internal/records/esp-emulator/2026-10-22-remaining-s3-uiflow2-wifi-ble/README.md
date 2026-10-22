# 剩余 S3 UIFlow2 同实例 WiFi/BLE 验证

- 日期：`2026-10-22`
- 结果：`PASS`（4/4 设备 WiFi+BLE 5/5；真机 `NOT RUN`）
- 工作类型：`code_change`
- 源码版本：`m5agent/m5stack-esp-emulator @ 741a22e`；
  UIFlow2 `release/2.5.3 @ db526ecc`
- 环境：macOS Apple Silicon；`esp-emu 0.50.0`；ESP32-S3；无真机

## 结论

StackChan、PaperColor、PaperMono 和 StamPLC 均在同一 `esp-emu` guest
实例完成 WiFi 关联、DHCP、BLE `BLEUARTServer`、外部 Bumble NUS GATT
写入和 guest 接收，direct runner 与 Device Service 各 5/5 PASS。

至此，所有已建模 ESP32-S3 设备以及 NanoC6/Nesso N1 都有 `validated`
设备级 WiFi/BLE 路径；Core2 和 Tab5 保持 `not-supported`。

## 关键证据

| 设备 | 测试镜像 SHA256 | ELF SHA256 | Service session |
| --- | --- | --- | --- |
| StackChan | `cbeed494...472c5a` | `bd050708...c65c14b` | `b5bca2aa...31e5f` |
| PaperColor | `e14626f0...e067` | `7971ac86...d8628` | `b4e74df5...d6aad` |
| PaperMono | `fc15057a...54979f` | `eb547395...1264b` | `c69448a0...f8380` |
| StamPLC | `2adef603...a8625` | `b130e31f...ef4ca` | `ab669b39...e837` |

完整 SHA256、serial/BLE 日志 hash 和 base hash 见
`evidence/results.json` 与 `evidence/device-service-sessions.json`。

## 文件

- `report.md`：统一执行和最终矩阵
- `run.json`：结构化记录
- `evidence/results.json`：direct runner 证据
- `evidence/device-service-sessions.json`：服务复现证据
- `evidence/test-results.txt`：平台检查结果
- `patches/`：四台设备的 UART-REPL 测试构建 patch

## 未覆盖项

- 原厂业务应用网络行为：`NOT RUN`；
- 真机 WiFi/BLE：`NOT RUN`；
- Core2 stock WiFi/BLE：仍 `not-supported`；
- Tab5：按用户要求暂不推进。
