# PR #478 选择器滚动与缩略图

- 日期 2026-12-12
- 结果 PARTIAL。界面问题、本地契约和虚拟设备复测通过。可选的 Workbench 测试仍遇到已知的 AtomS3 Lite 文案断言。
- 工作类型 code_change
- 源码版本 6673beba5fdd83d7a53880c90b8387a2589e3896。 [PR #478](https://github.com/m5agent/m5stack-esp-emulator/pull/478)
- 环境为隔离 Device Service、macOS ARM64、Chromium 和 esp32sim。

## 结论

390 × 844 下，五个最近设备触发的「其他」系列切换原本把页面下移 4 px。修复后页面保持在原处，列表回到顶部。1440 × 900 保持 8 张完整卡片，缩略图框为 56 × 56 px。

[报告](report.md) · [运行记录](run.json) · [证据摘要](evidence/summary.json)

## 未覆盖项

真机、来宾 Unit 测距、浏览器 WASM 固件路径和全设备矩阵。
