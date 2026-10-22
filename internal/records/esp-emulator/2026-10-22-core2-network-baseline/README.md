# Core2 网络数据面与 radio 基线

- 日期：`2026-10-22`
- 结果：`PARTIAL`
- 工作类型：`code_change`
- 问题来源：非 Tab5 热门设备 WiFi/BLE 移植路线
- 源码版本：`m5agent/m5stack-esp-emulator @ 4cff362`
- 环境：Espressif QEMU 9.2.2、ESP-IDF v5.5.4、UIFlow2 v2.5.3

## 结论

classic ESP32/Core2 的 QEMU OpenETH 数据面已经通过：guest 获得 DHCP
租约，并从受控 HTTP peer 完整下载、校验 1 MiB 响应。

这只证明 Ethernet NIC、IP 栈和用户态网络后端可用，不证明 WiFi。运行
stock Core2 UIFlow2 WiFi 时，`network.WLAN(STA_IF).active(True)` 在
`register_chipv7_phy` 首次访问未映射的 `0x60033c00` 时 panic。stock BLE
则在 `BLE().active(True)` 后于 `btdm_app_ref_init` 首次访问未映射的
`0x3ff7120c` 时 panic。

因此当前明确 blocker 是 classic ESP32 WiFi PHY/MAC 与 Bluetooth
controller 模型缺失，而不是应用脚本、DHCP 参数或 QEMU 整体网络栈不可用。

## 关键证据

- OpenETH：获得 libslirp DHCP 租约、HTTP 200、1 MiB `complete=1`、`PASSED`
- WiFi：`PC=0x402f5b4d register_chipv7_phy`，
  `EXCVADDR=0x60033c00`
- BLE：`PC=0x402fa304 btdm_app_ref_init`，
  `EXCVADDR=0x3ff7120c`
- 平台回归：`101/101 PASS`
- runtime coverage：`RUNTIME_COVERAGE_OK`
- peripheral catalog：`PERIPHERAL_CATALOG_OK`

## 文件

- `report.md`：实现、失败路径、移植评估和边界
- `run.json`：结构化结果
- `evidence/core2-summary.json`：脱敏后的运行与哈希摘要
- `evidence/serial-excerpts.txt`：关键串口和符号化行
- `evidence/test-summary.txt`：回归摘要

## 未覆盖项

- Core2 stock WiFi：`FAIL`，缺 PHY/WiFi MAC 模型
- Core2 stock BLE：`FAIL`，缺 Bluetooth controller 模型
- 真机 radio：`NOT RUN`
- 同实例板级外设 + radio：`NOT RUN`
