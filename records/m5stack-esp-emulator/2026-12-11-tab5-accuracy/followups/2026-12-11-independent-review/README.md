# Tab5 SHA DMA、CSI、USB MSC 独立复审

- 日期 `2026-12-11`
- 结果 `FAIL`，两条 PR 阻断合并
- 工作类型 `pr_review`
- 问题来源 [esp32sim #65](https://github.com/m5agent/esp32sim/pull/65) · [平台 #464](https://github.com/m5agent/m5stack-esp-emulator/pull/464)
- 源码版本 `esp32sim 28264c1f98085e7e101e6a05d41ce04174e2c02a`，平台 PR `0f9a0a4f4d8bebfe37231ae0117321a4e0bc703c`
- 环境为 macOS ARM64 上独立 Device Service 的 Tab5 虚拟设备

## 结论

CSI 源外设流控路径把编程块长误用为帧传输上限。因此维持两条 PR 开放，后续应按流控模式修正并重新验收。

## 文件

- [完整报告](report.md)
- [结构化运行记录](run.json)
- [独立复跑摘要](evidence/replay-summary.json)
- [CSI 与 SHA 探针补丁](patches/probe-csi-sha.patch) · [MSC MODE SENSE 探针补丁](patches/probe-msc-mode-sense.patch)

## 未覆盖项

物理 Tab5、浏览器 WASM 来宾、CSI 链表模式、M5TabOS Camera 首帧与部署均为 `NOT RUN`。
