# PR #479 原生租约恢复的时钟边界

- 日期：`2026-12-12`
- 结果：`PASS`（virtual-device validation）
- 工作类型：`code_change`
- 复核：[第四轮独立复核](https://github.com/m5agent/agent-work-logs/blob/70bbe90af9261ffdcb026ab6aafd422732153a94/records/m5stack-esp-emulator/2026-12-12-captain-default-network/followups/2026-12-12-pr479-fourth-independent-review/report.md)
- 源码：[PR #479](https://github.com/m5agent/m5stack-esp-emulator/pull/479)，候选 `1f90fe6b003b8cee1dc93677b79484f2ac7c473b`
- 环境：隔离 Device Service 和 Chromium，Chain Captain 官方 UIFlow2 v2.5.5

服务确认清理后，工作台释放同一服务的原生启动限制。断线仍可启动浏览器 WASM，原租约恢复记录会保留。切换服务后舞台使用新服务的恢复状态。浏览器缺少 Web Locks 时，兼容的 Auto 启动使用 WASM。

- [复现步骤和测试输出](report.md)
- [结构化运行记录](run.json)
- [虚拟设备证据摘要](evidence/summary.json)

物理硬件、线上部署、云端账号绑定和完整来宾矩阵为 NOT RUN。
