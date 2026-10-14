# 节点重启打断任务 —— 隔离复现输出（已脱敏）

- 采集时间：2026-10-14（CST）
- 方式：使用仓库自带测试夹具，在临时目录内构造控制面状态；不触碰生产节点
- 目的：验证「节点在任务执行中重启（boot_id 变化）」后，任务拥有的命令与任务状态会被如何处置
- 脱敏：节点标识替换为 `<node>`，其余保留

## 复现步骤

1. 注册节点（`boot_id=boot-A`），心跳为 idle。
2. 通过 `POST /api/v1/tasks` 建立包含 `flash` 步骤的任务。
3. 以同一节点、`boot_id=boot-B` 重新注册，模拟 P4 在任务执行中重启。
4. 读取任务、任务命令、节点状态与可分配性。
5. 对照组：对同一节点建立**无任务**（taskless）命令，再以新 boot_id 重新注册，观察是否被回收。

## 观察结果

```text
[after task create]
  task: flashing | node: busy
  task commands: [('flash', 'pending')]

[after node restart with a new boot_id]
  task: flashing | current_step: flash
  node: busy | current_task_id: <task-id> | online: True
  task commands: [('flash', 'pending', None)]
  availability: {'allocatable': False, 'availability_reason': 'busy', 'lease': None}
  task finished_at: None

[control: taskless command across restart]
  command: failed | error: None
```

## 结论

- 重启后，**无任务命令**被重启对账逻辑标记为 `failed`（对照组）。
- **任务拥有的命令**不在该对账范围内：命令停留在 `pending`，任务停留在 `flashing`，
  节点被重新钉在 `busy` 且 `allocatable=false`，`finished_at` 始终为空。
- 后台定时扫描只处理 run-hold 到期、serial_expect 超时、无任务命令过期三类；
  处于 `flashing`/`preparing` 的任务命令没有任何超时回收路径，也没有任务级兜底超时。
- 触发条件：P4 在任务执行中重启（掉电、复位、看门狗、OTA 失败回滚等），此后该节点无法再被分配，
  直到人工取消任务。
