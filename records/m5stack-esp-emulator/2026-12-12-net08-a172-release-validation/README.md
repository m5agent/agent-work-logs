# NET-08 发布构建复验

- 日期为 2026-12-12。结果为 PASS，范围为原生 Device Service 的 virtual-device validation。
- 工作类型为发布构建验收。变更来源为 [平台 PR #476](https://github.com/m5agent/m5stack-esp-emulator/pull/476)。
- 平台提交为 fee9e069a9df13602efcca6b628dc8163182f0a7，esp32sim 提交为 b5a2d1b75479f1c52f79df804f78782b4be37446。
- 环境为 macOS ARM64 上的隔离 Device Service。

旧有 24 项及 NET-08 三项均通过。Core P4X 装载 A172 后完成 DHCP、DNS、SNTP，省略模块时会话保持离线。TimerCamera 官方 Arduino STA 示例默认取得地址。

- [报告](report.md)
- [运行摘要](run.json)
- [脱敏验证证据](evidence/virtual-device.summary.json)

未覆盖真机、射频、浏览器来宾和完整固件矩阵。其他边界见报告。
