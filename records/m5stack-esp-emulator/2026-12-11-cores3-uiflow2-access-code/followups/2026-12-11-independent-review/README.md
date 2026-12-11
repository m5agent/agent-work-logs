# CoreS3 UIFlow2 v2.5.5 云启动独立复核

- 日期 `2026-12-11`
- 结果 `PASS`（原版配对码、默认授予、端口负控），`FAIL`（WebREPL 稳定性）
- 工作类型 `pr_review`
- 来源 [平台 PR #463](https://github.com/m5agent/m5stack-esp-emulator/pull/463)
- 评审 head `9ec97681ddcb882fafaffb984c13299163f59a7b`
- 合并 `0ab124466f72790279c77dfe6862bb9bc4d85b37`
- 环境 原生 Device Service，esp32sim `67156ebf`，virtual-device validation

CoreS3 原版会话的屏幕显示六位 Access Code。独立抓包观察到 MQTT 返回配对码，
以及 WebREPL 在明文 TCP 80 上升级后由对端方向先发 FIN。NanoC6 建立厂商
TCP 1883，两个 TCP 443 负控返回 `ECONNRESET`。原始配对码、MAC、帧与抓包
均在本地私有取证中保管。

- [复核报告](report.md)
- [执行记录](run.json)
- [脱敏证据](evidence/independent-review-summary.json)

账号绑定、已绑定 WebREPL、云端程序下发、Tab5 EZData、Tab5 独立复跑、浏览器
WASM、物理硬件和常驻发布为 `NOT RUN`。
