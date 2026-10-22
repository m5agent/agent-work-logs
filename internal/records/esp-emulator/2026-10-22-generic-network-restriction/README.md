# ESP Emulator 未知固件网络隔离

- 日期：`2026-10-22`
- 结果：`PASS`
- 工作类型：`code_change`
- 问题来源：内部固件审查安全边界讨论
- 源码版本：`m5agent/m5stack-esp-emulator @ 0c970a4`
- 环境：`esp-emu 0.50.0`、Device Service `v1`、ESP32-S3

## 结论

Device Service 的 `generic-observe` 现在默认使用
`user,restrict=yes` 网络后端，未知固件仍可完成 guest DHCP，但不能直接
触达工作站 LAN 或公网。已验证的测试 profile 默认保持 `user`。

`network.net_mode` 只接受 `user` 与 `user,restrict=yes`，并传递到
runner 和证据文件。使用 MotoNav v7.12.3 的真实 Device Service
`generic-observe` 会话确认实际运行命令和 `evidence.json` 都记录了
restricted backend。结果为 `PARTIAL`，符合未知固件观察的既有边界：
证明固件进程、串口路径和隔离网络后端运行，不证明业务功能。

## 关键证据

- 平台回归：`101/101 PASS`
- runtime coverage：`RUNTIME_COVERAGE_OK`
- peripheral catalog：`PERIPHERAL_CATALOG_OK`
- OpenAPI YAML 解析：PASS
- Device Service session：
  `0374615c9abe469bad0f0b388c7d1a66`
- network backend：
  `user,restrict=yes`
- network result：`PARTIAL`
- firmware：
  `ba559b32db14753a992c317713e903ed054352e9e26d68caf437eda4cf1a3f0f`

## 文件

- `report.md`：实现、执行和边界
- `run.json`：结构化结果
- `evidence/session-summary.json`：脱敏后的会话证据摘要
- `evidence/test-summary.txt`：回归与静态检查摘要

## 未覆盖项

- 真机 WiFi/BLE：`NOT RUN`
- 第三方固件恶意代码隔离：`NOT RUN`；restricted user-mode 网络不是完整
  恶意软件沙箱
- 外部互联网、TLS 和云端服务：`NOT RUN`
