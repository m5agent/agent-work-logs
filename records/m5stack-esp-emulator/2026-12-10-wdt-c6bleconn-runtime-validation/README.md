# 合并版本原生 WDT、NanoC6 BLE 与 CoreS3 浏览器复测

2026-12-10，virtual-device validation，PASS。NanoC6 通过 Device Service 连接、读取 GATT、断开并重新广播。Core2 的 MWDT1 只重启 APP 核，CoreS3 的 14 次 warm reboot 全部符合复位原因。隔离页面上的 CoreS3 来宾完成渲染和 Worker 清理。

- [完整报告](report.md)
- [结构化记录](run.json)
- [脱敏验证摘要](evidence/runtime-validation-summary.json)

真机、RF、BLE 加密和公开 Pages 发布为 NOT RUN。
