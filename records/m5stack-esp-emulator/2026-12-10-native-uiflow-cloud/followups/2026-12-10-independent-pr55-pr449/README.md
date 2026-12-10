# UIFlow2 原生云端出站白名单独立复审

- 日期为 2026-12-10（UTC+08:00）。
- 结果为 `PARTIAL`。六个虚拟设备验收场景通过，默认网络策略的合并门禁仍开放。
- 工作类型为 `pr_review`。候选来自 [esp32sim #55](https://github.com/m5agent/esp32sim/pull/55) 和 [Device Service #449](https://github.com/m5agent/m5stack-esp-emulator/pull/449)。
- 被审源码为 esp32sim `5ef1a27b7caf532aafc70fed677ab5c2e88937d6` 和平台 `1141a1aff2b6b862e56f8d11959dc12114f5a1f5`。
- 环境为独立 macOS arm64 原生 Device Service 和固定 ROM，设备为模拟 CoreS3 和 NanoC6。

## 结果

CoreS3 和 NanoC6 的官方 UIFlow2 v2.5.5 镜像经原生实时编程入口执行来宾套接字探针。两者均解析到同一策略 IPv4 并收到 MQTT 未授权回复 `20020005`。CoreS3 的 TCP 80 连接成功，NanoC6 返回 `ECONNRESET`。两者访问候选策略之外的公网地址、宿主 LAN 和回环均返回 `ECONNRESET`。两个宿主监听器的连接计数均为零。

`network: null` 返回 `DISABLED`。环境变量退出开关和 NanoC6 Arduino 对照均使用 `restricted`。解析器拒绝连接时仍保留本地 Wi-Fi，云授权集合为空。

## 证据

- [报告](report.md)保留执行方法、检查结果和范围。
- [结构化运行记录](run.json)列出源码基线和各项判定。
- [脱敏证据摘要](evidence/virtual-device-summary.json)包含固件、ROM、运行时和会话 ZIP 的 SHA-256，以及实测串口片段。

真实配对、云端触发来宾程序、交互 WebREPL、浏览器来宾、真机及上线均为 `NOT RUN`。两项 PR 维持开放。
