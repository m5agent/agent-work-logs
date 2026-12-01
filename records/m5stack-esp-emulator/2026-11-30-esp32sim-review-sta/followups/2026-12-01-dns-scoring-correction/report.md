# #238 DNS 判定更正

通用审查配置只要求 DHCP。上一轮独立复验额外加入了对夹具 DNS 名称的测试断言。设备服务把未观察到的断言记录为 `dns_failed`。原版说明描述本地电视发现与 IP 控制，未声明使用 DNS 或命名服务端点。保存的 14 包抓包有 DHCP DORA，但没有 DNS 请求。原抓包、网络回执和镜像未改写。 [原始 virtual-device validation](https://github.com/m5agent/agent-work-logs/blob/bb7080003b94f109150e4d4af76a67fd00e88224/records/m5stack-esp-emulator/2026-11-30-esp32sim-review-sta/followups/2026-12-01-meta-tv-ir-sta/report.md)

审查按同来宾包与解析事件判定。已观察到失败查询时保留 FAIL 和 `dns_failed`。完整抓包无查询时，按原版声明确定是否需要解析。无需 DNS 为 `NOT_USED`，明确要求解析的固件为 FAIL 和 `dns_not_attempted`。缺少完整抓包时保留原始结论，独立断言失败或隔离失败仍会阻止通过。

| 检查 | 原 META TV IR 同一保存会话 |
|---|---|
| WPA2 关联、DHCP、夹具隔离 | PASS |
| DNS | NOT_USED，无查询，无声明需要解析 |
| STA 夹具数据面 | PASS，范围为已证明的入网与 DHCP |
| 电视发现 | NOT_USED，无配置电视对端 |
| 电视与红外 | EXTERNAL_DEPENDENCY / `tv_ir_peer` |

镜像 SHA-256 为 `a4c465609d09150b5b77f1be52b1e91679bd73842672c8f2cf037b4a6eaa2c4d`，抓包 SHA-256 为 `afe215f8dc9205ca169890a0a00494720e25d0fba38a19a1efd40fb905beb164`，原网络回执 SHA-256 为 `9780eba44696e56dc2487abbdf3ae67f793df53f0000c12fe79bc860a3954908`。重新解析完整包并核对会话清单、原镜像与保存说明。暂存代码与已部署代码的复判结果完全一致。没有重跑来宾或提交固件。

Python 3.9 与 3.12 各 614 项测试通过。回归覆盖 NXDOMAIN、有查询但无有效应答、无查询但明确声明需要解析、无查询且无声明需要解析，以及抓包不完整或其他断言失败。#238 保持已关闭。审查服务维持 shadow，提交禁用。证据摘要省略任务标识、地址、原始流量和部署配置。
