# PaperDIY / PaperS3 的 EPDiy RGB 显示修复

- 日期 `2026-12-07`
- 结果 `PASS`（virtual-device validation，原版出帧与 i80 显示回归）
- 工作类型 `code_change`
- 问题 [#432](https://github.com/m5agent/m5stack-esp-emulator/issues/432) 与 [#426](https://github.com/m5agent/m5stack-esp-emulator/issues/426)
- 源码 [esp32sim](https://github.com/m5agent/esp32sim/commit/99c04c05bb95b81b8b7dbfb73f9dbd5ccb097a30) 与 [Device Service 固定版本](https://github.com/m5agent/m5stack-esp-emulator/commit/3334be82b4d23947a8b74c09259879572e8fc9fa)
- 环境 Apple Silicon 上的独立 Device Service，ESP32-S3 原生运行时和固定 mask ROM。

## 结论

EDC Book 3.2.1 的同一原版 BIN 在 PaperDIY 显示「最近阅读 / 快速入门指南」，
在 PaperS3 显示「A EDC Book v3.2.1 / 继续阅读」。PaperS3 的 UIFlow2 2.5.5
经过既有 i80 路径显示 CODE INFORMATION。三个会话导出了证据并停止，
活动租约均返回 0，可变 Flash 释放。

## 关键证据

- PaperDIY EDC Book 从 0 次扫描和纯白帧恢复到 70 次扫描、37,800 行锁存与 4,736 个非白像素。
- PaperS3 EDC Book 完成 76 次扫描、41,040 行锁存，画面有 16,297 个非白像素。
- PaperS3 UIFlow2 完成 297 次扫描、160,919 行锁存。
- 三次修复后采样的 540×960 PNG 与各自证据 ZIP 内的 PNG 字节相同。

## 文件

- [报告](report.md)记录寄存器、修复、重放路线和边界。
- [运行记录](run.json)记录固定版本、验证项和结果。
- [会话摘要](evidence/session-summary.json)包括哈希、控制器计数、故障计数和停止状态。
- [固定版本复验](evidence/review-head-summary.json)记录包含 C6 BLE AES 修复的最终运行时和主机检查。
  [esp32sim 复验提交](https://github.com/m5agent/esp32sim/commit/03364af61329031e887eb508b89b079eae317c6b)，[主机复验提交](https://github.com/m5agent/m5stack-esp-emulator/commit/c8f6ec3cc9c43f90db596a7bd93bb217d2522e36)。

## 未覆盖项

物理板卡与电气波形、面板光学、网络和应用后续功能为 `NOT RUN`。
