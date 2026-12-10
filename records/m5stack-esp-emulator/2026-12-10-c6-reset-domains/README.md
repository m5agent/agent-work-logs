# ESP32-C6 Wi-Fi 与断电复位

Virtual-device validation。NanoC6 在同一官方 UIFlow2 v2.5.5 会话的第一次软复位后重新关联、
获得 DHCP 租约，并收到真实 UIFlow2 broker 的匿名 CONNACK。Nesso N1 的同一 API-01 镜像
在基线断电复位后得到 `count=14`，候选得到 `count=0`。它与 CoreS3 各通过 14 次热复位。

- [复现、实现与验收边界](report.md)
- [固件、运行时、协议计数及证据 ZIP 摘要](evidence/reset-summary.json)
- [机器可读工作记录](run.json)
