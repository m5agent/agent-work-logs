# Chain Captain 云下发与串口取证

- 日期为 2026-12-12，结论为 PARTIAL，原生串口修复通过 virtual-device validation。
- 工作类型为代码修复与原版固件回归。[平台 PR #481](https://github.com/m5agent/m5stack-esp-emulator/pull/481)。问题来源为 Chain Captain UIFlow2 v2.5.5 的 TCP 重置和重复启动日志。
- 平台基线为 `2869666779256a5c47a9de4ba8f63fdd69891764`，串口修复为 `6cbcd8f7efea9b56552aa5fd9e28a7de9368a2b0`。
- 环境为 macOS ARM64 上的隔离 Device Service、esp32sim 和本地 MQTT 对端。

单次启动在 UART0 和 USB Serial/JTAG 各有一套日志。修复后，默认串口只接收 UART0，USB 日志通过独立通道读取。模拟 MQTT 下发复现了默认策略拒绝 HTTPS，使用测试端点的同一固件完成资源校验和代码出帧。云端实际下发的下载地址未取到，默认策略继续等待 NET-09 验收。

- [完整报告](report.md)
- [运行摘要](run.json)
- [脱敏证据](evidence/virtual-device.summary.json)

真实云推送及真实资源 URL、浏览器来宾和物理硬件均为 NOT RUN。

- [TCP 出站决策取证与原版固件复验](followups/2026-12-12-tcp-egress-audit/README.md)
- [串口与 TCP 审计复审修复](followups/2026-12-12-pr481-482-75-review-fixes/README.md)
- [取证与串口拆分复验](followups/2026-12-12-decouple-audit-and-serial/README.md)

- [#481 无换行、重启和在线取证复验](followups/2026-12-12-pr481-serial-fairness/README.md)
- [#481 在线 MicroPython 提示符复验](followups/2026-12-12-pr481-live-repl-prompt/README.md)
- [#481 的 4,095 字节串口边界复核](followups/2026-12-12-pr481-boundary-conflict/README.md)
- [#481 串口换源和分路标记验证](followups/2026-12-12-pr481-authoritative-serial/README.md)
- [#481 网页 ROM 显示去重](followups/2026-12-12-pr481-rom-view-only/README.md)
