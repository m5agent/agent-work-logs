# PR #481 默认串口 REPL 提示符复验

- 日期为 2026-12-12（UTC+08:00），结果为 PASS（virtual-device validation）。
- 工作类型为代码修复与独立评审复验。[平台 PR #481](https://github.com/m5agent/m5stack-esp-emulator/pull/481)。
- 验证提交为 `7c1a69fa443a4a50eb40c858fa7fd097e9999747`，对照为 `8cdf3dfc4b2022e242f33b3c70af7875d3cc5a25`。
- 环境使用 macOS ARM64、独立原生 Device Service、Chain Captain 和 Core2 设备模型、Python 3.13.15 和 Node 22.23.5。

Chain Captain 原版 MicroPython v1.26.1 的未换行提示符在旧版只出现在在线 UART0 捕获，默认流在停机后才出现。候选在 Chain Captain 和 Core2 的默认流及在线证据 ZIP 均读到真实的 `>>> `，期间未向来宾发送输入。普通尾部在源空闲 90 ms 后输出，4 KiB 以上的片段有 500 ms 窗口。前次串口夹具仍保留完整长行、独立重复行、USB-only 输出以及重启前后单条 ROM banner。原版 Chain Captain UIFlow2 的 Access Code 和 MQTT 1883 同时通过。

- [复现步骤与失败记录](report.md)
- [结构化运行及检查结果](run.json)
- [脱敏的同会话摘要](evidence/virtual-device.summary.json)

NOT RUN 包括 CoreS3 USB CDC 提示符、物理硬件、浏览器来宾、真实账号云推送、合并和部署。摘要只保留必要标记、计数和哈希，已去除会话标识、地址、接入码及原始载荷。
