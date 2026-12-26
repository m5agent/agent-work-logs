# ESP Emulator 官方 UIFlow2 固件上的双向串口与 MicroPython

- 日期为 2026-12-26。结果为 **PASS**，限原生模拟设备验证。
- 工作类型为 `code_change`。问题来自工作台使用反馈，无公开工单。
- 验证版本为 m5agent/m5stack-esp-emulator 本地提交 `ec3a2252ede545a4be35c2979c0c40387a25f02d`。
- 验证环境使用原生 esp32sim、Device Service 和 Chrome。

## 结论

40 款有官方 UIFlow2 镜像的设备分别使用缓存原件和手工上传原件启动。两组均完成了同一虚拟机上的代码运行、串口回读、运行中输入、主动中断与恢复。CoreS3 在启动菜单显示配对码后可直接运行代码。

## 关键证据

- [逐板固件、运行时、串口与网络记录](evidence/final.summary.json)覆盖 80 次主测试及 6 次追加联网观察。
- [Chrome 工作台](evidence/browser.summary.json)逐个核对了 5 个会话的串口输出和停止前的 ZIP。
- [USB 控制器](evidence/usb.summary.json)记录了最初故障与修复后的并发请求。

## 文件与限制

[完整报告](report.md)提供复测步骤，[结构化记录](run.json)列出证据摘要和校验值。未验证云账号绑定、远程下发、独立浏览器 WASM 或物理硬件。
