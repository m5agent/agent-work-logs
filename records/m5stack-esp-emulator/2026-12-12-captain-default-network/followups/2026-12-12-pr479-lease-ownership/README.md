# PR #479 原生会话释放与跨标签页恢复

- 日期：`2026-12-12`
- 结果：`PASS`（virtual-device validation）
- 工作类型：`code_change`
- 来源：[第三轮独立复核](https://github.com/m5agent/agent-work-logs/blob/2c22edd5964d22c5648136dbff08939cfe3b59b9/records/m5stack-esp-emulator/2026-12-12-captain-default-network/followups/2026-12-12-pr479-third-independent-review/report.md)
- 源码：[PR #479](https://github.com/m5agent/m5stack-esp-emulator/pull/479)，候选 `e0f5334ee19504a224f702270b940e5f91288ad0`
- 环境：隔离 Device Service 和 Chromium，Chain Captain 官方 UIFlow2 v2.5.5

已释放的原生租约可从恢复协议确认，即使普通会话历史已清理。同源 opener 标签页可继承恢复记录，浏览器独占锁保障原标签页继续持有租约。旧服务的恢复记录可保留，其他服务仍可连接并启动。

- [复现步骤和测试输出](report.md)
- [结构化运行记录](run.json)
- [虚拟设备证据摘要](evidence/summary.json)

物理硬件、线上部署、云端账号绑定和完整来宾矩阵为 NOT RUN。
