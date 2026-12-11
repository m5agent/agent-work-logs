# Tab5 ISP 与 M5TabOS Camera

- 日期 `2026-12-11`
- 结果 `PASS`（virtual-device validation）
- 工作类型 `code_change`
- 来源 [TAB5-01-ISP](https://github.com/m5agent/m5stack-esp-emulator/blob/daba1b3d1943734fb2a05c1dbfa50601916bd538/docs/project-backlog.md)
- 源码平台 `a8f09fa8c7ed56590eadb6d33ee31f99404bf2ea`，运行时 `3f84855b0156b0f8b12d542885b71952d1b313fd`
- 环境 macOS arm64，隔离 Device Service，原生 esp32sim，ESP32-P4 Tab5 auto，ESP-IDF v5.5.5

## 结论

M5TabOS 0.9.2 原版 Camera 在两个独立会话中启用 SC2356 流并显示对应的
注入图案。esp_video 2.0.1 夹具对每张图案核对三帧 RGB565 的 CRC32 和
SHA-256，并从 V4L2 读回匹配参考值的 AE、AWB、AF 和直方图。

## 关键证据

- 旧运行时最后进入 `esp_isp_gamma_configure`，35 秒内无返回、无复位。
- 原版 Camera 收到面板输入后，来宾通过 SCCB 写 `0x0100=1`。每个会话完成 143 次 CSI DMA。
- 来宾串口报告 `camera no ar (1600x1200, rotacao 3)`，两张预览图的裁剪哈希与四象限亮度存入证据摘要。
- 构建 SHA、运行时及 ROM SHA、回归结果和会话释放回执见报告及构建配方。

## 文件

- [完整报告](report.md)
- [执行记录](run.json)
- [证据摘要](evidence/summary.json)
- [独立复核](followups/2026-12-11-independent-isp-review/README.md)，Camera 预览通过，ISP 统计保真门禁未通过。
- [ISP 统计复审修订与回归](followups/2026-12-11-isp-statistics-review-fix/README.md)。
- [第二轮独立复核](followups/2026-12-11-second-independent-isp-review/README.md)，八个虚拟设备会话和完整门禁。
- [可重建夹具](https://github.com/m5agent/m5stack-esp-emulator/tree/a8f09fa8c7ed56590eadb6d33ee31f99404bf2ea/tests/firmware/tab5_isp)
- [运行时改动](https://github.com/m5agent/esp32sim/commit/3f84855b0156b0f8b12d542885b71952d1b313fd)以提交提供，未制作独立 patch 文件。

## 未覆盖项

实体相机、WASM 来宾、长时间采集与 JPEG 照片保存均为 `NOT RUN`。
验收范围为 Tab5 的原生虚拟 Camera 预览和列明的回归用例。
