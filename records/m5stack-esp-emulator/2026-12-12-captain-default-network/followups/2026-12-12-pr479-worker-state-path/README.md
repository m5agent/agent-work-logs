# PR #479 保留 Device Service 的状态与锁路径

- 日期：`2026-12-12`
- 结果：`PASS`（virtual-device validation）
- 工作类型：`code_change`
- 来源：[第八轮独立复核](https://github.com/m5agent/agent-work-logs/blob/3616af6bb4fb93b538e7543e5c8cedc9f8c268f5/records/m5stack-esp-emulator/2026-12-12-captain-default-network/followups/2026-12-12-pr479-eighth-independent-review/report.md)
- 源码：[PR #479](https://github.com/m5agent/m5stack-esp-emulator/pull/479)，候选 `9c5009475883b31f936ab52ee633b31231e616c2`
- 环境：隔离 Device Service 进程、Chromium、Chain Captain 官方 UIFlow2 v2.5.5

服务在打开独占锁前检查 worker 状态路径及其派生锁。三种并发启动均按预期被拒绝，已有服务的实例 ID 和锁 inode 保持不变。只读核对两个常驻 launchd 配置，均使用默认的 worker 路径。

- [验证报告和测试输出](report.md)
- [结构化运行记录](run.json)
- [脱敏证据](evidence/summary.json)

物理硬件、生产部署和完整来宾矩阵为 NOT RUN。
