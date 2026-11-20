# ESP Emulator 局域网共用与 skill 验收

- 日期为 2026-11-20。
- 结果为 PASS。可选 AIFlow skill 的设备发现通过，持续预览为 NOT RUN。
- 工作类型为 service_debug。
- 来源为用户的局域网共享交付请求，无公开 issue。
- 运行版本为 [Device Service 1.99.5 源码](https://github.com/m5agent/m5stack-esp-emulator/commit/cc25a8a8ac083e00608d591281289f1452cc75ac)。
- 环境为 macOS 原生 Device Service、CoreS3 QEMU 与 PIR，另用 Docker 内的 Linux 客户端核对局域网访问。

本机与同网段同事共用原有模拟器、会话和容量。浏览器会话页与通用 skill 均通过无凭据局域网入口工作。一次 CoreS3 会话的 PIR 输入变化由 guest 串口、控制器 QOM 和红绿红画面共同确认。Chrome 经同一入口收到该会话的原始 PNG。会话结束前已归档证据，结束后保留历史并释放 QEMU、租约和可写 Flash。

- [执行和回滚](report.md)
- [结构化记录](run.json)
- [已脱敏证据](evidence/lan-skill-summary.json)

同事实体电脑、跨网段、并发容量、浏览器 WASM 和真机验证均为 NOT RUN。无需源码补丁，网关为本机部署配置。

- [同日 Skill Hub 首次发布与下载复验](followups/2026-11-20-skill-hub-publication/README.md)
