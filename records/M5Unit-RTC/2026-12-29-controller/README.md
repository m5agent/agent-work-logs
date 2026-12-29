# Unit RTC 自定义引脚的 I2C 模式

2026-12-29 · PARTIAL · code_change · virtual-device validation

| 项目 | 记录 |
| --- | --- |
| 来源 | m5stack/M5Unit-RTC |
| 版本 | 53a06b497753622a33cb2520040ca9387f4b13d3 |
| 环境 | QEMU StickC Plus、Linux aarch64、TwoWire 双重载记录桩 |
| 结果 | 四种自定义设置从无法往返变为全部一致。 |

[报告及限制](report.md) · [执行清单](run.json) · [复测数据](evidence/rtc.json)

修订由源代码版本追踪，没有单独固件包或补丁附件。本文不涉及生产部署。
