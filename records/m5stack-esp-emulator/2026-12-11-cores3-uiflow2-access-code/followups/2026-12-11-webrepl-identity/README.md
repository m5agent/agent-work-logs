# CoreS3 UIFlow2 v2.5.5 WebREPL 身份诊断

- 日期 `2026-12-11`
- 结果 `PASS`（脱敏协议回放与归因），`FAIL`（未绑定 WebREPL 持续连接）
- 工作类型 原版固件虚拟设备证据回放与源码核查
- 来源 [平台 PR #463](https://github.com/m5agent/m5stack-esp-emulator/pull/463) 的[独立复核](../2026-12-11-independent-review/README.md)
- 环境 CoreS3 官方 UIFlow2 2.5.5，原生 esp32sim `67156ebf`，Device Service egress allowlist

八次 HTTP 101 后均收到云端身份错误，随后对端先发 TCP FIN。首次 MAC 未登记，MQTT 返回六位配对码后七次均为 MAC 尚未绑定 deviceId。未绑定身份的断开符合云端行为。本轮未启动新来宾，无代码变更或 PR。

- [报告](report.md)
- [结构化执行记录](run.json)
- [逐连接脱敏摘要](evidence/pcap-summary.json)
- [回放脚本](code/pcap-audit.py)
