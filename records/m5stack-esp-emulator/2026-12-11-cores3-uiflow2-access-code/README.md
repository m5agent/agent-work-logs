# CoreS3 UIFlow2 v2.5.5 Access Code

- 日期 `2026-12-11`
- 结果 `PASS`（原版启动显示配对码），`FAIL`（WebREPL 稳定性）
- 工作类型 `code_change`，回归测试与文档
- 问题来源 [Device Service 网络与云启动行为](https://github.com/m5agent/m5stack-esp-emulator/blob/70b8f57492b1af437870ecf6470ad1a07c2c43a3/docs/device-service-api.md#official-uiflow2-cloud-startup)
- 平台 `70b8f57492b1af437870ecf6470ad1a07c2c43a3`
- 环境 隔离原生 Device Service，esp32sim `67156ebf7c54f71d004cda109c0f76cfa68565bd`，virtual-device validation

原版 CoreS3 v2.5.5 通过 MQTT 显示六位 Access Code。校验中的公网 TCP socket
使用 1883 和 80。串口仍有 WebREPL TCP FIN。发布内容补充端口边界和回归测试。

- [报告](report.md)
- [结构化执行记录](run.json)
- [脱敏证据](evidence/session-summary.json)
- [PR #463 独立复核](followups/2026-12-11-independent-review/README.md)
- [WebREPL 身份诊断](followups/2026-12-11-webrepl-identity/README.md)

账号绑定、云端程序执行、已绑定 WebREPL、浏览器来宾和物理硬件为 `NOT RUN`。
