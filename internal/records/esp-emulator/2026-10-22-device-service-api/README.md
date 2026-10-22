# 虚拟设备租用服务 API

- 日期：`2026-10-22`
- 结果：`PARTIAL`
- 工作类型：`code_change`
- 问题来源：实现可供其他 Agent 随时创建、烧录和使用虚拟 M5Stack 设备的本地服务 API
- 源码版本：`m5agent/m5stack-esp-emulator @ 7ee272621523de66d4079c3fa57ec528eba229a8`
- 环境：macOS Apple Silicon；QEMU/esp-emu；无真机

## 结论

已实现本地 v1 设备服务：

- 12 台 QEMU-backed ESP32 可创建；
- Tab5、CardputerZero 和网络模拟按本轮要求关闭；
- artifact 内容寻址上传；
- merged/segmented firmware 组合与校验；
- 按 lease 创建独占 QEMU 会话；
- 首次使用真实 esptool 准备虚拟 Flash，之后命中 prepared-flash cache；
- 每会话复制独立虚拟 Flash，避免多个 lease 共用可变磁盘；
- 提供串口、日志、PNG 截图、输入、QOM、reset、renew、stop/delete API；
- Markdown + OpenAPI 3.1 文档。

真实集成结果：

- StickS3：esptool 烧录、QEMU 启动、135×240 非黑 UI 截图、按键输入 PASS；
- 上传自包含 merged firmware：artifact → firmware → session → 非黑 UI 截图 PASS；
- NanoC6：C6 esptool 烧录、QEMU 启动和 ROM/Flash boot 串口 PASS；应用 VFS 标记未验证；
- Core2：16 MiB QEMU ROM esptool、UIFlow2 启动串口 PASS；应用截图在采样时仍为黑屏，视觉就绪未验证。

服务状态 `running` 表示 QEMU/QMP 已运行，不表示应用首帧已出现；应用就绪需要
`ready_marker`、串口标记或非黑截图确认。

## 关键证据

- `evidence/integration-summary.json`：三后端和上传固件摘要
- `evidence/sticks3-frame.png`：StickS3 实际虚拟屏幕截图
- `evidence/uploaded-firmware-frame.png`：上传固件启动后的非黑 UI
- `evidence/core2-frame.png`：Core2 采样截图（黑屏，作为未就绪证据）
- `evidence/platform-tests.txt`：平台测试 56/56 PASS
- `evidence/openapi-check.txt`：OpenAPI 3.1 / 18 paths

## 未覆盖项

- 预先启动的 warm pool：`NOT RUN`
- 服务重启后的 session 持久化：`NOT RUN`
- 网络命名空间和 pcap：按本轮要求未实现
- Tab5 / CardputerZero：按本轮要求未开放
- 最新全量设备矩阵：`NOT RUN`
- 真机验证：`NOT RUN`
