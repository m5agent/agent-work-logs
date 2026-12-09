# Tab5 原版 UIFlow2 的 DSI RX FIFO

- 日期 `2026-12-09`
- 结果 `PASS`，virtual-device validation
- 工作类型 `code_change`
- 问题 [Tab5 #188](https://github.com/m5agent/m5stack-esp-emulator/issues/188)
- 源码 [esp32sim](https://github.com/m5agent/esp32sim/commit/9be2851c700679105026f2bae35e87ce482ed449) · [Device Service](https://github.com/m5agent/m5stack-esp-emulator/commit/1430acafa5f24ca3b46c70ec40b4f1a3a3bdf9a7)
- 环境 macOS arm64，原生 esp32sim Device Service，Tab5 rev0 ROM 和 ESP-Hosted C6 sidecar

两份原版固件各完成四组冷启动。每组取得对应版本的 720 × 1280
离线主页。断触摸夹具让来宾经 DSI RX FIFO 读出 `98 81 0c`。
GT911 对照的 ADC 点按取得两个来宾触摸回执及应用画面。

- [执行和复现](report.md)
- [结构化记录](run.json)
- [原版会话、寄存器和帧摘要](evidence/summary.json)
- [构建、回归和校验摘要](evidence/checks-summary.json)

真机、Tab5 原版浏览器运行、云端配对及 D-PHY 电气行为为 `NOT RUN`。

## 平台回归复验

[完整平台门禁记录](followups/2026-12-09-platform-gates/README.md)。

## 独立评审

[修复复测、原版冷启动和合并记录](followups/2026-12-09-independent-review/README.md)。
