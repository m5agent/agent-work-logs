# ESP Emulator 原生 UIFlow2 云端出站白名单

- 日期 `2026-12-10`
- 结果 `PASS`（virtual-device validation，端点传输与出站隔离）
- 工作类型 `code_change`
- 来源 [默认 Wi-Fi PR #447](https://github.com/m5agent/m5stack-esp-emulator/pull/447)
- 环境 macOS arm64，独立 Native Device Service，CoreS3 与 NanoC6 的真实 UIFlow2 v2.5.5 来宾

两款来宾的默认会话解析到真实的 UIFlow2 broker，TCP 1883 连接后收到匿名
MQTT CONNACK。CoreS3 的镜像另外获准连接 TCP 80。其他公网地址、非列出
端口、宿主及元数据地址均被拒绝。CoreS3 的关闭负控返回 `DISABLED`。

- [平台 PR #449](https://github.com/m5agent/m5stack-esp-emulator/pull/449) · [运行时 PR #55](https://github.com/m5agent/esp32sim/pull/55)
- [执行过程、限制及测试命令](report.md)
- [结构化执行记录](run.json)
- [镜像准入与 DNS 复审修复](followups/2026-12-10-egress-review-fixes/README.md)
- [第二次独立复审](followups/2026-12-10-second-independent-review/README.md)
- [脱敏串口与固件、ROM、运行时、证据包哈希](evidence/summary.json)

完整云端配对、云端触发执行、WebREPL 交互、其他机型、线上部署及物理硬件为
`NOT RUN`。会话均先取证后停止并保留历史。
