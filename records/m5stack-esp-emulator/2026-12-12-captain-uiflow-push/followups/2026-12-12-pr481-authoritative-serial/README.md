# PR #481 串口换源和分路标记验证

- 日期为 2026-12-12（UTC+08:00），结果为 PASS（virtual-device validation）。
- 工作类型为代码修复与回归验证。[平台 PR #481](https://github.com/m5agent/m5stack-esp-emulator/pull/481)。
- 平台提交为 `cc0a390369bad994ff592063e840716525a88ec4`，前一轮为 `7c1a69fa443a4a50eb40c858fa7fd097e9999747`。
- 验证使用 macOS ARM64、原生 Device Service 独立候选、Chain Captain 和 Core2 设备模型、Node 22.23.5 与 Python 3.13.15。

默认串口在换源时分开未终止尾部和下一来源的输出。在 4,095 字节用例中，默认流的前缀、USB 行、UART 后缀各占一行。UART0 原始流保留整行，启动用 `ready_marker` 及在线 `/wait` 均识别了只在原始流中完整的标记。4,096 和 4,312 字节用例保留整行，短提示和 USB 行分开。两台原版 MicroPython 来宾的提示符、逐字回显和原版 Chain Captain UIFlow2 启动通过。

- [详细复现与行为说明](report.md)
- [结构化检查结果](run.json)
- [同会话脱敏摘要](evidence/serial.summary.json)
- [ESP-IDF 串口夹具源码](code/main/main.c)

NOT RUN 包括真机、浏览器来宾、CoreS3 USB CDC 提示符、真实账号云下发、合并和部署。摘要省略会话标识、地址、接入码和原始载荷。
