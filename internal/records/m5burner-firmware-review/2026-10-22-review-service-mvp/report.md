# 固件审查常驻服务 MVP 启动报告

## 1. 目标

把之前设计的一次性审查流程落成一个可观察的常驻服务：

- Web 控制台；
- 待审固件列表；
- 单条/批量 dry-run 审查；
- SQLite 任务、事件、批次和统计；
- LaunchAgent 常驻；
- 不自动提交 Burner。

## 2. 实现

源码：`auto-firmware-review/service/`，提交 `1fbfb96`。

组成：

- `service/app.py`：ThreadingHTTPServer + SQLite + worker；
- `service/web/index.html`：控制台；
- `service/README.md`：运行与更新说明；
- 运行时目录：`~/Library/Application Support/m5agent/firmware-review-service/`；
- LaunchAgent：`com.m5agent.firmware-review-service`。

控制面读取 Burner pending，worker 执行：

```text
pending item
-> content check
-> download + SHA-256/size verify
-> upload artifact
-> compose firmware
-> static analyze
-> create emulator session
-> wait running
-> capture frame/serial/QOM/flash/events/evidence
-> stop session
-> local result
```

默认 `submit_enabled=false`，不调用 Burner 提交接口。

## 3. 启动验证

LaunchAgent：

- `state=running`
- `KeepAlive=true`
- `pid` 存在
- 服务监听内部回环端口

API：

- `/api/health`：HTTP 200
- `/api/pending`：4 条待审固件
- `/api/reviews`：1 条本地任务
- `/api/batches`：1 个批次
- `/api/stats`：`done=1`，`SIM_VERIFIED=1`

## 4. dry-run 批次验证

通过 Web/API 对 `sticks3 ttt / 1` 创建批次：

- `batchId` 创建成功；
- worker 完成内容检查、hash 校验、静态分析、模拟器烧录和首帧采集；
- 任务状态 `done`；
- lane `SIM_VERIFIED`；
- 耗时约 27 秒；
- 批次状态从 `queued` 修正为 `done`。

期间没有提交 Burner，服务端待审状态不变。

## 5. 运行边界

- 当前只监听本机回环，不暴露 LAN；
- 配置与 token 在运行时目录，权限 0600；
- Codex 内容审查默认关闭；
- 批量任务只支持 dry-run；
- 完整 firmware/evidence ZIP 保留在运行时目录，不提交到记录；
- 未实现消息 webhook 和自动发布策略。

## 6. 后续

1. 接入 Codex task-scoped review tools（当前已有设计，未启用）。
2. 增加批量筛选（日期/设备/固件名）和批次取消。
3. 增加消息 webhook（WeCom/Codex）。
4. 增加审核历史/统计持久化视图与 CSV 导出。
5. 在单独确认后启用 `submit_enabled` 和发布策略。
