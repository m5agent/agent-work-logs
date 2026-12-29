# 两个称重固件在平均滤波长度为 2 时除零

2026-12-29 · PARTIAL · code_change · virtual-device validation

| 项目 | 记录 |
| --- | --- |
| 来源 | m5stack/M5Unit-Miniscale-Internal-FW |
| 版本 | 683ce3ed15f67c41714eeb7c38083bbd75a94729 |
| 环境 | Linux aarch64、GCC、C++17、浮点除零检查 |
| 结果 | 两个原始实现均返回非有限值，十个对照得到有限值。 |

[报告及限制](report.md) · [执行清单](run.json) · [复测数据](evidence/cases.json)

修订由源代码版本追踪，没有单独固件包或补丁附件。本文不涉及生产部署。
