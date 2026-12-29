# RoverC 双路脉宽写入

2026-12-29 · PARTIAL · code_change · virtual-device validation

| 项目 | 记录 |
| --- | --- |
| 来源 | m5stack/M5-RoverC |
| 版本 | aaa6e03bfecffd76e2ffec95da63bc9307e965c8 |
| 环境 | QEMU StickC Plus、Linux aarch64、记录型 TwoWire |
| 结果 | 原驱动 0/4002，修订后 4002/4002，越界写入 254 次降到零。 |

[报告及限制](report.md) · [执行清单](run.json) · [复测数据](evidence/driver.json)

修订由源代码版本追踪，没有单独固件包或补丁附件。本文不涉及生产部署。
