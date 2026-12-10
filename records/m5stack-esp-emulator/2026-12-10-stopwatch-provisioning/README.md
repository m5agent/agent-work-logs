# StopWatch 原版首次配网与保存重启

- 日期 2026-12-10
- 工作类型 code_change
- 结果 PASS（virtual-device validation）
- 对象 m5agent/m5stack-esp-emulator，原版 StopWatch Demo Plus V0.6-OPT
- 环境 macOS arm64，独立 Device Service 与固定 esp32sim S3 运行时

平台接入原版 StopWatch 门户 profile 后，空 NVS 冷启动配网串行 10/10 通过。每轮完成真实按键和触摸导航、四段门户 HTTP、退出后的 DORA 与 STA ARP，串口与面板都观察到连接。保存重启、UIFlow2 默认模式和三个同板对照亦通过。

- [技术报告](report.md)
- [结构化验证记录](run.json)
- [逐轮脱敏摘要](evidence/provisioning-summary.json)

历史 QEMU 组合候选的两次 PARTIAL 保留。独立 managed Reviewer 编排、退役 QEMU 复跑、外网、WPA2、浏览器 guest、实体和物理 RF 均为 NOT RUN。

- [独立复审与保存重启阻断](followups/2026-12-10-independent-review/README.md)
