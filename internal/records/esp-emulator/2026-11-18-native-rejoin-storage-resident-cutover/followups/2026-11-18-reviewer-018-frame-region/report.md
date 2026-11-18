# Reviewer 0.18 常驻更新

本次切换 Reviewer，源码为 `ce92d559873602963e036e8d804a322cf2428823`，发布合约 `0.18.0`。配套 Device Service 仍用 `1.84.0`，接口字节保持一致。

第一次切换预检发现备份后新增了一条已终止的任务，历史从 100 条增至 101 条。预检在服务重启前挡住该次操作。重新建立与当前历史一致的备份后再次执行，回读 21 项文件均和固定候选一致，保留 101 条任务及历史，提交设置一致。未提交 Burner。 [回读摘要](evidence/reviewer-018-live-readback.summary.json)

隔离 Reviewer 的相同源码已完成原版字典的正反验证。 [隔离原版验证](../../../../../../records/esp-emulator/2026-11-17-cardputerdict-tab5-coordinates/followups/2026-11-18-cardputerdict-adv050-lookup/report.md)
