# ADV 配置尝试、回滚与 Core2 恢复

- 结果：Core2 原配置恢复 `PASS`；ADV 常驻应用、网络和 PCM 为 `NOT RUN`。
- 保留：传输审计计数预检拒绝、首次配置名称错误与回滚、修正后就绪及最终撤回的完整时间线。
- 实测：恢复原配置字节，仍为同代 worker 和卷，七个 Core2 证据载荷及历史行摘要保留；没有 ADV 请求或子任务。
- 文件：[报告](report.md)、[执行](run.json)、[证据](evidence/adv-profile-operations.summary.json)。
- 发布层：仅内部操作记录，不更新公开功能记录。
