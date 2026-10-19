# m5agent 统一看板 Codex app-server 工作中状态识别报告

- 日期：2026-10-19（Asia/Shanghai）
- 目标仓库：`m5agent-dashboard`
- Base commit：`6546a850a747aa017bd51d01321a56a0999aaa75`
- 修复 commit：`f4bb0a8`
- 工作类型：Codex Desktop/TUI 会话生命周期识别与前端状态分区修正

## 1. 背景与现象

用户正在通过 Codex Desktop 执行看板修改时，页面已经能读取到该会话标题和文件更新，但把两个
真实进行中的会话放进了 `recent_agents`，同时 `summary.active_agents=0`，机器人也显示空闲。

期望行为是：正在执行的 turn 出现在 `Working Now/Active Agents`，只有已结束或已中断的会话进入
`Recently idle`。

## 2. 根因

原实现只通过 `ps` 匹配 `codex exec` 子进程。该方式适用于桥接启动的 exec 会话，但 Codex
Desktop/TUI 使用 app-server，进行中的 turn 不会各自暴露一个 `codex exec` 进程。

随后 `recent_agents` 只按 rollout 文件 mtime 排序，并排除已经由进程识别出的 thread。由于 Desktop
会话没有进入活动集合，它就被错误地归入最近会话。rollout 中实际已存在清晰的 turn 生命周期事件：

- `event_msg.payload.type=task_started`
- `event_msg.payload.type=task_complete`
- `event_msg.payload.type=turn_aborted`

## 3. 修复内容

1. 解析每个 rollout 的 `task_started` 与终止事件，保留尚未闭合的 turn。
2. 将未闭合 turn、rollout 文件在新鲜度窗口内更新过的会话合并进 `agents`。
3. 使用同一活动 thread 集合过滤 `recent_agents`，保证两个列表不重复。
4. 保留 `codex exec` 进程识别作为桥接会话的补充路径。
5. 增加基于文件大小与 mtime 的 rollout 解析缓存，避免 5 秒轮询反复读取未变化的大文件。
6. 将 TUI originator 归一为 `manual`，并把前端最近列表明确命名为 `Recently idle`。
7. 升级静态资源缓存版本，确保重启后浏览器加载新的 JS 状态文案。

默认新鲜度窗口为 1800 秒，可通过 `DASHBOARD_ACTIVE_SESSION_GRACE` 覆盖。

## 4. 改动范围与兼容性

- 只新增只读 rollout 解析，不 attach 进程、不发送信号、不操作硬件。
- `/api/snapshot` 原有字段保持不变；变化是 `agents` 和 `recent_agents` 的分类更准确。
- 已结束会话、aborted turn 和旧 rollout 不会因为仅存在 `task_started` 而被永久显示为工作中。
- 静态 HTML 的 app/CSS cache version 从 `20261018g` 更新为 `20261019a`。

## 5. 执行与证据

```bash
./.venv/bin/python -m pytest tests -q
launchctl kickstart -k "gui/$(id -u)/com.m5agent.dashboard"
curl -fsS <local-dashboard-snapshot-endpoint>
```

实时结果：

```text
active_agents = 2
recent_agents = 8
active ∩ recent = empty
```

其中一个 turn 完成后再次读取快照：`active_agents` 从 2 变为 1，已结束会话出现在
`recent_agents` 首位，仍进行中的看板任务保留在 `agents`，两个集合继续无交集。该迁移说明
`task_complete` 能立即结束活动状态，而不是依赖超时。

浏览器验证：

- 两个真实进行中的 Codex 会话位于 `Working Now`。
- 两者均显示 `MANUAL running ... Live`。
- 已完成的旧会话位于 `Recently idle`。
- 截图：`evidence/dashboard-agents-working.png`。
- 截图 SHA256：`9f8b4b4de7a2144b9ca9d3a9cb344b04504d909ecaad7cd6c5a05fdeb4c10007`。

测试结果：`12 passed`，仅有一条来自测试客户端的依赖弃用警告。完整输出见
`evidence/pytest.txt`。

## 6. 验证结果

| 层级 | 状态 | 依据 |
| --- | --- | --- |
| build | NOT RUN | Python 项目无独立构建产物；使用源码直接运行 |
| data_behavior | PASS | rollout 生命周期测试；实时快照 active=2 且与 recent 无交集 |
| visual_or_physical | PASS | 实际工作站 Chrome 页面可见 Working Now 与 Recently idle 分区 |
| delivery | PASS | 修复提交、常驻服务重启和截图证据完成 |

## 7. 验证边界与风险

- 本次没有操作 M5Stack 硬件设备，因为改动只影响本机看板的会话状态聚合。
- 若一个真实进行中的 turn 连续超过 30 分钟没有任何 rollout 写入，会被暂时移出活动列表；这是
  为了抑制崩溃后遗留的未闭合 turn。必要时调整 `DASHBOARD_ACTIVE_SESSION_GRACE`。
- 未覆盖非 Codex 客户端未来可能采用的 rollout 事件格式；遇到新事件类型应补充终止事件映射。

## 8. 回滚

回退 `f4bb0a8`，然后再次重启 `com.m5agent.dashboard` LaunchAgent 即可。
