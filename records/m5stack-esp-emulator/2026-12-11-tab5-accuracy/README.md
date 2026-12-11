# Tab5 SHA DMA、CSI 块长与 USB MSC 写保护

- 日期 `2026-12-11`
- 结果 `PASS`（virtual-device validation）
- 工作类型 `code_change`
- 环境 macOS ARM64、Rust stable 1.100.1、隔离 Device Service 与 `m5stack-tab5-auto`
- 来源 [Tab5 CSI 评审](../2026-12-11-tab5-csi-review/report.md) · [P4 SHA DMA 缺口](https://github.com/m5agent/m5stack-esp-emulator/blob/70b8f57492b1af437870ecf6470ad1a07c2c43a3/docs/runtime-model-gap-register.md#esp32-p4sha-dma-%E8%BE%93%E5%85%A5%E6%9C%AA%E6%8E%A5%E7%BA%BF) · [USB MSC 写入历史复验](https://github.com/m5agent/m5stack-esp-emulator/blob/70b8f57492b1af437870ecf6470ad1a07c2c43a3/docs/evidence/2026-12-11-tab5-usb-msc/summary.json)

Tab5 复跑历史硬件 SHA 镜像成功。CSI 两个图案的完整帧校验匹配，块长上限由总线单测确认。USB 来宾收到失败 CSW 和写保护 sense，接着读回原 LBA 4。

## 证据与复现

- [完整报告和复现命令](report.md)
- [独立评审修复和复跑](followups/2026-12-11-review-fixes/report.md)
- [结构化记录](run.json)
- [固件、运行时、来宾输出、控制器传输和停机摘要](evidence/summary.json)
