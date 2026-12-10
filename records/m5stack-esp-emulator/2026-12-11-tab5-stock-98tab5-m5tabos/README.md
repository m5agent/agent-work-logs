# Tab5 原版 98TAB5 与 M5TabOS 冷启动

- 日期 `2026-12-11`
- 工作类型 `report`
- 问题来源 `TAB5-01`
- 源码基线 `m5agent/m5stack-esp-emulator @ b389de28bfd143d421a01e081a4f787a4fd2322b`
- 环境为隔离的 macOS 原生 Device Service 与 Tab5 自动面板，virtual-device validation。

98TAB5 1.3.0 和 M5TabOS 0.9.2 的原版镜像均达到可辨认的客体画面。
M5TabOS 完成离线向导、主页、Settings 与主页往返。98TAB5 验证有卡及无卡路径。

[报告与复现](report.md) · [结构化记录](run.json) · [哈希与会话证据](evidence/session-summary.json)

Camera、BLE、ESP-NOW、其它面板档案、浏览器与真机见报告的 NOT RUN 范围。
