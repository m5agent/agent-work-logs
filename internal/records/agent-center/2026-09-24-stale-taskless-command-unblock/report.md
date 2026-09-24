# 中台卡死 taskless 命令导致节点长期不可分配：完整报告

## 1. 现象与背景

用户反馈硬件区 `stopwatch` 节点长期显示被占用。控制台上其它 4 台节点均可分配，只有这一台例外。

## 2. 诊断过程与根因

1. 读 `/api/v1/overview`：5 台在线、5 台 idle、0 租约、0 活跃任务，但 `allocatable_nodes=4`；
   出问题的节点 `allocatable=false`、`availability_reason="command_active"`。
2. 读服务端源码：`store.node_availability()` 的判定顺序是 offline → busy/active_task → leased →
   node_state≠idle → `_node_has_blocking_taskless_command_locked()`；最后一项命中即返回 `command_active`。
   前端 `web/app.js` 直接把 `availability_reason` 当标签渲染，因此界面呈现为“被占用”。
3. 按节点拉命令列表（1000 条）：925 done / 74 failed / **1 条 `acked`**；
   其它 4 台节点阻塞命令数为 0。
4. 该命令 `cmd-be1a5a9cac7c4d48`：`op=repl_exec`、`task_id=NULL`、状态 `acked`，
   2026-09-22 11:25:56 之后 46.7 小时无更新；内容是分块上传 UIFlow 脚本的 `exec(base64)` 片段。
5. 节点本体健康：P4 uptime 64.5 h（命令前后都没重启），因此 boot_id 对账不会触发；
   后台 sweeper 当时只处理 run-hold 与 serial-expect 超时；`admin cleanup` 只删除终态命令。

**根因**：taskless 命令在节点存活期间丢失结果后没有任何超时/对账机制，命令永久停留在 `acked`，
`node_availability()` 永久返回 `command_active`，节点永久不可分配。

## 3. 立即处置（用户批准后执行）

```
POST /api/v1/nodes/{node_id}/commands/cmd-be1a5a9cac7c4d48/result
{ "ok": false, "err": { "code": "stale_taskless_command", ... } }
```

命令变为 `failed`，节点 `allocatable=true`、`availability_reason=null`。

## 4. 代码修复

改动落在内部中台仓库（commit `35a2efd`，base `90c3add`）：

| 文件 | 改动 |
| --- | --- |
| `center_server/store.py` | 新增两个常量与 `taskless_command_budget_ms()` / `reap_stale_taskless_commands()`；只处理 `task_id IS NULL` 且 `state in (pending,dispatched,acked)`、`op not in (monitor_open,monitor_close)` 的命令，即与阻塞判定完全同一集合 |
| `center_server/main.py` | 新增 `fail_stale_taskless_commands()` 并在 `refresh_time_driven_tasks()` 中调用（复用既有 1s 后台 sweeper），每条被回收命令写 `command.failed` 事件 |
| `center_server/tests/test_control_plane.py` | 新增 4 个用例（见下） |

预算规则：

- 命令声明了 `timeout_ms` → 预算 = `timeout_ms + 120s`（P4 早该在这个窗口内给出结果）；
- 未声明 → 预算 = 60 分钟（避免误杀合法长操作，例如整片 read_flash）。

设计上刻意收窄：**不触碰 task 命令**，不新增/修改任何 API 字段，不改变 `node_availability()` 的语义。

## 5. 验证

| 验证项 | 结果 |
| --- | --- |
| 新增单测 | 4/4 通过：超预算回收并释放节点、未超预算不回收、无声明超时走 60min 兜底（10min 不回收）、task 命令不被回收 |
| 全量单测 | `Ran 88 tests ... OK` |
| 语法检查 | `py_compile`（run.py / __init__.py / schemas.py / store.py / main.py）通过 |
| 格式检查 | `git diff --check` 通过 |
| 补丁可应用性 | `git apply --check` 对 base `90c3add` 通过 |
| 服务重启 | launchd `kickstart -k`，PID 78299 → 27648，`/health` 200，启动日志无异常 |
| 重启后状态 | 5/5 节点 online/idle/allocatable，`active_tasks=0`、`leased_nodes=0` |
| 实机自测 | 合成的超预算 `acked` 命令被运行中的 sweeper 数秒内回收（`error.code=stale_taskless_command`，`budget_ms=125000`），未超预算的在途命令保持 `acked` 且节点仍被正确阻塞；自测数据随后删除 |

## 6. 影响面与回滚

- 影响面：中台后台 sweeper 行为 + 命令状态机的一条兜底路径；不影响设备、租约、任务计划与 API 契约。
- 可能的行为变化：任何长时间无结果的 taskless 命令会在预算到期后被判 `failed`（这正是修复目标）；
  合法长操作（无声明超时）仍有 60 分钟预算，且命令持续上报状态会刷新 `updated_at` 从而顺延。
- 回滚：`git revert 35a2efd` 并重启服务即可。

## 7. 剩余风险与未覆盖

- task 命令卡在 `acked` 仍会让节点一直 busy，本修复不覆盖（需要 task 级超时设计）。
- 控制台仍未显示“是哪条命令卡住”（需要新增接口字段，本次按约束未做）。
- 未做多节点并发回收的压力测试。
