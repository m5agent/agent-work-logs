# Tab5 PPA 填充输出格式修复

- 日期 `2026-12-11`
- 结果 `PASS`（virtual-device validation）
- 工作类型 `code_change`
- 来源 [Tab5 原版冷启动评审](https://github.com/m5agent/m5stack-esp-emulator/pull/455)
- 源码 [esp32sim 候选 ad47a529](https://github.com/m5agent/esp32sim/commit/ad47a529a011cce62d1e31eb6a9394e5786db19c)，平台基线 `f8419d1c2e0ee3df6df8d4ee6d514321b43c9692`
- 环境 macOS ARM64、Rust stable 1.100.1、隔离 Device Service 与 `m5stack-tab5-auto`

## 结论

同一原版 M5TabOS 0.9.2 的基线 PPA 自检写回 `0x0c18` 并回退 CPU 清屏。候选写回
`0x0863`，通过自检，进离线主页并完成设置往返。UIFlow2 v2.5.5 原版启动菜单的
720×1280 像素完全一致。P4 ECO5 夹具覆盖 ESP-IDF 的驱动填充路径。

## 证据

- [报告和复现步骤](report.md)
- [结构化工作记录](run.json)
- [同会话摘要](evidence/summary.json)
- [ESP-IDF 探针源码](code/main/ppa_fill_probe.c)

物理 Tab5、原版 Tab5 浏览器 WASM 和完整外设矩阵为 `NOT RUN`。
