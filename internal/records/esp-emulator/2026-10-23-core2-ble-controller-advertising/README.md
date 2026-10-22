# Core2 classic ESP32 BLE controller and advertising bootstrap

- 日期：`2026-10-23`
- 结果：`PARTIAL`
- 工作类型：`code_change`
- 问题来源：用户要求把非 Tab5 热门设备的 WiFi/BLE 从独立 harness 推进到可重复的 Device Service 验证
- 源码版本：`m5agent/m5stack-esp-emulator @ 886c83ace6481b131524ffe44c5f79557449bd92`
- 环境：macOS Apple Silicon；QEMU 9.2.2；Core2 UIFlow2 v2.5.3；无真机

## 结论

classic ESP32 的缺失 Bluetooth RAM/control window 已经建立为 QEMU 设备模型，
stock Core2 UIFlow2 现在可以完成：

- `bluetooth.BLE().active(True)`；
- GAP name 配置；
- HCI reset；
- BT controller reset；
- EA fine-timer 初始化；
- `gap_advertise()` 返回成功。

Device Service 新增 experimental `runtime=qemu-ble` 和
`profile=core2-ble-advertise`，在同一 QEMU 实例保留 serial、frame、QMP/QOM
与证据包。

这是 controller/control-plane `PASS`，不是完整 BLE 数据面 `PASS`。外部
Bumble peer 尚未观测到 advertisement，连接、GATT discovery/write、
ACL 数据和真实射频均为 `NOT RUN`。

## 关键证据

- 源码提交：`886c83ace6481b131524ffe44c5f79557449bd92`
- QEMU BT patch SHA256：
  `49aeff749f73667c60e346efa3f67de67b36fb5d44f5ed7bb0ce91a32042f891`
- patched QEMU SHA256：
  `2a09272c5c5975bf94c75ab0afef12f6be8250e91edd356b50e399de8b20075d`
- UIFlow2 BLE probe SHA256：
  `b5e66784011e311250c0b994ffa93ecc4119fb99ca35aff5b0c9b7f85e99238f`
- direct runner：显式 after-main retry 下 `3/3 PASS`；其中一次需要第 2 次
  attempt 才完成 advertising；
- Device Service session：
  `d267667f9354476bbc4499224cf930ac`
- 同实例 BLE evidence 四项全 PASS：
  `active=True`、GAP config、advertising OK、terminal PASS；
- 平台测试：`126/126 PASS`；
- runtime coverage：`RUNTIME_COVERAGE_OK`；
- peripheral catalog：`PERIPHERAL_CATALOG_OK`；
- QEMU patch apply check：`PASS`；
- frame/QOM：`320x240 PNG` 可读，`/machine` 为 `m5core2-machine`；
- evidence ZIP SHA256：
  `4112ef9707bc090d3ec66e28fc0b222a37e3f0c802ba1b7a627213d31d243297`。

## 文件

- `report.md`：根因、模型行为、验证与边界
- `run.json`：结构化记录
- `evidence/network-evidence.json`：Device Service BLE evidence
- `evidence/session-events.json`：最终 session 生命周期
- `evidence/serial-summary.log`：BLE marker 与边界
- `evidence/repeatability.json`：三次 direct runner 结果
- `evidence/gdb-trace-summary.txt`：HCI 到 controller 的真实调用链
- `evidence/service-summary.json`：frame/QOM/evidence 摘要
- `evidence/test-results.txt`：回归结果

## 未覆盖项

- 外部 BLE scanner/peer：`NOT RUN`；
- 空中 advertisement 的第三方观测：`NOT RUN`；
- connection、GATT discovery/subscribe/write、ACL：`NOT RUN`；
- 多版本 UIFlow2/ESP-IDF 兼容性：`NOT RUN`；
- 真机：`NOT RUN`；
- 默认 QEMU checkout 集成：`NOT RUN`，当前由环境变量选择隔离构建。
