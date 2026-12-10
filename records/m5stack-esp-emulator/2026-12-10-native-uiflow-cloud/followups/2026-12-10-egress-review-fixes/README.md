# UIFlow2 原生云出站复审修复

- 日期为 2026-12-10（UTC+08:00）。
- 结果为 `PASS`，覆盖复审要求的镜像准入与 DNS 故障边界。
- 工作类型为 `code_change`。
- 来源为 [平台 #449](https://github.com/m5agent/m5stack-esp-emulator/pull/449)、[运行时 #55](https://github.com/m5agent/esp32sim/pull/55)及[独立复审记录](https://github.com/m5agent/agent-work-logs/blob/1c6a4d2500c357b908932eace990f86a63db078a/records/m5stack-esp-emulator/2026-12-10-native-uiflow-cloud/followups/2026-12-10-independent-pr55-pr449/README.md)。
- 源码为平台 `f869f3db65a87b6c4c00ac0462a6c7beb01b9ce0`、运行时 `d740b492428d3ed0ba857c3232864067410bb48f`。
- 环境为 macOS arm64、隔离 Device Service、CoreS3 与 NanoC6 官方 UIFlow2 v2.5.5 虚拟设备。

默认云出站按设备核对官方完整镜像或服务组装基底的 SHA-256。两款官方镜像在同会话内收到
MQTT CONNACK `20020005`。完整镜像改动后的 CoreS3 保留本地 Wi-Fi，返回
`unrecognized_image`。本地 TLS 解析器持续发送未完成的响应时，服务以五秒期限终止解析，
来宾得到 DNS 错误和空授权。追加使用已验证的串口启动脚本从组装入口复跑，来宾输出 MQTT 回复 `20020005`。

- [验证过程、命令及限制](report.md)
- [结构化运行记录](run.json)
- [脱敏串口、固件与运行时及证据 ZIP 哈希](evidence/virtual-device-summary.json)

完整认证、配对、云端触发执行、交互 WebREPL、其他机型、真机与常驻部署为 `NOT RUN`。
