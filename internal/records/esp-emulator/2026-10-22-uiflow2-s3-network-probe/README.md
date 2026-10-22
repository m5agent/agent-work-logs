# UIFlow2 StickS3 WiFi/BLE 探针与热门固件边界

- 日期：`2026-10-22`
- 结果：`PASS`（StickS3 模拟数据面）；热门固件调查为 `PARTIAL`
- 工作类型：`code_change`
- 源码版本：`m5agent/m5stack-esp-emulator @ 0ae4e41`
- 环境：macOS Apple Silicon；`esp-emu 0.50.0`；UIFlow2 `v2.5.3`；ESP-IDF `v5.5.4`；无真机

## 结论

同一套 `generic-observe --ble` 设备级 probe 已从 C6 扩展到 StickS3：

- 使用同源 UIFlow2 8 MB 构建和匹配 ELF；
- 使用 UART-REPL 测试配置让 UART0 可观察；
- WiFi scan、关联、DHCP、`BLEUARTServer` 和 Bumble NUS GATT 写入全部通过；
- guest 侧实际输出 `LANE_BLE_RX b'M5_LANE'`。

同时确认热门公开固件的边界：

- Cardputer ADV CSI Radar v2.0 的 BIN 可以实际下载并通过静态镜像检查；
- 该固件在 `esp-emu` 中打印 `auto detect board:146`，而当前板型表中 146 是
  PowerHub，不是 Cardputer ADV；
- 同一镜像在 QEMU `m5cardputeradv` 中打印 board `14`（旧 Cardputer），说明
  display/GPIO/I2C 板级自检尚未完全还原；
- 因此当前不能把该固件的网络失败归因于 WiFi/BLE，也不能把它作为 radio 回归；
- 部分公开候选 CDN 返回 404，已实际下载成功的候选才进入进一步静态分析。

## 关键证据

- StickS3 测试镜像 SHA256：`f735e3b256f22e3071787351595415e8296071c5fea2a52c8bb3f72b9db483e8`
- StickS3 ELF SHA256：`d66370b962d337bc880df44bec2833f2a6477dba4e665261b01aff1150a89d01`
- 组合 probe checks：5/5 PASS
- Cardputer ADV CSI BIN SHA256：`86a37d207c7a9f093db62e1218afccbf87cadc80a37085938919081fc63cf431`
- 平台测试：111/111 PASS

## 文件

- `report.md`：实现、成功路径和失败边界
- `run.json`：结构化记录
- `evidence/sticks3-wifi-ble-summary.json`：S3 checks
- `evidence/public-firmware-boundaries.md`：公开固件和板型探测记录
- `evidence/cardputeradv-csi-qemu.txt`：QEMU/UIFlow 板型探测摘要
- `evidence/device-service-board-diagnosis.json`：服务端板级阻塞分类

## 未覆盖项

- 真机 StickS3 WiFi/BLE：`NOT RUN`；
- Cardputer ADV 的网络功能：`NOT RUN`，被 pre-network 板级自检阻塞；
- AtomS3R 官方镜像 WiFi：`NOT RUN`，串口只显示 I2C/WebSocket 日志，probe marker 未出现；
- 原厂业务应用网络行为：`NOT RUN`；探针替换了 `boot.py`/`main.py`；
- 同一个 QEMU 实例中的完整板级外设 + WiFi/BLE：`NOT RUN`。
