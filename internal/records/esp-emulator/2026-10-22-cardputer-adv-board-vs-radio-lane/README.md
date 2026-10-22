# Cardputer ADV 公开固件：板级 lane 与 radio lane 分裂

- 日期：`2026-10-22`
- 结果：`PARTIAL`
- 工作类型：`code_change`
- 问题来源：用户要求验证热门非 Tab5 设备上的通用 WiFi/BLE 固件移植，并追问寄存器注入是否真正覆盖板级行为
- 源码版本：`m5agent/m5stack-esp-emulator @ 52cb100ecce323c3e513305c05ec915c151311d3`
- follow-up 源码版本：`m5agent/m5stack-esp-emulator @ 6602d240`
- 环境：macOS Apple Silicon；Device Service 本地租约服务；`esp-emu 0.50.0`；QEMU 多板 S3 lane；无真机

## 结论

公开 Cardputer ADV CSI Radar 固件在同一条代码路径上暴露了两个 split lane 的
真实边界：

- `esp-emu` network lane 有可工作的 WiFi/BLE 数据面，但只看到 PowerHub
  假阳性 board `146`，固件在联网前停止；
- QEMU `m5cardputeradv` 能看到旧 Cardputer board `14` 并显示
  `No networks.` 扫描界面，但没有经典/新一代 S3 WiFi 与 BLE controller；
- 因而当前任何单 lane 都不能同时满足该固件的板级初始化和真实网络数据面。

本轮新增了受验证的 SoC I2C register-file 透传，但它没有解开该固件阻塞，
也没有被包装成完整板级模拟。根因进一步定位到 M5GFX SPI 面板自动探测失败后，
M5Unified 的 PowerHub 探针被 `esp-emu` 内置 EEPROM `0x50` 误触发。

## 关键证据

- Device Service network session：
  `6d6a0528cc0e4711897203d52d0db7f9`；
- Device Service QEMU session：
  `93101e24804c45b688bb59142c70048a`；
- 固件大小 `4 MiB`，SHA256
  `86a37d207c7a9f093db62e1218afccbf87cadc80a37085938919081fc63cf431`；
- 平台测试 `115/115 PASS`；
- `RUNTIME_COVERAGE_OK`、`PERIPHERAL_CATALOG_OK`；
- QEMU 240x135 首帧包含 `No networks.`，但串口还出现 reset/core-dump
  信号，因此视觉层只记 `PARTIAL`；
- follow-up session `41b96226af534a06812f5cd0f75abf40` 已复现同一 board
  `146`，新的诊断补上 `blocking_layer=board`、
  `network_data_plane=NOT RUN` 和 `board_ids=[146]`；
- 所有证据均为仿真，不代表真实射频或真机行为。

## 文件

- `report.md`：根因、两条 lane 的执行和后续路线
- `run.json`：结构化记录
- `evidence/esp-emu-network-serial.log`：board `146` 阻塞串口
- `evidence/qemu-board-serial.log`：board `14` 与 reset 串口
- `evidence/qemu-board-frame.png`：`No networks.` 扫描界面
- `evidence/run-summary.json`：会话、哈希和结果摘要
- `evidence/test-results.txt`：构建/契约检查结果
- `evidence/follow-up-diagnosis-summary.json`：分类器修正后的复测证据
- `evidence/test-results-follow-up.txt`：follow-up 回归结果

## 未覆盖项

- 同一个 guest 实例中的板级 SPI/GPIO/I2C + WiFi/BLE：`NOT RUN`；
- Cardputer ADV 的正确 board `24`：`NOT RUN`；
- QEMU 中扫描到虚拟 SSID 或完成 DHCP：`NOT RUN`；
- 真实 Cardputer ADV 射频和整机行为：`NOT RUN`；
- Tab5：按当前任务范围不推进。
