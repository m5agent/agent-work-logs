# 固件审查常驻服务 MVP 启动

- 日期：`2026-10-22`
- 结果：`PASS`
- 工作类型：`service_debug`
- 源码版本：`auto-firmware-review` @ `1fbfb96`
- 运行方式：macOS LaunchAgent `com.m5agent.firmware-review-service`
- 服务地址：内部回环地址（未公开）

## 结论

常驻服务已启动并通过运行验证：

- LaunchAgent `state=running`；
- 控制台可访问；
- `/api/health` 返回 200；
- `/api/pending` 实时读取到 4 条待审固件；
- 已触发 1 个 dry-run 批次，任务 `done`，通道 `SIM_VERIFIED`；
- 批次状态已从 `queued` 修正为 `done`；
- `submit_enabled=false`，未提交 Burner，不会自动发布。

## 效果

- 健康：`evidence/health.json`
- 统计：`evidence/stats.json`
- 批次：`evidence/batches.json`
- 源码：`auto-firmware-review/service/`（提交 `1fbfb96`）

## 说明

- 运行时配置在用户 Library 目录，权限 0600，未进入仓库/记录。
- 服务当前只监听本机回环。
- Codex 内容审查开关默认关闭，避免每个任务产生大额 token 消耗。
- 完整固件/evidence ZIP 不进入本记录。
