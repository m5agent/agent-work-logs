# 本地固件审核运行时切换

- 日期 `2026-11-09`
- 状态 `PASS`，独立审核后端已切换并在清理后恢复常态
- 工作类型 `service_debug`
- 环境为固件审核服务和独立 Device Service 的本地运行链路
- 模拟器修复候选 `340d80cf2e54bbe867f5dbade422ac0907251607`

本记录用于区分服务是否完成切换和固件实际是否读卡、播放。后者使用独立的脱敏功能验证证据。

- [报告](report.md)
- [结构化状态](run.json)
- [部署摘要](evidence/deployment-summary.redacted.json)
