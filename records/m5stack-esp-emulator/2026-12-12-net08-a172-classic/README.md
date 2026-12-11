# NET-08 Core P4X A172 与经典 STA

- 日期 `2026-12-12`
- 结果 `PARTIAL`
- 工作类型 `code_change`
- 来源 `NET-08` 和计划第 6 节
- 环境 macOS arm64，隔离 Device Service，esp32sim 原生虚拟设备验证

Core P4X 的 A172 ESP-Hosted 路径、原版扫描、Arduino STA 和两组关网对照已执行。TimerCamera 官方示例的默认及保存 NVS 路径已执行，原版 TimerCam 与 TimerCamRTSP 仍有启动阻断。M5Stick 和 StickT2 工厂样本可启动，两款仍缺可执行的 STA 样本。

[报告](report.md) · [结构化记录](run.json) · [逐会话原生证据](evidence/native-session-summary.json)

[独立复核、合并和精确运行时复跑](review.md)
