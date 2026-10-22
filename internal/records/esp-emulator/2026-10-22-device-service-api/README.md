# 虚拟设备租用服务 API

- 日期：`2026-10-22`
- 结果：`PARTIAL`
- 工作类型：`code_change`
- 问题来源：实现可供其他 Agent 随时创建、烧录和使用虚拟 M5Stack 设备的本地服务 API
- 源码版本：`m5agent/m5stack-esp-emulator @ 67fbd3eb459359577baa6da7ae44ca935e3a3c9d`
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

2026-10-22 后续增量：

- Tab5 已从禁用改为可创建，`peripheral_status=partial`，会返回外设缺项提醒；
- Tab5 实测 esptool 烧录 16 MiB、UIFlow2 启动、1280×720 截图、
  C6 ESP-Hosted 和触摸注入均通过；
- 新增 `/platform/web/sessions.html` 人工观察页，可查看会话状态、实时画面、
  串口和容量；
- 浏览器实际创建并停止 StickS3 会话，画面和串口正常显示；
- 本机 8080 已被 `device-test-agent-web-1` Docker 容器占用，服务默认端口
  改为 8787。

2026-10-22 服务调用审查与硬化：

- 服务内曾残留 4 个 stopped session，每个保留 8 MiB 虚拟 Flash，共 24 MiB；
- 网页默认渲染这些历史会话，因此出现多个黑框；
- `gpio-button` 的 model interfaces 错误继承了同一 case 的 BMI270 QOM；
- 现在默认只显示活动租约，历史可切换，清理会删除 stopped/failed session
  和服务重启后遗留的 orphan 目录；
- model 接口已按 QOM 路径和能力过滤，完整 case 接口保留在 `case_interfaces`；
- 新增 application readiness、evidence ZIP、静态固件分析、QOM/flash
  snapshot/diff、生命周期事件、artifact 列表/删除、旧 API 鉴权和
  capacity `Retry-After`。

## 关键证据

- `evidence/integration-summary.json`：三后端和上传固件摘要
- `evidence/sticks3-frame.png`：StickS3 实际虚拟屏幕截图
- `evidence/uploaded-firmware-frame.png`：上传固件启动后的非黑 UI
- `evidence/core2-frame.png`：Core2 采样截图（黑屏，作为未就绪证据）
- `evidence/tab5-frame.png`：Tab5 服务 API 返回的 1280×720 截图
- `evidence/followup-summary.json`：Tab5、dashboard 和端口增量摘要
- `evidence/port-conflict.txt`：8080 占用和 8787 选择依据
- `evidence/dashboard-smoke.txt`：浏览器观察页实测结果
- `evidence/review-hardening-summary.json`：调用审查与修复摘要
- `evidence/history-cleanup.txt`：黑框历史和磁盘清理结果
- `evidence/qom-diff-summary.json`：BMI270 QOM diff 实测
- `evidence/sticks3-firmware-analysis.json`：真实 StickS3 固件静态分析
- `evidence/evidence-bundle-listing.txt`：evidence ZIP 内容
- `evidence/platform-tests-review-followup.txt`：平台测试 68/68 PASS
- `evidence/openapi-check-review-followup.txt`：OpenAPI 3.1.0 v1.1.0 / 28 paths

## 未覆盖项

- 预先启动的 warm pool：`NOT RUN`
- 服务重启后的 session 持久化：`NOT RUN`
- 网络命名空间和 pcap：按本轮要求未实现
- CardputerZero：未开放
- Tab5 外设完整闭环：仍为 `partial`
- durable jobs、跨重启 session、网络和 warm pool：`NOT RUN`
- 最新全量设备矩阵：`NOT RUN`
- 真机验证：`NOT RUN`
