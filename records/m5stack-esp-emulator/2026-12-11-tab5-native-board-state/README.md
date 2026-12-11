# Tab5 原生动态 I²C 与组件目录

- 日期 `2026-12-11`
- 结果 三份 Arduino 夹具 PASS（virtual-device validation），整板外设覆盖 PARTIAL
- 工作类型 `code_change`
- 来源 [TAB5-01](https://github.com/m5agent/m5stack-esp-emulator/blob/70b8f57492b1af437870ecf6470ad1a07c2c43a3/docs/project-backlog.md#p0tab5-01)
- 源码 平台基线 `70b8f57492b1af437870ecf6470ad1a07c2c43a3`，esp32sim `67156ebf7c54f71d004cda109c0f76cfa68565bd`
- 环境 macOS arm64，隔离 Device Service，Tab5 自动面板档案 `m5stack-tab5-auto`

同会话验证 INA226 电压和电流、RX8130 时间走时、BMI270 六轴采样、
两颗 PI4IOE 独立输出回读及数字 CHG_STAT 热切换。目录同步既有原生音频、同卡
SPI/SDMMC、USB HID/只读 MSC 和 SC2356 CSI 旁路证据。Hosted Bluetooth、
原生 RS-485 和 IP2326 模拟路径仍不完整，原版 Camera 的 ISP 路径仍开放。

- [报告](report.md)
- [结构化记录](run.json)
- [会话与总线摘要](evidence/summary.json)

真机、浏览器来宾、电气和模拟精度、完整矩阵、外设 IRQ 与 RTC 唤醒为 NOT RUN。

[PR #465 独立复跑与合并记录](followups/2026-12-11-pr-465-review/README.md)。
