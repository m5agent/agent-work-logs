# ESP Emulator 18 项开放 Issue 分诊

- 日期为 2026-11-30
- 结果为 PARTIAL
- 工作类型为 Issue 复验和分类
- 问题来源为 [开放 Issue](https://github.com/m5agent/m5stack-esp-emulator/issues?q=is%3Aissue+is%3Aopen)
- 源码版本为 `07171370aeaf49c2e96bf12b666a7a626830cf13`，esp32sim 为 `c725503807a458cb817bfe980c787e9f6b15fa3d`
- 环境为独立 macOS ARM64 Device Service 与 Chromium WASM 静态导出

## 结论

`FIXED-BY-ESP32SIM` 2 项；`PARTIAL` 12 项；`STILL-FAILS` 4 项。完整验收边界在各行记录中。

## 文件

- [逐项分诊与复现](report.md)
- [结构化记录](run.json)
- [关闭评论草稿](closing-comments.md)
- [有界验证证据](evidence/)

## 未覆盖项

物理设备、正式 Pages 发布及未满足或未执行的应用验收见逐项报告。没有代码补丁。
