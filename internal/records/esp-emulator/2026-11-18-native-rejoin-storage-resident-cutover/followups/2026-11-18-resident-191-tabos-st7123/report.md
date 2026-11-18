# M5TabOS 精确板型覆盖的常驻回读

本轮向两个角色增加一条原版归一化 SHA-256 的 Tab5 准入，单独将其映射到 ST7123。先前三个固件、其已有覆盖及默认 GT911 保留。固定原生运行时和部件进行回读，两套设备服务保持原有 SDMMC slot 0 和 Cardputer SPI SD 能力。配置生效前，同源码及同准入规则已在隔离设备服务通过真实原版出帧与触摸验证。[最终源码](https://github.com/m5agent/m5stack-esp-emulator/tree/c7e25be5410d3a9968107bc7a0cab5acb9d708bc) · [脱敏回执](evidence/final-live-readback.redacted.json)

| 常驻回读 | 结果 |
| --- | --- |
| 工作台 Device Service 1.91.0 | 55 条既有会话一致，文档逐字节一致，可接受租约，活动会话与租约均为零。 |
| 审核设备 Device Service 1.91.0 | 91 条既有会话一致，文档逐字节一致，可接受租约，活动会话与租约均为零。 |
| Firmware Reviewer 0.22.0 | 113 条既有任务一致，文件回读相同，worker 就绪，关联设备角色匹配。 |

设备 OpenAPI SHA-256 为 `56292f3394f0948fce598686ae0831df6da2ae29a764af07da8926458b7dfc48`。审核 OpenAPI SHA-256 为 `29fd294e77134869adf50806b54ca79c0f2d5ad6e2b8aa4f62c7d787a2c8617f`。脱敏回执使用服务角色代替监听编号，并保留原始回执字节数和 SHA-256。

常驻回读确认切换、准入映射及历史完整性。原版触摸证据来自隔离环境。这次常驻操作未发起新来宾、实体测试或 Burner 提交。
