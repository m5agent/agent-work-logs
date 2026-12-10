# PR #447 默认 Wi-Fi 独立复核

- 日期 `2026-12-10`
- 结果 `PASS`（virtual-device validation，见各项边界）
- 工作类型 `pr_review`
- 任务来源 [PR #447](https://github.com/m5agent/m5stack-esp-emulator/pull/447)
- 源码版本 `034a134e0296664fbb5feaa93d8a14b528c389d3`，网页复核修复 `874f4d3097c1344cc3b834fe59bc9dcf3182e866`
- 合并提交 [f3f88f2e907ffdaf0b03000e45dc894999fb9a53](https://github.com/m5agent/m5stack-esp-emulator/commit/f3f88f2e907ffdaf0b03000e45dc894999fb9a53)
- 环境 macOS arm64、独立原生 Device Service、esp32sim `6647ee1b0f923af638447b461299b08086451a7a`

CoreS3、Core2、StickC Plus2、NanoC6、Tab5 和 Atom Lite 的 UIFlow2 均从来宾 UART 读回连接状态及 IP，并在同一会话捕获 DHCP 和模拟 DNS。CoreS3 的普通会话、Preview 与实际工作台控制器请求均验证了关闭行为。Atom Lite Arduino 固件在默认联网与关闭联网两组各启动三次，均到达应用串口标记。

默认网络提供虚拟 DHCP、DNS、SNTP。CoreS3 实测公共域名和 UIFlow 云域名均得到模拟地址。虚拟网关、宿主测试服务、公网和云端 TCP 均被拒绝。

- [复核报告和复现步骤](report.md)
- [固件、运行时与脱敏同会话证据](evidence/network-receipts-redacted.json)
- [结构化记录](run.json)
- [实现轮设备盘点和首轮证据](../../README.md)

真机、浏览器 WASM、线上切换、实际云配对以及遗留专用网络固件的复跑均为 `NOT RUN`。本轮重新执行六款重点设备，另抽查三个原版上传设备及 Cardputer-ADV 的自定义 WPA2 路径。
