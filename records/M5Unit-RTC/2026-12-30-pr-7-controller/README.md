# Unit RTC 自定义引脚 I2C 控制器模式（PR #7 复核）

2026-12-30 · PARTIAL · review · virtual-device validation（沿用 #6 同一源码变更）+ host-level test

| 项目 | 记录 |
| --- | --- |
| 来源 | m5stack/M5Unit-RTC#7 |
| 版本 | 05b1ef8f16f9855274f34e3e0df43ee703eec348（base develop 45ed91fceb8357e6c2ac5487397f95448ac45f4f） |
| 环境 | 主机 A/B harness（TwoWire 双重载记录桩，Arduino-ESP32 2.0.17/3.3.5 声明） |
| 结果 | PR diff 与 #6 已验证修复一致；主机 A/B 通过，实机未测。 |

[报告及限制](report.md) · [执行清单](run.json) · [主机 A/B 输出](evidence/host-ab.txt) · [补丁](patches/0001-controller.patch)

前置完整虚拟设备记录：`records/M5Unit-RTC/2026-12-29-controller/`（QEMU StickC Plus，同一源码变更）。
