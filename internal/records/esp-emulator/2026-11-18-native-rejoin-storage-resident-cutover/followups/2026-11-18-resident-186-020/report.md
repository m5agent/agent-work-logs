# Device Service 1.86 与 Reviewer 0.20 常驻更新

本轮更新工作台、审核后端与 Firmware Reviewer。安装源码分别为 Device Service `7781a8f1a2af4e084dc6e90d1de5d6ac19d553a5` 与 Reviewer `8a6640f7ce7698116c71174c8dad35d71bb8dc86`。预检候选目录为 36 项，其中 33 项可创建会话。

首次应用前已发现新增工作导致备份历史和当前状态不一致，因此在暂停服务前中止。保留该次备份，按当前状态重新取基线并复核后再应用。最终两套 Device Service 接受租约，工作台 52 条与审核后端 89 条既有会话逐条保留。两套均无活动会话或租约。Reviewer 工作器就绪，104 条既有审核任务及历史与最新切换基线一致。接口和文档回读与安装字节一致，Reviewer 运行文件一致。原生运行时与浏览器静态产物沿用既有字节，静态清单 2,178 项。没有提交 Burner。 [常驻回读摘要](evidence/resident-live-readback.summary.json)

切换验收为常驻运行与状态回读。固定 POST/TCP、旧合约兼容以及 Chromium 三条徽标验证来自隔离实例和保存快照。 [隔离功能验证](../../../../../../records/esp-emulator/2026-11-18-native-littlefs-http-diagnostics/followups/2026-11-18-native-sta-streams-review/report.md)
