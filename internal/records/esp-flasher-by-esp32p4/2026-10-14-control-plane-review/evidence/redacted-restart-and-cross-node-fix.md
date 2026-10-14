# 任务重启回收 + 跨节点结果上报：修复与验证（已脱敏）

- 修复提交：`8bd4d4a`（内部仓库 main，作者 m5agent <dev.bot@m5stack.com>），基线 `e29770c`
- patch：`patches/0002-fix-restart-and-cross-node-results.patch`（326 行，`git apply --check` 通过）
- 变更文件：`store.py`、`main.py`、`tests/test_control_plane.py`
- 脱敏：不记录端点、节点标识与服务器路径；保留任务/命令 ID

## 1. 修复内容

**① 任务中重启（原 F1）**

- 新增任务级重启对账：boot_id 变化时，把该节点处于 `pending/dispatched/acked` 的
  **任务命令**标记为 `failed`（`error.code=node_restarted`），并把对应任务置为 `failed`
  （`error_code=node_restarted`、`finished_at` 落值），清空节点 `current_task_id`、
  把 `busy` 节点恢复为 `idle`；
- 注册时不再把节点重新钉到"中心已不认为活跃"的任务上（心跳里对节点上报的
  `current_task_id` 做同源校验）；
- 节点注册事件新增 `restarted_tasks` 计数，并逐任务写 `task.failed`（`reason=node_restart_recovery`）。

**② 跨节点命令上报（原 F2）**

- `update_command_ack` / `update_command_result` 在更新前校验命令归属节点：不属于该节点
  （或命令不存在）直接返回 None → 接口 404，不再返回"命令视图 + 200"；
- 因此不会再出现跨节点写入的 `command.done` 审计事件，也不会再推进该命令绑定的 OTA 状态机。

## 2. 端到端验证（独立实例，真实服务代码 + 临时数据库）

在 127.0.0.1 上另起一个 uvicorn（`CENTER_DATA_DIR` 指向临时目录），用真实 HTTP 流程驱动：

```text
[1] task in flight, then node restarts
   create: 200 preparing
   after restart: task=failed error=node_restarted finished=True
   node: state=idle current_task=None allocatable=True
   task events: ['node_restart_recovery']

[2] cross-node result report
   cross-node result: http=404 body={"detail": "command not found: <cmd-id>"}
   cross-node ack   : http=404 body={"detail": "command not found: <cmd-id>"}
   original command state: acked result=None
   events attributed to the wrong node: 0
```

对照修复前（见 `redacted-api-probe-summary.md` 与 `redacted-restart-mid-task-repro.md`）：
跨节点上报返回 200 并写入错误归属事件；任务重启后停在 `flashing`、节点永久 `busy`。

## 3. 生产实例验证（重启服务后）

- 跨节点上报同一历史命令：`http=404 command not found`（修复前为 200）；
- 该命令自身状态未被改变（仍为 `done`，保留原始相机抓拍结果）；
- 事件表中归属错误节点、引用该命令的 `command.done` 仅剩**修复前**那一条（age≈3.9 h），
  本次探测未新增；
- 服务 `/health` 200、版本 0.1.7；5 台节点在线空闲、无 lease、无活动任务。

## 4. 自动化验证

- 干净 worktree 套用 patch（base `e29770c`）后：**95 passed**
- 新增 4 个回归用例：
  - 任务中重启 → 命令与任务置为 failed、节点恢复可分配、事件含 node_restart_recovery；
  - 同 boot_id 重新注册不打扰运行中的任务（防误伤）；
  - 跨节点 result → 404 且无副作用、无事件；
  - 跨节点 ack → 404 且命令状态不变。

## 5. 未覆盖

- ①未在真实 P4 上触发（需在任务执行中重启真实节点）；验证方式为真实服务代码的独立实例
  HTTP 端到端 + 单元回归，未做硬件的掉电/看门狗注入。
- 未覆盖"任务在途时取消并发重启"的组合场景；未做压力测试。
