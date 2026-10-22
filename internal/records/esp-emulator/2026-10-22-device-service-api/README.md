# 虚拟设备租用服务 API

- 日期：`2026-10-22`
- 结果：`PARTIAL`
- 工作类型：`code_change`
- 问题来源：实现可供其他 Agent 随时创建、烧录和使用虚拟 M5Stack 设备的本地服务 API
- 源码版本：`m5agent/m5stack-esp-emulator @ a6dcfdde73293cf475952df07d63648eea812063`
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

2026-10-22 停止后画面与网页历史会话：

- 审查 Agent 在完成上传固件的证据采集后正常调用 stop/delete，最终事件为
  `stopped`、`purge=false`；
- 修复前停止会话会丢失唯一实时 framebuffer，且网页默认隐藏 stopped
  会话，因此看起来像烧录后设备立即消失；
- 现在每次成功截图都会持久化 `last-frame.png` / `last-frame.json`，
  停止前再补抓一次，停止后 `/frame.png` 返回最后一帧；
- session snapshot 增加 `last_frame_available` 和
  `last_frame_captured_at`；
- 网页默认保留最近 30 分钟内保存了画面或串口的完成会话，并可用
  “显示全部历史”展开；
- 同一上传固件复测中，停止前后截图均为 135×240 RGB PNG，停止后
  `/frame.png` 返回 HTTP 200；当前观察页显示 StickS3 实时 UIFlow2
  V2.4.6 画面和串口。

2026-10-22 并发容量与 QMP 恢复：

- 原来的全局 4 台、单型号 2 台来自保守的硬编码启动参数，不是 CPU 实测上限；
- 当前 Apple M4（10 核、32 GB）默认调整为全局 8 台、同型号 6 台，并支持
  `M5_SERVICE_MAX_SESSIONS` / `M5_SERVICE_MAX_PER_DEVICE` 覆盖；
- 6 个 StickS3 同时运行时，`ps` 生命周期平均 CPU 合计约 144.4%，
  RSS 合计约 695 MiB；
- 同时创建 8 个会话（6 StickS3 + 2 CoreS3）成功，`/capacity` 中位延迟
  约 0.37 ms；6 路并发截图均返回 HTTP 200；
- 旧运行实例出现 `/capacity` 3 秒超时，QMP 握手分别超时和拒绝连接；
  重启前确认这是控制面阻塞，不是 CPU 饱和；
- QMP 命令现限制为 10 秒并在超时后关闭连接，session snapshot 移到全局
  服务锁之外，避免一个卡住的会话阻塞容量和健康接口；
- 重启后 3 个 StickS3 并发运行，CPU 约 65.5%，RSS 约 347.9 MiB，
  3 路截图并发成功，容量接口中位延迟约 0.43 ms。
- 重启后批量清理了 6 个无内存会话对应的 orphan 目录，session 目录从
  88 MiB 降至 0 B。

2026-10-22 12 会话容量复测：

- 用户询问 8 台满载资源以及是否只能支撑 8 台；机器实际识别为 Apple M4
  （10 核、32 GB），不是 M5；
- 8 台 StickS3 同时运行：CPU 合计约 167.5%（100% 约等于一个核心），
  RSS 约 983.1 MiB，估算 physical footprint 约 778 MiB；
- 12 台 StickS3 同时运行：12/12 达到非黑首帧，CPU 合计约 226.9%
  （约 2.27/10 个主机核心），RSS 约 1457.9 MiB，physical footprint
  1122 MiB；
- 12 台满载时系统采样约为 user 20.28% + sys 7.41%，72.30% idle；
- 12 路并发 `frame.png` 全部 HTTP 200，耗时 18.1–39.5 ms；
- `/capacity` 约 0.835 ms，第 13 台请求在约 0.872 ms 内返回 429；
- 默认容量已调整为全局 12 台、单型号 8 台，仍可用 CLI/环境变量继续覆盖；
- 在线服务已重启并确认 `max_sessions=12`、`max_per_device=8`。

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
- `evidence/frame-persistence-followup-summary.json`：停止后画面与网页行为修复摘要
- `evidence/uploaded-session-frame-before-stop.png`：停止前最后一帧
- `evidence/uploaded-session-frame-after-stop.png`：停止后由持久化路径返回的同一画面
- `evidence/dashboard-live-preview.png`：当前 StickS3 实时画面与串口观察页
- `evidence/platform-tests-frame-persistence-followup.txt`：平台测试 69/69 PASS
- `evidence/openapi-frame-persistence-followup.txt`：OpenAPI 3.1.0 v1.1.0 / 28 paths
- `evidence/capacity-followup-summary.json`：容量测量、调整和 QMP 修复摘要
- `evidence/capacity-service-health.txt`：重启前后控制面响应对比
- `evidence/dashboard-capacity-8.jpg`：扩容后的 `0/8 active` 观察页
- `evidence/platform-tests-capacity-followup.txt`：平台测试 72/72 PASS
- `evidence/openapi-capacity-followup.txt`：OpenAPI 3.1.0 v1.1.0 / 28 paths
- `evidence/capacity-12-followup-summary.json`：8/12 会话资源、延迟和默认值
- `evidence/capacity-12-frame-latencies.txt`：12 路并发截图耗时
- `evidence/capacity-12-cpu-memory.txt`：CPU、RSS 和 physical footprint
- `evidence/capacity-defaults-followup.txt`：12/8 默认值及在线服务复核
- `evidence/capacity-dashboard-12.png`：重启后观察页 `0/12 active`
- `patches/0001-capacity-12x8.patch`：以 `2f3b501` 为 base 的容量默认值 patch

## 未覆盖项

- 预先启动的 warm pool：`NOT RUN`
- 服务重启后的 session 持久化：`NOT RUN`
- 网络命名空间和 pcap：按本轮要求未实现
- CardputerZero：未开放
- Tab5 外设完整闭环：仍为 `partial`
- durable jobs、跨重启 session、网络和 warm pool：`NOT RUN`
- 最新全量设备矩阵：`NOT RUN`
- 真机验证：`NOT RUN`
