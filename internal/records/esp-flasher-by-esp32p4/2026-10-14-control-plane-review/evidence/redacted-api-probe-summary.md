# 只读/低风险 API 探测摘要（已脱敏）

- 采集时间：2026-10-14 上午（CST）
- 目标：运行中的内部控制台（内部端点，未公开）
- 方式：直接 HTTP 调用，未带任何凭据
- 脱敏：已移除内网地址、端口、节点 ID、服务器路径；保留任务/命令 ID 以维持追溯

## 无凭据即可调用的端点（抽样）

| 方法 | 路径 | 结果 |
| --- | --- | --- |
| GET | `/api/v1/overview`、`/api/v1/nodes`、`/api/v1/tasks`、`/api/v1/leases` | 200，未要求任何凭据 |
| GET | `/api/v1/admin/storage` | 200，返回 DB 与资源占用明细 |
| POST | `/api/v1/tasks` | 200（合法计划）；未要求凭据 |
| POST | `/api/v1/leases/acquire` | 200（合法请求）；未要求凭据 |
| POST | `/api/v1/nodes/{node}/camera/capture` | 200（返回真实 JPEG 帧）；未要求凭据 |
| POST | `/api/v1/nodes/{node}/reset`、`/fixture-power`、`/commands` | 路由存在且无鉴权守卫（其中命令/复位端点本次未执行写操作） |

仅有 OTA 授权签发端点要求 `X-Center-Operator-Key`（未配置时返回 503，配置错误时 403），
其余硬件控制面（烧录、命令、复位、治具供电、节点配置、数据清理）均无鉴权。

## 输入校验探测（全部为读操作或校验失败路径）

| 请求 | 状态 | 观察 |
| --- | --- | --- |
| `GET /api/v1/events?limit=-1` | 422 | 正确拒绝 |
| `GET /api/v1/events?limit=0` | 422 | 正确拒绝 |
| `GET /api/v1/events?offset=-1` | **200** | 负偏移被接受（limit 有下界校验，offset 没有） |
| `GET /api/v1/tasks?limit=-1` | 422 | 正确拒绝 |
| `GET /api/v1/nodes?state=bogus` | **200（空数组）** | 非法枚举被静默忽略，返回 200 空结果而不是参数错误 |
| `GET /api/v1/nodes?profile=bogus` | 200（空数组） | 同上 |
| `GET /api/v1/nodes/does-not-exist` | 404 | 正确 |
| `GET /api/v1/tasks/does-not-exist` | 404 | 正确 |
| `GET /api/v1/commands/does-not-exist` | 404 | 正确 |
| `GET /api/v1/artifacts/does-not-exist` | 404 | 正确 |
| `POST /api/v1/leases/acquire`（缺 owner） | 422 | 正确 |
| `POST /api/v1/artifacts`（空体） | 422 | 正确 |

## 跨节点结果上报探测（关键发现）

用节点 A 的身份给「属于节点 B 的命令」上报执行结果：

| 请求 | 状态 | 观察 |
| --- | --- | --- |
| `POST /api/v1/nodes/<node-A>/commands/cmd-e2db3fc5c139476a/result` | **200** | 返回了该命令的完整视图，看起来像被接受 |
| `POST /api/v1/nodes/<node-A>/commands/cmd-does-not-exist/result` | 404 | 不存在的命令才被拒绝 |

数据库层 `UPDATE ... WHERE node_id=? AND cmd_id=?` 实际匹配 0 行，命令状态未被篡改（仍为 `done`
且保留原始结果），但**上层逻辑不检查影响行数**，因此：

- 返回 200 的成功语义；
- 写入了一条归属于节点 A、却引用节点 B 命令的 `command.done` 事件
  （`created_at=1791944643583`，`cmd_id=cmd-e2db3fc5c139476a`）；
- 继续调用 `mark_ota_command_result(cmd_id, ...)`，即跨节点结果可以推进该 cmd 绑定的 OTA 状态机。
