# PR #478 独立复核后的修正

- 日期 2026-12-12
- 结果 PARTIAL。独立复核的目标路径已通过，第二组历史浏览器断言仍有已知失败。
- 工作类型 code_change
- 源码版本 [1bf25fb17ce97ecdf4cdb45e3383b880a66a5a35](https://github.com/m5agent/m5stack-esp-emulator/commit/1bf25fb17ce97ecdf4cdb45e3383b880a66a5a35)
- 环境为隔离 Device Service、macOS ARM64、Chromium 及 esp32sim CoreS3。

## 结论

1440 × 900 下 19 个分组选项均完整显示，双列共 8 张卡在首屏完整可见。390 × 844 下选择 Core2 后，设备画布起点为页面 y=405.5 px，焦点回到更换设备入口。运行时折叠接线编辑器，通过后端会话确认 Unit 挂载。

## 证据

[报告](report.md) · [运行记录](run.json) · [脱敏证据摘要](evidence/summary.json)

## 未覆盖项

真机、来宾测距、浏览器 WASM 固件、完整设备矩阵、Wi-Fi 实际关联。
