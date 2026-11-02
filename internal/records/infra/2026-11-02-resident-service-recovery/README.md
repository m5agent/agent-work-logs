# m5agent 常驻服务恢复与服务状态判定修正

- 日期：`2026-11-02`
- 结果：`PASS`
- 工作类型：`service_debug`
- 问题来源：用户要求确认并拉起本机全部常驻服务
- 源码版本：`m5agent-dashboard @ dc55f5c`，修正提交 `47f27cc`
- 环境：macOS 本机、Docker 29.8.0、项目自带 Compose 与 LaunchAgent/screen 生命周期

## 结论

常驻服务已全部恢复：硬件测试中心、虚拟设备中心、Agent 任务中心、企业微信桥接、
OpenViking、固件审查、Agent 日志采集器和 Host Broker 均通过对应的进程、端口或周期任务证据；
统一看板实时汇总为 `8/8` 在线、`0` warning。期间修正了看板把成功的周期任务误判为 down 的问题。

## 关键证据

- Docker daemon 启动后，Agent 任务中心 Compose 栈全部运行，API health、数据库和 Redis 均通过。
- Host Broker health 返回 `host_codex=true`、`docker=true`，ACP 报告 `database=ok`、`redis=ok`。
- 虚拟设备中心 health 返回 `ok=true`、容量 12、可用 12、worker `ready`。
- 七个业务 HTTP 健康入口均返回 `200`。
- 看板快照为 `8/8` 在线，warning 为 0。
- 看板回归测试 `18 passed`。

## 文件

- `report.md`：恢复过程、根因、验证与回滚
- `run.json`：结构化记录
- `evidence/health-summary.json`：脱敏后的实时状态摘要

## 未覆盖项

- 未提交真实 Agent 任务，也未执行物理设备烧录、控制或应用级验收。
- 硬件测试中心仍有 1/5 节点离线；这是设备侧现状，不是本机服务故障。
- 企业微信桥接验证到认证长连接，没有发送新的真实消息做端到端收发。
