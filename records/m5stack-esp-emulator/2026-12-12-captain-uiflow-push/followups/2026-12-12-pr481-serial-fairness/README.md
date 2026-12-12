# Chain Captain 默认串口与在线证据导出复验

- 日期为 2026-12-12（UTC+08:00），结果为 PASS（virtual-device validation）。
- 工作类型为代码修复与独立评审复验。[平台 PR #481](https://github.com/m5agent/m5stack-esp-emulator/pull/481)。
- 平台验证提交为 `8cdf3dfc4b2022e242f33b3c70af7875d3cc5a25`，以已合入 #482 的 `59b0b295c3653f4bb80616c2d9a4e08035944f1c` 为基础。
- 环境使用 macOS ARM64 上独立运行的原生 Device Service、Chain Captain 和 CoreS3 设备模型、Node 22.23.5 与 Python 3.13.15。

UART0 输出缺少换行时，基线默认流至少 514.3 ms 未收到已出现在原始 USB 流的完整行，直到重启后才读到。候选在首次从原始流读到标记后 1.4 ms 即从默认流读到它，且重启前后各有一条默认流 ROM banner。CoreS3 原版 USB CDC REPL 完成 4,096 字节回环与粘贴执行。运行中断开候选控制连接后，在线证据请求返回 HTTP 503。停机后证据 ZIP 保留 `complete: false` 和原因。

- [复现和检查报告](report.md)
- [结构化运行记录](run.json)
- [脱敏的同会话证据摘要](evidence/virtual-device.summary.json)
- [ESP-IDF 夹具源代码](code/main/main.c)

NOT RUN 包括物理硬件、本次浏览器来宾运行、真实账号云下发、部署和合并。ESP-IDF 夹具可从源代码重建，原始 ZIP 和固件二进制只保留哈希。摘要省略所有会话标识、地址、接入码和原始载荷。
