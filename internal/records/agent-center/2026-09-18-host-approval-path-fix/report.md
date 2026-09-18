# agent 中心 受保护动作被拒绝：根因与修复报告

## 背景

- 来源：工程师任务 `85e5691d-d370-455f-90f5-566f585904c9`（写固件 → matrix 实机烧录 → 交付 GitLab 链接）
- 现象：任务能编译、能分析，但烧录与 Git 交付全部被拒绝；任务自述
  「设备烧录和 Git 交付均被审批复核服务的内部 response_format 错误阻塞」
- 目标：找出拒绝发生在哪一层，让受保护动作重新走到控制面的审批闸门

## 结论

- 状态：`PASS`（根因定位 + 修复 + 线上验证）
- 根因：host 模式的 `codex exec --approve-for-me` 把审批交给 Codex 模型复核器；该复核器依赖结构化输出，
  而本机 provider 拒绝 `response_format`，复核失败即按拒绝处理，动作在到达 task_tools 之前就被否掉。
- 第二层原因：即使去掉复核器、把审批策略设为 `never`，MCP 工具调用仍会因
  `MCP tool call requires approval, but approval policy is never` 被拒；实测只有
  `default_tools_approval_mode="approve"` 才能放行。
- 改动范围：`backend/app/host_broker.py`（host 与容器两条 Codex 命令行）、
  `backend/tests/test_host_broker.py`（argv 断言）、`AGENTS.md` / `docs/architecture.md` /
  `README.md` / `CHANGELOG.md` / `docs/plans/2026-09-18-host-approval-path.md`（说明与不变式）。

## 证据

### 代码或配置

```text
host:      codex exec --json -c approval_policy="never" --sandbox workspace-write
           -c sandbox_workspace_write.network_access=true --cd <workspace>
           [... -c mcp_servers.task_tools.default_tools_approval_mode="approve" ...]
container: 同一 MCP 审批模式，外加既有 --sandbox danger-full-access / --strict-config
（移除：--approve-for-me）
```

### 执行

- 故障取证：任务主线程 18 次 `approval review failed`（同一 provider `response_format` 错误）、
  7 个 guardian 复核子线程；控制面只有 2 次只读 `/status` 调用，`approvals` 与 `device_operations` 均 0 行。
- 桩 MCP 实测（无头 `codex exec`，`approval_policy=never`）：
  `default_tools_approval_mode=auto` → 被拒；`=approve` → 调用成功返回 `pong:ok`。
- 线上验证（修复并重启后）：任务 `7297c2ed-a1b9-47a8-bf28-f7f74b6fd7dd` 调用 `task_status` 与
  `set_device_power(usb_power=false)`；控制面收到 `GET /status` 200 与 `PUT /devices/power` 200，
  返回 `{"ok": false, "status": "waiting_approval", ...}`；任务进入 `waiting_approval` 并有 1 条
  `device.power` 待审批记录；会话中 `approval review failed` = 0、`requires approval` = 0；
  `device_operations` 0 行、设备集群 0 租用。
- 收尾：显式拒绝该测试审批（任务转 `failed: Protected action rejected: device.power`），随后删除测试任务
  （204 / 404），全程没有真实设备副作用。
- 门禁：`./manage.sh test` → `123 passed`、ruff `All checks passed!`、前端 `13 passed` + build、
  Alembic 升级/检查/降级正常、凭据扫描无命中。

## 验证结果

| 层级 | 状态 | 依据 |
| --- | --- | --- |
| build | PASS | `./manage.sh test` 全量门禁 |
| transport | NOT RUN | 本次不涉及串口/总线 |
| device_response | NOT RUN | 未执行真实烧录或供电变更（需工程师按具体节点授权） |
| data_behavior | PASS | 受保护动作请求到达控制面并生成待审批记录（`PUT /devices/power` → `waiting_approval`） |
| visual_or_physical | NOT RUN | 未做实机视觉验证 |
| delivery | NOT RUN | 未创建 GitLab MR；仅验证审批路径可达 |
| review | PASS | 审批闸门由 task_tools + 控制面策略承担，未放宽项目策略 |

## 验证边界

- 只验证到“等待审批”：批准、真实烧录、真实 GitLab 交付都需要工程师对具体目标单独授权，本记录不声称已完成。
- 容器 `broker` 模式没有实跑，只验证了固定 CLI 版本对新配置键的接受性。
- 模型审批复核被停用；如果将来使用支持 `response_format` 的复核模型，可以再评估恢复该层。
- 主 Turn 仍会遇到 provider 拒绝 schema 并走既有降级重试。

## 风险与回滚

- 风险：host 模式下 Codex 不再做模型审批判定，shell 写操作由 `workspace-write` 沙箱约束，设备与 Git
  变更由控制面策略与审批记录约束；这与仓库对 host 模式的既有定义一致，但确实少了一层（本来已失效的）复核。
- 回滚：还原 `backend/app/host_broker.py` 的 argv 改动并重启 Host Broker；`P4_CODEX_GOAL_MODE` 与设备策略不受影响。
