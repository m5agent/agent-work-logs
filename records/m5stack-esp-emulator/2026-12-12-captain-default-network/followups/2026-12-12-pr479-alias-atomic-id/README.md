# PR #479 服务别名恢复与实例 ID 首次写入

- 日期：`2026-12-12`
- 结果：`PASS`（virtual-device validation）
- 工作类型：`code_change`
- 来源：[第六轮独立复核](https://github.com/m5agent/agent-work-logs/blob/61d14fdd5ad9f46c38fa5b2541db64c57b4e5a8b/records/m5stack-esp-emulator/2026-12-12-captain-default-network/followups/2026-12-12-pr479-sixth-independent-review/report.md)
- 源码：[PR #479](https://github.com/m5agent/m5stack-esp-emulator/pull/479)，候选 `47665b9eb2f7704b19fe9c5c9b8e544b8170ced7`
- 环境：独立 Device Service、Chromium 和 Chain Captain 官方 UIFlow2 v2.5.5

原地址断线后，同一实例的别名确认租约已结束并解锁原生启动。首次写入被 SIGKILL 打断后，服务能够重新启动，也能迁移此前留下的零字节实例 ID 文件。

- [复现和测试输出](report.md)
- [结构化运行记录](run.json)
- [虚拟设备证据摘要](evidence/summary.json)

物理硬件、生产部署和完整来宾矩阵为 NOT RUN。
