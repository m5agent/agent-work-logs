# PR #479 默认联网独立复核

- 日期 2026-12-12
- 裁决 修复后合并
- 工作类型 review
- 复核 head `4190028f7bf62f55cfef6af1c96c7dca88b7e82e`。 [PR #479](https://github.com/m5agent/m5stack-esp-emulator/pull/479)
- 环境 macOS arm64、独立 Device Service、浏览器 esp32sim-WASM 与原生 esp32sim

Chain Captain v2.5.5 的 Auto 启动已复现从浏览器离线切换到原生在线。已连接的服务失去响应时，Auto 仍选择缓存的原生能力，固件上传停在启动状态。服务退出后出现网络错误，仍需人工切换浏览器模式。

[复核报告](report.md) · [执行配置](run.json) · [证据摘要](evidence/summary.json)
