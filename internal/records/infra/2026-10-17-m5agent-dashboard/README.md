# m5agent 统一只读看板

- 日期：`2026-10-17`
- 结果：`PASS`（本机与局域网可访问；8 项冒烟测试通过；真实服务聚合实测）
- 工作类型：`infra_baseline`（新服务）
- 问题来源：用户要求把常驻服务、硬件占用与并发 agent 的工作状态统一到一个看板
- 源码版本：`m5agent-dashboard @ bdae5a1`（本地仓库；当前无远端）
- 环境：macOS，Python 3.13 venv，监听 `0.0.0.0:8090`，LaunchAgent `com.m5agent.dashboard`

## 结论

已交付并常驻运行一个**只读聚合看板**：把硬件测试中心、Agent 任务中心、m5agent（企微桥接 + OpenViking + 全部并发 Codex agent 会话）以及自动化固件审查（未上线，占位）聚合为统一快照。支持本机与局域网访问、5 秒刷新、多页浏览；硬件状态为首要视图；每个服务保留原有 Web 入口做详细操作。

## 关键证据

- 部署：LaunchAgent `state = running`，本机 `<loopback>:8090` 与局域网 `<LAN-IP>:8090` 的 `/api/health` 均 200
- 聚合：实时快照 5/5 设备在线、0 busy、1 个企微 agent 在跑；7 个服务条目（5 up + 2 not_configured）
- 测试：`pytest tests/ -q` → 8 passed
- 截图：`evidence/overview.png`、`evidence/hardware.png`（首版）；`evidence/ui-*-2026-10-18.png`（展览向改版）；`evidence/ui-busy-*-2026-10-18.png`（忙碌态）
- 脱敏快照：`evidence/redacted-snapshot.json`

## 文件

- `report.md`：设计与实现报告
- `run.json`：结构化记录
- `evidence/`：截图、脱敏快照、验证记录

## 未覆盖项

- 自动化固件审查服务尚未上线，看板显示 `not_configured`；上线后配置 `DASHBOARD_FIRMWARE_REVIEW_URL` 即可接入
- Agent 日志采集器当前未加载为 LaunchAgent，看板如实显示 `not_configured`
- 未做长时间运行/压力测试
- 代码仓库当前只有本地提交，尚未创建内网远端（缺少可用的 GitLab API token）
