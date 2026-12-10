# CoreS3 UIFlow2 云端 DoH 回退

- 日期 `2026-12-11`
- 结果 `PASS`（virtual-device validation）
- 工作类型 `code_change`
- 来源 [原生 UIFlow2 云端出站白名单](https://github.com/m5agent/m5stack-esp-emulator/pull/449)
- 源码 [m5stack-esp-emulator @ f3c379f6](https://github.com/m5agent/m5stack-esp-emulator/commit/f3c379f6768c516a7642663e7c08d98f97615d8f)
- 环境 macOS arm64、独立原生 Device Service、CoreS3 官方 UIFlow2 v2.5.5

首项 DoH 卡在 TLS 握手时，后备解析器提供可用答案。CoreS3 来宾继续使用默认 Wi-Fi，并收到 MQTT CONNACK。两个解析器都超时时，来宾已关联 Wi-Fi，云端名称解析失败，出站授权为空。

- [完整报告与复现步骤](report.md)
- [固件、运行时、帧及证据 ZIP 摘要](evidence/virtual-device-summary.json)
- [结构化记录](run.json)
- [来宾探针](code/mqtt_probe.py)

物理设备和账号配对为 `NOT RUN`。
