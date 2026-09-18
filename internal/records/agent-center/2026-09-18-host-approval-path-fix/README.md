# agent 中心 受保护动作被拒绝的根因与修复（host 审批路径）

- 日期：`2026-09-18`
- 结果：`PASS`（根因已定位、修复已部署、线上验证受保护动作重新进入控制面审批）
- 工作类型：`service_debug` + `code_change`
- 问题来源：工程师反馈——提交“写固件→matrix 实机烧录→交付 GitLab 链接”的任务后，烧录与 Git 交付“各种拒绝”
- 源码版本：`device-test-agent` 工作区（`eebbbbd` 之后的未提交改动 + 本次修复）
- 环境：Apple Silicon macOS 工作站；host 模式；本机 Codex CLI `0.154.0`；固定 Agent 镜像 CLI `0.147.0`

## 结论

**问题不在设备、也不在 Git，而在 host 模式的审批路径。** host 模式用
`codex exec --approve-for-me` 启动任务 Codex，该 flag 把需要审批的动作交给 Codex 的模型审批复核器；
复核器发结构化输出请求，而本机配置的模型 provider 拒绝 `response_format`
（`This response_format type is unavailable now`），复核器没有降级路径 → 复核失败 → 按拒绝处理。
因此烧录与 Git 交付在到达控制面之前就被否掉：API 日志里该任务只有两次只读 `task_status`，
`approvals` 与 `device_operations` 两张表都是 0 行。

修复：

1. host 路径不再使用 `--approve-for-me`，改为 `-c approval_policy="never"` + 显式
   `--sandbox workspace-write`（沙箱与网络访问范围与修复前一致）。
2. 两条 Codex 路径都加 `-c mcp_servers.task_tools.default_tools_approval_mode="approve"`。
   桩 MCP 实测：只要 `approval_policy=never`，`auto` 仍会以
   `MCP tool call requires approval` 拒绝被标注为有副作用的工具，`approve` 才会放行。
3. 唯一闸门回到控制面：task_tools 端点照旧按项目策略生成 `Approval` 记录并进入
   `waiting_approval`，批准与否由工程师在控制台决定。

## 关键证据

- 故障取证：主线程 18 次 `approval review failed` + 7 个 guardian 复核子线程，全部是同一个 provider
  `response_format` 错误；控制面 0 条审批记录、0 条设备操作记录。
- 桩 MCP 实测：`auto` → 被拒；`approve` → 调用成功执行。
- 线上验证（修复后）：任务 `7297c2ed-a1b9-47a8-bf28-f7f74b6fd7dd` 依次调用 `task_status` 与
  `set_device_power`，控制面收到 `GET /status` 与 `PUT /devices/power` 两次调用，任务进入
  `waiting_approval` 并产生 1 条 `device.power` 待审批记录；会话中
  `approval review failed` 与 `requires approval` 均为 0 次；没有执行任何设备动作
  （`device_operations` 0 行、设备集群 0 租用）。
- 收尾：该测试审批被显式拒绝（`Protected action rejected: device.power`），测试任务随后删除，未产生设备副作用。
- 门禁：`./manage.sh test` → 后端 `123 passed`、ruff `All checks passed!`、前端 `13 passed` + build、
  Alembic 迁移与凭据扫描均正常。

## 文件

- `report.md`：完整报告（现象、根因、改动、验证边界、回滚）
- `run.json`：机器可读记录
- `evidence/diagnosis-before-fix.txt`：修复前取证（会话、控制面与根因链）
- `evidence/mcp-approval-mode-probe.txt`：桩 MCP 实测
- `evidence/cli-config-acceptance.txt`：CLI 配置取值与固定镜像版本接受性
- `evidence/live-verification.txt`：修复后线上验证与收尾
- `evidence/manage-test-summary.txt`：门禁输出节选

## 未覆盖项

- **未执行真实烧录与 Git 交付**：线上验证只走到“等待审批”，按规则受保护动作需要工程师针对具体节点/交付
  单独授权；本记录不声称烧录或 GitLab 链接已成功。
- **容器 `broker` 模式未实跑**：只验证了固定镜像 CLI `0.147.0` 在 `--strict-config` 下接受新配置键。
- **模型审批复核未恢复**：当前 provider 不支持 `response_format`，因此复核器被停用；将来若换成支持
  结构化输出的复核模型，可以再评估恢复。
- **结构化输出降级仍在**：主 Turn 仍会遇到 provider 拒绝 schema 并走无 schema 重试（既有设计）。
