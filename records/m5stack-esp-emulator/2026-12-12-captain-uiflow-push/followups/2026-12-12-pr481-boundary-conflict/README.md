# PR #481 的 4,095 字节串口边界复核

- 日期为 2026-12-12（UTC+08:00）。交付状态为 PARTIAL，4,095 字节验收为 FAIL。
- 工作类型为代码复核和可重放边界诊断。[平台 PR #481](https://github.com/m5agent/m5stack-esp-emulator/pull/481)。
- 评估的是原有 head `7c1a69fa443a4a50eb40c858fa7fd097e9999747`，基于 `59b0b295c3653f4bb80616c2d9a4e08035944f1c`。
- 环境使用 macOS ARM64、原生 Device Service 独立候选、Chain Captain 和 Core2。按主机提供的 Node 22.23.5、Python 3.13.15 和 ESP-IDF v5.5.5 验证。

虚拟设备验证在 Chain Captain 连续两轮复现两种拼行。4,095 字节用例的 UART0 原始流有两条完整行，默认流有零条。在同一时序的确定性回放中，规则 1 分开两路输出，4,095 字节仍无法保留成一整行。规则 2 的现有长行资格从 4,096 字节开始。4,096 字节对照保留了完整 UART 行，随后转发 USB 完整行。这一轮没有推送平台代码变更。

- [精确时序、命令和现场对照](report.md)
- [结构化运行与检查结果](run.json)
- [现场和回放证据摘要](evidence/console-boundary.summary.json)
- [确定性规则回放](code/rule-boundary.py)

NOT RUN 包括修改后的平台候选、物理硬件、浏览器来宾、CoreS3 USB CDC、真实账号云下发、合并和部署。摘要只保留必要标记和哈希，省略会话标识、主机地址、Access Code 和原始 ZIP。
