# PR #478 设备选择和 Unit 接线独立复核

- 日期 2026-12-12
- 结果 PARTIAL，修复后合并
- 工作类型 review
- 独立复核设备选择、手机端操作和 Unit 连接状态
- 源码版本 `106ca3527ff19de534ed9c52e1f173654c911a24`。 [PR #478](https://github.com/m5agent/m5stack-esp-emulator/pull/478)
- 环境为 macOS arm64、独立 Device Service、headless Chromium 和 esp32sim CoreS3

Core 和其他系列均原位显示首张设备卡。桌面版初始只有四枚完整分组按钮，在 Core 筛选后需按 18 次 Tab 才到首条结果。手机选择设备后继续显示完整选择器，设备模型下移。CoreS3 会话挂载、拆除及停止均有后端证据，运行面板仍显示空白的距离控件，并将同一个 Unit 同时呈现在草稿和当前会话中。

[复核报告](report.md) · [执行配置](run.json) · [证据摘要](evidence/summary.json)

未运行实体硬件、固件内 Unit 采样、浏览器 WASM 来宾及 Wi-Fi 关联验证。
