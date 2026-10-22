# Cardputer ADV UIFlow2 同实例 WiFi/BLE 验证

- 日期：`2026-10-22`
- 结果：`PASS`（同实例 WiFi+BLE 5/5；真机 `NOT RUN`）
- 工作类型：`code_change`
- 源码版本：`m5agent/m5stack-esp-emulator @ fba1fb1`；
  UIFlow2 `release/2.5.3 @ db526ecc`
- 环境：macOS Apple Silicon；`esp-emu 0.50.0`；ESP32-S3；无真机

## 结论

Cardputer ADV 同一 `esp-emu` guest 实例完成 WiFi 关联、DHCP、BLE
`BLEUARTServer`、外部 Bumble NUS GATT 写入和 guest 接收，5/5 PASS。

这与此前公开 CSI Radar 固件的 board `14/146` 自检问题相互独立。UIFlow2
网络数据面已经成立；该公开固件仍需要单独修复板级识别、显示、GPIO/I2C 和
keyboard 模型。

## 关键证据

- 测试基础固件：
  `e4f10bc9ce972c357df067eb80db968430b58224f01e0b9b1d2d8162a50bbede`
- WiFi+BLE probe 镜像：
  `8d71d09ab628e22d2189cd259e119b8b58636e1a928ab8a9fadb171dbff96df4`
- 完整匹配 ELF：
  `584b2b4a27eef76f2b1082a7ba04eba1c6f51ac23b25276a3a0f84604a237f94`
- Device Service session：
  `2edb59638a054495bb01b243b64ddfde`
- 5 项网络检查全部 `true`

## 文件

- `report.md`：实现、证据和边界
- `run.json`：结构化记录
- `evidence/cardputer-adv-wifi-ble-summary.json`：直接 runner 证据
- `evidence/device-service-session.json`：服务复现
- `evidence/test-results.txt`：构建和测试结果
- `patches/0001-cardputer-adv-uart-repl-test.patch`：测试构建修改

## 未覆盖项

- 公开 CSI Radar 固件板级 PASS：`NOT RUN`；
- 原厂业务应用网络行为：`NOT RUN`；
- 真机 WiFi/BLE：`NOT RUN`。
