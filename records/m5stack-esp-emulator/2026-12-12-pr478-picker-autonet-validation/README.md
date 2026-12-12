# PR #478 工作台布局与合并候选独立复测

- 日期为 2026-12-12。独立复测和合并均为 PASS。
- 工作类型为 PR 复核。来源为 [PR #478](https://github.com/m5agent/m5stack-esp-emulator/pull/478)。
- 复测头为 `3d58f9e4303981fe64182018ee78941673dde017`，合并提交为 `2869666779256a5c47a9de4ba8f63fdd69891764`。
- 环境为 macOS ARM64、Chromium 156 和隔离 Device Service。类型为 virtual-device validation。

## 结论

移动端恢复及回退提示、设备选择、Chain Captain UART 编辑器和 CoreS3 Unit 单次挂载均通过。精确匹配复测头合并，合并树与复测树相同。合并候选通过 Chain Captain 自动联网、NanoC6 R1 ping 和 CoreS3 启动。

## 关键证据

- 恢复与回退提示在 390×844 点击启动后均位于 y=8–54。实际强制终止候选服务后出现 240×240 WASM 帧，停止后 Worker 从 1 降到 0。
- 390×844 无提示时 CoreS3 画布 y=405.48。1440×900 显示全部 18 个系列与“全部系列”，完整卡片 8 张。
- CoreS3 的 PORT.A 只出现一次“会话已挂载”。候选核对到了同会话的 Unit 和端口记录。

[复测报告](report.md) · [运行记录](run.json) · [脱敏证据](evidence/virtual-device.summary.json)

## 未覆盖项

实体硬件、物理射频、超声距离测量及全量固件矩阵均为 NOT RUN。本次无可应用的补丁。
