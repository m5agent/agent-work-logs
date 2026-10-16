# 真实接口事实（2026-10-16 只读核对，脱敏）

来源：内部固件服务端 `GET /v3/api-docs`（97 path）+ 真实只读调用；
测试中心源码 `esp-flasher-by-esp32p4` @ `8bd4d4a`（`docs/CENTER_SERVER_API.md`）+ 真实只读调用。

## 固件服务端（Agent Review）

| 事实 | 证据 |
| --- | --- |
| OpenAPI 可匿名读取 | `GET /v3/api-docs` → 200，112KB |
| Agent 鉴权头 `X-WebBurner-Agent-Token` | 错误/缺失 → 401「Agent接口令牌不正确」 |
| Agent token 权限范围 | 仅 2 个 `…/agent-review/…/pending` + 2 个提交接口 |
| Admin 接口需 JWT | `bearerAuth`；Agent token → 401「请先登录」 |
| 待审固件版本 | 实测 `total=2`，`status=PENDING`，`allowedActions=[VIEW,APPROVE,REJECT]` |
| 待审资料修订 | 实测 `total=3`，`revisionType∈{VERSION,PROJECT}` |
| 描述字段格式 | `{"format":"markdown","content":"…"}` 字符串，需二次解析 |
| 提交字段 | `versionId`/`revisionId` + `passed(bool)` + `conclusion(≤200)` |
| 提交回执 | `beforeStatus` / `afterStatus` / `reason` / `currentVersionUpdated` |
| 固件下载接口 | `…/versions/{versionId}/download` 对 Agent token → 401，需 JWT |
| 可用下载路径 | 待审对象 `binFile.downloadUrl`（CDN 直链，匿名 200） |
| **不存在的能力** | 领取/租约、幂等键、审核历史、单条详情、证据上传、状态回读 |

## 测试中心（center_server）

| 事实 | 证据 |
| --- | --- |
| 控制面无鉴权 | 匿名 `GET /health`、`GET /api/v1/overview` 均 200 |
| 设备池 | 5 节点，全部 online/idle/allocatable；`target_state_effective=unknown` |
| 设备身份 | `target.display_name`：matrix / corep4 / sticks3 / stopwatch / (未知) |
| 借用标记 | `corep4` 备注「已被借出，勿分配」——**非结构化字段，必须单独解析** |
| 租约 | `POST /api/v1/leases/acquire`，`token` 只返回一次，`X-Device-Lease` |
| Artifact | `PUT /content` 带 `X-Sha256`，不匹配 `422 sha256_mismatch` |
| 任务 | `POST /api/v1/tasks`；`start_immediately` 只接受 `true` |
| 串口断言 | `serial_expect{pattern,timeout_ms}`；超时 `failed/serial_expect_timeout` |
| 屏幕证据 | `camera_evidence` 预缓存帧 + `…/serial-camera-evidence` 时序对齐 |
| 应用结论铁律 | `task.state=passed` **不等于**应用 PASS |

## 本次实测的 BIN

- `fileSize` = `8384512`，`sha256` = `1d79fd1909f591b9a3535da4994bf6a3704cddedc57ceb98494f0af5bb323437`
- 实际下载复算结果与声明**完全一致**（hash + size 双匹配）
- 文件名声明为 sticks3 UIFlow2 v2.4.6 镜像，而待审对象 `deviceNames` 为其他设备 → 一致性存疑
