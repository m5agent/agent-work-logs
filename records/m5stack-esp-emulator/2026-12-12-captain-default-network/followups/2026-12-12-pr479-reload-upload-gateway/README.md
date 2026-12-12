# PR #479 恢复刷新前的原生会话并修复上传和网关回退

- 日期：`2026-12-12`
- 结果：`PASS`（virtual-device validation）
- 工作类型：`code_change`
- 问题来源：[独立复核](https://github.com/m5agent/agent-work-logs/blob/540b169fde88b2124e5f1978501099e12d8a7cfd/records/m5stack-esp-emulator/2026-12-12-captain-default-network/followups/2026-12-12-pr479-fallback-independent-recheck/report.md)
- 源码版本：[PR #479](https://github.com/m5agent/m5stack-esp-emulator/pull/479)，`4ef5b7658faa5330e3f2cb352601d229747fb82d` → `c26ddef7f44a2700e6e47806d8c54107ab9c08bf`
- 环境：独立 Device Service 和 Chromium，Chain Captain 原版 UIFlow2 v2.5.5

刷新后仍可恢复并清理原生创建请求。待确认时，工作台阻止 Auto 和显式浏览器启动。补齐到 16 MiB 的原版固件以 100 KiB/s 上传并成功导入。创建前的 HTML 502 会清除失效的服务能力并进入浏览器运行。健康 Auto 继续启动原生来宾，设备帧显示 Wi-Fi Connected 和 Service Online。

- [复现步骤、结果和验证命令](report.md)
- [测试环境和验证范围](run.json)
- [浏览器状态和原始证据哈希摘要](evidence/summary.json)

物理硬件、线上部署、UIFlow 账号绑定、云端代码执行和托管 Preview 的刷新恢复为 NOT RUN。
