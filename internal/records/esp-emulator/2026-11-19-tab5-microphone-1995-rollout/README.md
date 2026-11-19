# Device Service 1.99.5 双角色常驻切换

- 日期：2026-11-19
- 结果：LIVE_VERIFIED（API、配置与历史读回）
- 工作类型：infra_baseline / service deployment
- 来源：[原版双麦功能证据](https://github.com/m5agent/agent-work-logs/commit/d2c64d7d2ad03e684aef3c7b6a7140d391f764f0)
- 环境：macOS 本地工作台、审核 Device Service、Reviewer 0.31.1、专用 Linux Worker

两处 Device Service 提供 1.99.5 OpenAPI、新版文档和已准入原版的 I²S1
麦克风能力。两次常驻读回一致，Reviewer 与两个 Linux 档案均就绪。
实际录制回放见发布前独立原版取证。

- [过程与范围](report.md)
- [结构化记录](run.json)
- [常驻读回摘要](evidence/rollout-summary.json)
