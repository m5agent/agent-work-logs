# Device Service 设备选择与 Unit 接线面板

- 日期 2026-12-12
- 结果 PARTIAL。目标的浏览器与虚拟设备路径通过，两套额外浏览器测试仍有基线失败。
- 工作类型 code_change
- 问题来源为设备选择步骤过多、切换系列后列表被裁切，以及 Unit 连接控件过于简略。
- 源码版本 106ca3527ff19de534ed9c52e1f173654c911a24。 [候选提交](https://github.com/m5agent/m5stack-esp-emulator/commit/106ca3527ff19de534ed9c52e1f173654c911a24)
- 环境为 macOS arm64、独立 Device Service 和 esp32sim CoreS3。

## 结论

系列筛选在原位置替换列表。触发原跳转的最后一个系列在桌面和手机均显示首张卡片，页面滚动位置保持为 0。CoreS3 已启动并由会话确认 Ultrasonic-I2C 挂载到 PORT.A。

## 关键证据

- 基线桌面滚动了 400 px，首张卡片仍低于列表底边。手机列表内部滚动了 3044 px，首张卡片同样被裁切。
- 同一候选会话记录了 ROM 串口标记、非均匀 320 × 240 帧和 Unit 接线，并在停止前获取证据 ZIP。
- [报告](report.md)、[运行配置](run.json)及[脱敏证据摘要](evidence/summary.json)。

## 未覆盖项

未执行真机、来宾 Unit 采样、全设备矩阵及浏览器 WASM 固件运行。原工作台无深色主题。

- [PR #478 复核后的修正](followups/2026-12-12-pr478-review-fixes/README.md)

- [PR #478 滚动与缩略图复测](followups/2026-12-12-pr478-scroll-thumbnails/README.md)

- [PR #478 变基后复测](followups/2026-12-12-pr478-rebased-on-pr479/README.md)

- [PR #478 变基后独立复核](followups/2026-12-12-pr478-final-independent-review/README.md)

- [手机首屏恢复与后备提示](followups/2026-12-12-pr478-mobile-run-notices/README.md)

- [Chain Captain UART 输入卡](followups/2026-12-12-pr478-chain-uart-card/README.md)
