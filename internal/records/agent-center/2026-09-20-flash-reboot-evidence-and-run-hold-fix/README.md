# 中台 flash 自动复位核验 + 串口断言 run_hold 不终态修复

- 日期：`2026-09-20`
- 结果：`PASS`（诊断 + 代码修复；实机复测 `NOT RUN`）
- 工作类型：`service_debug` + `code_change`
- 问题来源：工程师在另一个项目调试 DUT 固件时提出两个疑点（"flash 完没自动重启"、"带串口断言的任务不会超时结束"），要求在本仓库自检
- 源码版本：`esp-flasher-by-esp32p4 @ 7966d15`（改动留在工作区未提交，见 `patches/`）
- 环境：Apple Silicon macOS 工作站 + 控制面常驻服务（LaunchAgent）+ PoE P4 治具；DUT 为 matrix 槽位（标识已脱敏）
- 相关记录：`internal/records/agent-center/2026-09-20-matrix-boot-verification`（本记录更正其中"复位路径不可靠"一节）

## 结论

1. **"flash 后没有自动重启"不成立**。该任务时间窗内没有任何 `reset_target` 或 `fixture_power_set`
   命令，而 flash 收尾后新建的串口会话内容从 app uptime ≈368 ms 开始、连续增长到 683 s。
   证据形态与显式 `reset_target` 命令产生的会话完全一致。新会话缺 ROM banner 是采集窗口问题
   （监视通道在复位期间不在读取路径上，banner 出现在 app 启动之前的 0~300 ms 窗口内）。
2. **"带串口断言的任务不会超时结束"成立，但根因不是缺少超时判定**。DUT 每 ≈16.8 s 重复打印
   断言关键字，`maybe_pass_serial_expect()` 每次命中都把 `run_until_ms` 重设为"本次命中 + 45 s"，
   12 次命中把截止时间一路推到 10:32:08，`run_hold` 因此永不结束。此外时间驱动终态原本只在
   请求路径里结算（心跳不触发），没有外部轮询时会滞留。
3. **顺带发现并修复一个真实的证据缺陷**：flash 结果里的 `rebooted` 只是回显请求参数，
   复位失败也报 `true`。这正是不实结论的温床，现改为回显真实复位调用结果。

## 关键证据

- 构建：`patches/0002` 应用后受控容器编译成功（ESP-IDF v5.5.4 / esp32p4），
  `ESP32-P4-Flasher.bin` 1211168 B、SHA-256 `b2fc122995e3a94e71387012feaf7eb9ecb7f3966e903a56925fff8c6363b7a0`
- 中台：`py_compile` 通过；71 个单元测试连续 3 次全绿（含 4 个新增回归用例）
- 部署：确认无进行中任务后重启常驻服务，`/health` 正常，5 台节点全部回到 online / idle / allocatable
- 实机：`NOT RUN`（未烧录新固件，未跑真实硬件任务）

## 文件

- `report.md`：完整报告（假设、根因、改动、验证、边界）
- `run.json`：结构化记录
- `evidence/flash-reboot-timeline-summary.txt`：flash 收尾复位的时间线核对（证据 1）
- `evidence/run-hold-deadline-slide-summary.txt`：12 次命中把截止时间推后的原始事件表（证据 2）
- `evidence/center-server-tests.txt`：语法检查与单元测试输出（证据 3）
- `evidence/firmware-build.txt`：容器构建结果（证据 4）
- `evidence/post-fix-deployment.txt`：部署后自检（证据 5）
- `patches/0001-center-server-run-hold-and-sweeper.patch`：中台修复
- `patches/0002-firmware-truthful-reboot-result.patch`：固件 `rebooted` 语义修复

## 未覆盖项

- 未把新固件烧录到治具节点，因此固件侧 `rebooted` 新语义没有实机验证；补测条件：取得授权后
  烧录 `patches/0002` 版本固件，检查 flash 结果与 P4 串口日志。
- 中台修复已部署，但"断言命中后 run_duration 到点落 passed"未用真实硬件任务端点验；
  补测条件：对已授权节点建 flash + serial_expect 任务，确认窗口结束后 1~2 s 内进入终态。
- 未分析为什么复位后最早 0.3~0.4 s 的串口字节不在采集窗口内（怀疑与监视通道/ RX 环形缓冲时序有关），
  本记录只给出观测事实与其对结论的影响。

## 追加（follow-up，同日）：补齐版本号

- 首轮交付遗漏：改了固件行为却没有递增 `PROJECT_VER`。这在本项目是实质缺陷——
  节点上报的 `fw` 直接来自 `esp_app_desc.version`，中台 OTA 靠 `fw == target_version` 确认成功，
  设备侧也会拒绝安装与当前版本相同的镜像。两个不同构建报同一个版本号，OTA 无法区分。
- 已补：P4 固件 `0.2.0 → 0.2.1`（`CMakeLists.txt`），迁移文档基线同步；
  中台服务 `0.1.0 → 0.1.1`（仅 /health 与 OpenAPI 展示）。
- 已重新构建并核对产物内部字段：`ESP32-P4-Flasher.bin` 1211168 B、
  SHA-256 `42be5241ab1b6486ecf0ea53efdda6ab4901d227ec87195ac9d33ab237802910`，
  `esp_app_desc_t.version = 0.2.1`。
- 新增证据 `evidence/firmware-version-bump-and-rebuild.txt`、patch `patches/0003-version-bumps.patch`；
  首轮的 `evidence/firmware-build.txt`（0.2.0 构建）保留为当时状态，交付以本追加为准。

## 追加（follow-up，同日）：交付与部署

- 代码已直推内部 GitLab `main`（用户要求不用 PR/MR）：`7966d15..f210ef9`，
  四个提交 `11ff203`（中台 run_hold 修复）、`5ff5f7c`（固件复位结果 + 版本 0.2.1）、
  `d86b24e`（skill 指向迁移后中台）、`f210ef9`（忽略构建产物 + 启动脚本可移植）。
- 中台服务已重启：pid 48461，`/health` 返回 `version=0.1.1`，5 台节点全部 online / idle。
- 证据 `evidence/delivery-push-and-restart.txt`。
- 仍未做：烧录 0.2.1 固件、真实硬件任务端到端复测（都需要另行授权）。
