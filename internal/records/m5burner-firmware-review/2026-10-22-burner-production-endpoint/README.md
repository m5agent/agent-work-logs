# 固件审查远端切换到 Burner 生产地址

- 日期：`2026-10-22`
- 结果：`PASS`
- 工作类型：`service_debug`
- 变更：固件审查服务的 Burner 基址从局域网地址切换为 `https://burner.m5stack.com`
- 服务：LaunchAgent `com.m5agent.firmware-review-service`，本机回环 `8790`

## 结论

生产地址已验证可用：

- `/api/health` 返回 200；
- `/api/pending` 通过生产地址读取到 4 条待审固件；
- 当前待审为 Cardputer-ADV / StopWatch / Tab5；
- `submit_enabled=false`，未自动提交或发布任何固件。

运行时配置权限 `0600`，生产地址仅写入本地运行配置和仓库文档，未把 token 写入仓库。

## 证据

- `evidence/health.json`
- `evidence/pending-summary.json`

## 安全提醒

当前 Agent token 仍可访问生产接口。该 token 曾在历史会话中出现过，建议轮换后再长期运行。
