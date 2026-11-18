# Device Service 1.85 与 Reviewer 0.19 常驻更新

本轮切换工作台、审核后端和 Firmware Reviewer。Device Service 源码为 `baf174cec565f160d146fbad39c857686319917b`，Reviewer 源码为 `936be8b65ccf0598e80bf783c5a76cc06b2ddcb3`。应用前核对并冻结运行身份、配置与历史，用既有状态目录启动固定版本。

两套 Device Service 回读合约 `1.85.0`、文档及设备目录，核对两套合约均已提供 SD read-stats 路由。对照本次实际切换前历史逐项一致。工作台保留 52 条，审核后端保留 86 条，两个 worker 均重新接受租约，活动会话和租约为零。Reviewer `0.19.0` 运行文件回读一致，工作器就绪，101 条任务及历史保留。浏览器静态清单与此前一致，2,178 项。未更新 Pages，未提交 Burner。 [常驻回读摘要](evidence/resident-live-readback.summary.json)

同实现的原版查词、SD 响应与 PCM 证据来自独立虚拟会话。 [隔离原版验证](../../../../../../records/esp-emulator/2026-11-18-unit-pcm-sd-write-boot-timeline/followups/2026-11-18-cardputer-spi-sd-read-observation/report.md)
