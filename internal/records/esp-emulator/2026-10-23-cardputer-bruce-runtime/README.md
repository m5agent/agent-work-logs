# Cardputer ADV 公开 Bruce 固件运行验证

- 日期：`2026-10-23`
- 结果：`PARTIAL`
- 工作类型：`hardware_test`
- 问题来源：公开热门固件运行矩阵的 Cardputer 后续样本
- 源码版本：`m5agent/m5stack-esp-emulator @ 5f78c8e65a24a7137c3e9adc721cf2ed48582ddf`
- 环境：macOS Apple Silicon；Device Service `/api/v1`；QEMU S3；无真机

## 结论

公开 `Bruce for Cardputer & ADV 1.16` 在 `cardputer-adv` 模拟设备中：

- ROM/bootloader 启动；
- 进入 Arduino app；
- 驱动 240x135 ST7789 framebuffer；
- 显示非黑应用错误页 `LittleFS is Full`。

因此 bootloader、app、显示链为 `PASS`；应用可用性仍为 `PARTIAL`，因为
LittleFS mount/format 未完成。

## 关键证据

- M5Burner firmware ID：`1897200000000002864`
- CDN SHA256：
  `a0e1346db08fdfe7adf4a8f206530fc9ed1a4e2f551d91512000d0a2889bee77`
- Device Service firmware：
  `30f8ada7a0234978dbe515d6d83c0abd56fcd51e9b209beb00cbec6c8e462f4b`
- session：`87241d581c1e4498b9ec40fdd9b6d8d4`
- frame：240x135，SHA256
  `ae4ba015f6304a765c47efe543a43fd235740b410b6ec2cc63ad8ef085533fa5`
- serial 中 LittleFS 报 corrupted dir pair / mount failed。

## 文件

- `report.md`：运行过程、截图和边界
- `run.json`：结构化记录
- `evidence/results.json`
- `evidence/cardputer-adv-bruce.png`

## 未覆盖项

- LittleFS 修复：`NOT RUN`
- Bruce 的 WiFi/BLE 功能：`NOT RUN`
- 原版 Cardputer 与 ADV 的板级差异：未单独验证
- 真机：`NOT RUN`
