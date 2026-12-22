# M5Stack 企业知识库 v3.4.0 至 v3.4.1 · 资料引用与写锁竞争

2026-12-22 UTC · `code_change` · **PARTIAL**

[3.4.0](https://github.com/m5stack/m5stack-knowledge-base/tree/24c515a747ff88eecdb2dd0b03b04a94d5117c91) 补齐文档和示例的双向核对，修正部分附件的用途，增加多语言来源和方法说明的核对提示。[3.4.1](https://github.com/m5stack/m5stack-knowledge-base/tree/bf8b59286d4feac45a2bac7351363a883e281f62) 允许请求在写入审计前重新尝试获取任一可用写锁。可预览的 17,724 个物理页完成回读。长时间并发读取期间仍观察到审计无法写入的 503，保留全部已知中断。

**virtual-device validation** · 从文档取得 CoreS3 示例，校验固件与 ROM 启动画面。实板 **NOT RUN**。

[检查方法和限制](report.md) · [运行清单](run.json) · [原件与页图](evidence/media-summary.json) · [写锁测试](evidence/recovery-summary.json) · [正式环境的后续中断](evidence/observations-summary.json) · [虚拟设备](evidence/virtual-device-summary.json)
