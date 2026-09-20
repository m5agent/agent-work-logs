# OTA 中途重启的即时判定与复原因可见化

- 日期：`2026-09-20`
- 结果：`PASS`（代码改动 + 构建 + 部署；实机复验 `NOT RUN`）
- 工作类型：`code_change` + `service_debug`
- 问题来源：网页端 OTA 只有 1 台成功，其余节点长时间显示"卡在 dispatch"，需要中台给出可判定、可解释的结果
- 源码版本：`esp-flasher-by-esp32p4 @ f210ef9` → 提交 `be7a600`、`7a98b8d`
- 环境：Apple Silicon macOS 工作站 + 控制面常驻服务（LaunchAgent）+ PoE P4 治具；节点标识已脱敏

## 结论

1. 现象不是"排队等中台"：失败的节点都经历了 `ack → 下载 0%~60% → 静默 → 约 6~7 秒后以旧版本、新 boot_id 重新注册`，
   即**在 OTA 下载途中复位**。中台当时无法表达这一点，因为固件先 ack 再执行、完成才发结果，重启即无结果；
   而旧的重启恢复逻辑还显式排除 `self_update`（SQL 条件 `op!='self_update'`）。
2. 现在：节点以不同 boot_id 重新注册且版本不是 rollout 目标版本时，rollout 节点**立刻**判失败 —
   `ota_node_reset`（下载中被中断）或 `ota_node_rollback`（设备已上报镜像写入完成、回来却仍是旧版本）——
   并把该 `self_update` 命令判为 `node_reset_during_ota`，rollout 按既有 canary/阈值规则暂停。
   同一 boot_id 的重连（中台重启后重新注册）不会误判。
3. 固件 0.2.2 起在注册报文里上报 `reset_reason` / `reset_reason_name`（brownout / panic / task_wdt / …），
   下次再发生同类复位时，失败原因可以直接从中台读出，而不必先接串口。

## 关键证据

- 时间线（修复前 9 次下发）：`evidence/ota-reset-timeline-summary.txt`
- 中台：74 个单元测试通过（新增 3 个 OTA 复位/回滚用例）；`evidence/center-server-tests.txt`
- 固件：受控容器构建 `v5.5.4 / esp32p4` 成功，`ESP32-P4-Flasher.bin` 1212304 B、
  SHA-256 `7acddd138a49f04bf893343c0735fa29c49ed2db3044a0ce835d414c0a9ef713`，app 版本 `0.2.2`；
  `evidence/firmware-build.txt`
- 部署：中台重启后 `/health` `version=0.1.2`、5 台节点在线；`evidence/deployment.txt`

## 文件

- `report.md`：完整报告
- `run.json`：结构化记录
- `evidence/`：时间线、测试、构建、部署
- `patches/0001-center-ota-reset-detection.patch`：中台判定（base `f210ef9`）
- `patches/0002-firmware-reset-reason-and-progress.patch`：固件复位原因 + 非阻塞进度（base `f210ef9`）

## 未覆盖项

- 没有在实机上复现"复位 → 立刻判失败"：中台重启前，那批失败 rollout 已被人工取消；
  该路径目前只有单元测试证据。
- 0.2.2 固件未烧录，`reset_reason` 上报与非阻塞进度尚未在设备上验证。
- 三个持续复位节点的**根本原因仍未定位**（需要 P4 自身控制台日志或 0.2.2 的 reset_reason 才能区分掉电/panic）。
