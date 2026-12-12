# PR #479 第七轮独立复核

- 日期 `2026-12-12`
- 结果 `FAIL`（virtual-device validation）
- 工作类型 `review`
- 来源 [PR #479](https://github.com/m5agent/m5stack-esp-emulator/pull/479)
- 复核基线 `f9e106636103fafbd334844c94767b4425ff1aaf`
- 复核候选 `47665b9eb2f7704b19fe9c5c9b8e544b8170ced7`
- 环境 macOS launchd、隔离 Device Service、Chain Captain 原生及 Chromium WASM

并发启动时，分别指定 worker 状态文件的两个进程可以覆盖已发布的实例 ID。基线持久化回执在重启后仍可查询，候选返回 HTTP 409。默认 worker 路径、单写入者崩溃恢复和工作台同实例别名恢复通过。

[完整复核](report.md) · [执行记录](run.json) · [脱敏证据摘要](evidence/summary.json)

物理硬件和断电耐久测试为 NOT RUN。
