# PR #479 第四轮独立复核

- 日期 2026-12-12
- 类型 `pr_review`
- 结果 `FAIL`，virtual-device validation
- 范围基线 `c26ddef7f44a2700e6e47806d8c54107ab9c08bf` 至候选 `e0f5334ee19504a224f702270b940e5f91288ad0`
- 环境为 macOS、隔离 Device Service、Chromium、Chain Captain 官方 UIFlow2 v2.5.5

第三轮指出的新服务切换和 opener 所有权缺陷在候选中得到修复。浏览器时钟前拨一小时后，工作台允许丢弃记录，而同一服务仍报告原租约有效、剩余约 595 秒。此 P2 问题阻止合并。[PR #479](https://github.com/m5agent/m5stack-esp-emulator/pull/479)

- [复核报告](report.md)
- [记录结构](run.json)
- [脱敏运行结果](evidence/observations-summary.json)

物理硬件、完整运行矩阵和 16 MiB 限速上传为 `NOT RUN`。
