# Tab5 CSI 流控和 SHA 中断评审修复

- 日期 `2026-12-11`
- 结果 `PASS`（virtual-device validation）
- 工作类型 `code_change`
- 问题来源 [独立评审](../2026-12-11-independent-review/report.md)
- 源码版本 [esp32sim](https://github.com/m5agent/esp32sim/commit/f6f95e2b2aa101d990413dfcdab2a0d4a7a84024) · [平台](https://github.com/m5agent/m5stack-esp-emulator/commit/e628e73fd3ec4bebe41b2bba757b3ef792a5f359)
- 环境 macOS ARM64、ESP-IDF v5.5.5、独立 Device Service、Tab5 自动选屏档案

源流控首帧恢复到 921,600 字节，DMA-IRQ 夹具对五笔 SHA 传输各收到一次回调。
两项修复已绑定新运行时。MSC 写保护和原版 UIFlow2 默认路由通过定向回归。
两条 PR 交回复审。

- [报告和复现命令](report.md)
- [结构化记录](run.json)
- [来宾摘要、固件、运行时和清理证据](evidence/review-fix-summary.json)
- [Hello 交错对照](evidence/hello-summary.json)

实机、浏览器 WASM 来宾、CSI 链表模式、原版 M5TabOS Camera 预览和常驻部署为 `NOT RUN`。
