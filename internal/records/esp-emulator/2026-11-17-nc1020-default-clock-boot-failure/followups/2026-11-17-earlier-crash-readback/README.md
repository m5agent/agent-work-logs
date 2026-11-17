# NC1020 留存会话的早期 panic 回读

- 日期 `2026-11-17`
- 结果 `PASS`（留存诊断 API、证据 ZIP 与审核展示）
- 类型 `code_change`
- 来源 既有 NC1020 两组隔离原版冷导入
- 版本 模拟器 `8f6ae71e`、审核服务 `ff8609e`
- 环境 从已停止的原版虚拟设备会话回读，另以 Chrome 检查审核详情

原版默认时钟组串口累计 42,789,676 字节。最新窗口无 panic 时，回执的独立前缀字段找回早期 CPU0 watchdog。其 SHA 与保存的原始串口前缀一致。固定时钟组仅有任务 watchdog 告警，未产生早期 panic。未启动新来宾。

- [实现与边界](report.md)
- [结构化记录](run.json)
- [同会话回执摘要](evidence/retained-console-summary.json)

本轮解决的是历史证据保留，冷导入、首扇区变化和固件根因仍需调查。未切换常驻服务，未提交 Burner。
