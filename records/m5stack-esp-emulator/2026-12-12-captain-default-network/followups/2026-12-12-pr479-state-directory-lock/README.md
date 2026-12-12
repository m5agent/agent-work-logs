# PR #479 Device Service 状态目录独占锁

- 日期：`2026-12-12`
- 结果：`PASS`（virtual-device validation）
- 工作类型：`code_change`
- 来源：[第七轮独立复核](https://github.com/m5agent/agent-work-logs/blob/980a603bda84f6f7a50e7a067fa65a6e3de7973f/records/m5stack-esp-emulator/2026-12-12-captain-default-network/followups/2026-12-12-pr479-seventh-independent-review/report.md)
- 源码：[PR #479](https://github.com/m5agent/m5stack-esp-emulator/pull/479)，候选 `f77149053963e5c50408c8d145d756339d41cc5e`
- 环境：隔离 Device Service、Chromium、Chain Captain 官方 UIFlow2 v2.5.5

同一状态目录的第二个 Device Service 会在读取会话状态前退出，即使使用不同的 worker 状态文件。SIGKILL 后可用原实例 ID 重启，启动时回收未发布的临时文件。Chain Captain 的 Unit 面板正常显示暂无接线接口。

- [复现步骤和测试输出](report.md)
- [结构化运行记录](run.json)
- [虚拟设备证据摘要](evidence/summary.json)

物理硬件、生产部署和完整来宾矩阵为 NOT RUN。
