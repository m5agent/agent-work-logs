# PR #479 由 Device Service 确认原生租约

- 日期：`2026-12-12`
- 结果：`PASS`（virtual-device validation）
- 工作类型：`code_change`
- 来源：[第五轮独立复核](https://github.com/m5agent/agent-work-logs/blob/9f6e20a98abebbb409de5df205afcb438a86da41/records/m5stack-esp-emulator/2026-12-12-captain-default-network/followups/2026-12-12-pr479-fifth-independent-review/report.md)
- 源码：[PR #479](https://github.com/m5agent/m5stack-esp-emulator/pull/479)，候选 `f9e106636103fafbd334844c94767b4425ff1aaf`
- 环境：两个独立 Device Service 状态目录、Chromium、Chain Captain 官方 UIFlow2 v2.5.5

服务持久化实例 ID 并签发创建凭证。浏览器经别名访问原实例时会保留恢复记录和原生限制。新控制凭据查询仍活跃的会话仅收到 `pending`，服务释放后返回 `released`，工作台清除记录和提示。

- [复现步骤、观察和测试输出](report.md)
- [结构化运行记录](run.json)
- [虚拟设备证据摘要](evidence/summary.json)

物理硬件、线上部署、账号绑定和完整来宾矩阵为 NOT RUN。
