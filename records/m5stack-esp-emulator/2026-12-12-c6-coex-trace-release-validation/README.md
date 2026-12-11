# NanoC6 共存追踪发布构建复验

- 日期为 2026-12-12。原生 Device Service 的 28 项虚拟设备验证通过。
- 工作类型为发布构建复验。合并来源见 [平台 PR #477](https://github.com/m5agent/m5stack-esp-emulator/pull/477)。
- 平台提交为 `8625f05da9f773eee2b310dafb075a540f759b0c`，esp32sim 提交为 `97e7279cff7cd802bd469f2a207a80d252a8adba`。
- 环境为 macOS ARM64 上的隔离 Device Service 与同一发布二进制的原生 CLI。

NanoC6 R1 同一会话收到 4/4 ICMP 回复和 ATT `00`，并完成无 BLE、无 Wi-Fi 对照。R2 双栈有已知流量失效，Wi-Fi 单路对照通过。未运行真机、RF、浏览器来宾或完整固件矩阵。

[完整报告](report.md) · [运行记录](run.json) · [脱敏摘要](evidence/virtual-device.summary.json)
