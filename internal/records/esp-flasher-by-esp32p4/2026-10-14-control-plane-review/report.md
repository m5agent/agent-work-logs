# ESP-Flasher 自动化测试系统代码评审报告

## 1. 背景与范围

用户要求审查自动化测试系统代码（含固件、中控、skill），挖掘缺陷与优化点，并允许执行真实任务验证。

| 组件 | 规模 | 本次覆盖 |
| --- | --- | --- |
| 中控（center_server） | `main.py` 3234 行、`store.py` 4070 行、`schemas.py` 652 行、单测 2424 行 | 静态阅读 + 88 项单测 + 无凭据 API 探测 + 隔离复现 |
| P4 节点固件 | `main/` 约 14.5k 行（含 vendored UVC 组件） | 关键路径静态阅读 + 实机任务行为验证 |
| Skill | `device-test-center`、`uiflow-code-test` | 文档契约与实机行为抽样核对 |

环境：内部控制台 0.1.7；5 台 P4 节点在线空闲，节点固件均为 0.2.10；源码基线 `35a2efd`
（工作区另有未提交的 `center_server/README.md` 与未跟踪的 `requirements-dev.txt`，不影响本次结论）。

方法：先跑基线单测，再按「并发与状态机 → 结果上报 → 鉴权 → 文件路径 → 数据体量」顺序做静态+动态验证，
最后执行真实任务（相机抓拍、电测量、复位+串口任务、并发争抢、制品上传）。

## 2. 基线结论（先确认没有把可用功能误判为缺陷）

- 单测：88/88 通过。
- 并发互斥：两个并发 lease 争抢同一节点 → 1×200 + 1×409 `node_reserved`；两个并发任务 → 1×200 + 1×409 `node_busy`。
- 任务生命周期：创建 → 执行 → run-hold → 终态；取消后节点回到 `idle`/可分配。
- 制品校验：声明 sha256 不符 → 422 `sha256_mismatch`；一致时下载内容 hash 完全匹配。
- 实机链路：相机抓拍 (640×480 JPEG) 与 latest 取图一致；INA3221 采样有效；复位+串口任务 `passed` 并抓到 DUT 启动横幅。
- 串口会话：连续两次 `serial/open` 后，节点仅保留 1 个 `open` 会话（旧会话自动关闭），未泄漏。

## 3. 缺陷清单

### F1 节点在任务执行中重启后，任务无法回收且节点永久 busy —— 高（可靠性）【已修复，见 §9】

**现象**：任务执行期间 P4 重启（boot_id 变化）后，任务保持 `flashing`、命令保持 `pending`、
节点被钉在 `busy` 且 `allocatable=false`，`finished_at` 恒为空。

**根因**：`_fail_inflight_taskless_commands_on_restart_locked()` 在 boot_id 变化时只处理
`task_id IS NULL` 的命令；任务拥有的命令不在对账范围内。后台定时扫描仅覆盖 run-hold 到期、
serial_expect 超时、无任务命令过期三类，任务级命令没有兜底超时。

**证据**：`evidence/redacted-restart-mid-task-repro.md`（隔离复现）；仓库自带用例
`test_stale_task_command_is_not_reaped_by_taskless_sweep` 亦确认任务命令不会被 taskless 扫描回收。

**影响**：掉电、复位、看门狗、OTA 失败回滚等都会触发。该节点此后无法再被任何流程分配，
只能人工取消任务。当前生产库中 57 个任务均为终态，说明该缺陷尚未在生产触发，属潜在高危。

**建议**：boot_id 变化时同步失败任务拥有的在飞命令（`error=node_restarted`），将任务置为 `failed`、
清空 `current_task_id` 并让节点回到 idle/error；另加任务级兜底超时（与 taskless reaper 对称）。

### F2 跨节点上报命令结果被当作成功 —— 高（完整性）【已修复，见 §9】

**现象**：用节点 A 的身份给「属于节点 B 的命令」上报结果，接口返回 **200** 和该命令的完整视图。

**根因**：存储层 `UPDATE ... WHERE node_id=? AND cmd_id=?` 正确按节点限定，但上层
`update_command_result()` 无论影响行数是否为 0，都返回 `get_command(cmd_id)`，于是
404 分支不触发，后续副作用照常执行。

**证据**：`evidence/redacted-api-probe-summary.md`（含实测请求、状态码，以及新增的错误归属
`command.done` 事件；命令自身状态未被篡改）。

**影响**：命令状态虽未被改写，但会产生错误归属的审计事件，并继续调用
`mark_ota_command_result(cmd_id, ...)`，即跨节点上报可以推进该命令绑定的 OTA 状态机；
叠加 F3（无鉴权）后，任何能访问内网端点的对象都能触发。

**建议**：校验命令归属节点（或检查 UPDATE rowcount）后再进入后续逻辑；不匹配返回 404/409，
并禁止写事件与 OTA 状态推进。

### F3 控制面除 OTA 授权外没有任何鉴权 —— 高（安全）

**现象**：不携带任何凭据即可调用任务创建、lease 获取、相机抓拍、存储统计等端点；
烧录、复位、命令、治具供电、节点配置、数据清理等写端点同样没有守卫。

**证据**：`evidence/redacted-api-probe-summary.md`（本次全部探测均未带凭据）。
代码中仅 `POST /api/v1/ota/authorizations` 校验 `X-Center-Operator-Key`。

**影响**：内网可达即可任意操作被测设备与节点数据。文档已提示“生产需置于 ACL/token/mTLS 之后”，
但当前部署未落实。若保持现状，至少应确认该端口仅在企业内网可信网段可达。

**建议**：为控制面加统一鉴权（API key/token 中间件），或明确在反向代理层强制 mTLS/ACL；
把 `/api/v1/admin/*` 与写端点优先纳入。

### F4 节点文件路径清洗允许 `..` —— 中（安全硬化）

**现象**：`_safe_name()` 保留 `.`、`_`、`-` 字符，因此 `node_id = ".."` 时，
`serial_dir/../<session>.log` 与 `camera_dir/../<day>/<frame>.jpg` 会写到上一级目录。

**证据**：单元级路径计算验证（`evidence/redacted-api-probe-summary.md` 记录方法与结论）。
未在生产端点注册恶意节点 ID，避免污染集群状态。

**影响**：需要攻击者先注册 `node_id = ".."` 的节点并让它上报串口/相机数据；
写路径最多上跳一级且仍位于数据目录内，因此危害有限，但属于明确的输入校验缺陷。

**建议**：清洗后拒绝空值、`.`、`..` 与保留名，或改用哈希/前缀映射生成目录名；
注册接口同时校验 `node_id` 形态（如 12 位十六进制）。

### F5 缺少定期清理，数据线性增长 —— 中（运维）

**现象**：运行约 1 个月的库中 `events=300,013`、`serial_chunks=288,307`，DB 约 121 MB，
`cleanup_runs=0`（从未执行清理）。

**证据**：`evidence/redacted-db-growth-summary.md`。

**影响**：事件表按当前速率持续增长；虽然本次未观察到慢查询，但备份、恢复与磁盘占用会持续恶化。

**建议**：加定时任务（先 `dry_run` 再执行），例如每周清理 7 天前 events/commands、
按 `keep_last_tasks_per_node` 保留任务、串口日志沿用现有节点级配额；
把 `cleanup_runs` 纳入监控。

### F6 输入校验不一致导致静默行为 —— 低（接口一致性）

- `GET /api/v1/events?offset=-1` → 200（`limit` 有 `ge=1`，`offset` 无下界约束）。
- `GET /api/v1/nodes?state=bogus` / `?profile=bogus` → 200 且返回空数组，非法枚举被静默忽略。

**影响**：调用方拼写错误会被当成“无数据”，增加排障成本。建议对枚举参数使用严格校验、
对 `offset` 加 `ge=0`。

## 4. 优化建议（非缺陷）

1. **固件 `publish_frame()` 存在无效分配**：函数额外构造了一个从未使用的 cJSON 对象 `o`，
   而 cJSON 的字符串写入会复制内容，等于把 base64 载荷（32 KB 环形缓冲对应约 44 KB）
   多复制一份。删除该对象可降低每次串口分片的堆峰值约三分之一，减少 OOM 风险。
2. **任务级兜底超时**（配合 F1）：为任务增加“命令在途超时”看门狗，避免任何单点异常把节点
   永久钉住。
3. **文档补全**：固件已注册 `info/flash_soak/monitor_set_lines/camera_preview_*` 等操作，
   但 `CENTER_SERVER_API.md` 与 skill 只覆盖其中一部分；建议补齐或显式标注为内部操作。

## 5. 验证矩阵

| 项目 | 结论 | 层级 | 证据 |
| --- | --- | --- | --- |
| 单测基线 | PASS | 代码级 | 88 tests passed |
| 实机复位+串口任务 | PASS | 实机行为 | `evidence/redacted-real-hardware-tasks.md` |
| 相机抓拍/取图 | PASS | 实机行为 | 同上 |
| 治具电测量 | PASS（读数近零，输出关闭） | 实机测量 | 同上 |
| 并发 lease / 任务互斥 | PASS | 实机行为 | 同上 |
| 任务取消回收 | PASS | 实机行为 | 同上 |
| 制品 sha256 校验 | PASS | 服务行为 | 同上 |
| 重启打断任务回收（F1） | FAIL | 代码级隔离复现 | `evidence/redacted-restart-mid-task-repro.md` |
| 跨节点结果上报（F2） | FAIL | 实机服务行为 | `evidence/redacted-api-probe-summary.md` |
| 控制面鉴权（F3） | FAIL | 实机服务行为 | 同上 |
| 路径清洗（F4） | FAIL | 代码级 | 同上 |
| 定期清理（F5） | NOT RUN | 运维现状 | `evidence/redacted-db-growth-summary.md` |
| OTA rollout 全流程 | NOT RUN | — | 本次未执行 |

## 6. 未覆盖项与风险

- 未做固件逐函数深度审查，`flash`/`self_update`/`flash_soak`/治具加电等未在本次执行。
- F1 未在真实节点触发：需要打断运行中的节点，风险不必要；结论基于隔离复现与代码路径。
- F4 未在运行环境触发（仅路径计算验证），以免污染集群节点表。
- 未做并发压力与长时间浸泡；未验证 OTA 的 pause/resume/cancel 与回滚。
- 本次为评审任务，未修改源码；如需修复，建议按 F1 → F2 → F3 → F4 → F5 顺序推进并各自补回归用例。

## 7. 追加复查（同日）：相机取图链路

针对"取图顺不顺畅"的追问，对 capture / latest / frames 三个层面做了实测复查，新增两项发现：

### F7 逐帧 thumb 返回最新帧（中高，正确性）

- 424 条帧记录只有 3 个不同的 `thumb_path`：每节点共享一个 `latest-thumb.jpg`。
- 实测：帧 `cap-65fd00f07889490a`（20616 B，sha `7248b9e6…`）的 `/thumb` 返回 19016 B、
  sha `afa7958c…`＝**最新帧**；`cap-271baa5fdf494160`（11976 B）同样返回最新帧。
- `CameraFrameView.thumb_url` 就是这个路径，按它取图会拿到另一帧画面（视觉证据流程受影响）。

### F8 thumb 未做降采样（中，性能/语义）

- `/camera/latest.jpg` 与 `/camera/latest-thumb.jpg` 字节数与 SHA256 完全相同（19016 B / `afa7958c…`）。
- `latest-thumb.jpg` 是整幅 `copyfile`，没有任何缩放，所谓缩略图没有带宽收益。

### 其他轻微问题

- 配额只统计帧 `size`，未计入每节点两份镜像文件。
- `409 camera_capture_active` 无重试提示；约 1.5 s 命令窗口内连续新鲜抓拍必然 409。
- 图片响应为 `attachment` 且无 `Cache-Control`（有 ETag）。
- 无"列出帧"专用端点；`/dashboard/summary` 不含相机活动，只有 `/overview.camera_activity`（每节点最新一条）。

实测顺畅路径（建议按此使用）：带 `max_age_ms` 的抓拍命中缓存约 5 ms；无在途命令的新鲜抓拍约 0.8–1.0 s
内联返回；超时返回 202 并提示轮询 latest。证据见 `evidence/redacted-camera-retrieval-followup.md`。

## 8. 修复：相机缩略图（F7 / F8 已修复并实机验证）

**修复提交**：`e29770c`（内部仓库 main，作者 m5agent <dev.bot@m5stack.com>），基线 `35a2efd`，
patch 见 `patches/0001-fix-camera-thumbnails.patch`（仅改 `store.py` / `main.py` / `requirements.txt` /
`tests/test_control_plane.py`）。

改动内容：

1. 建帧时生成**本帧自己的**缩略图 `<frame_id>_thumb.jpg`（最长边 320 px、JPEG q70，Pillow；
   不可用时降级为同帧全尺寸拷贝），`thumb_path` 指向它；
2. `latest-thumb.jpg` 镜像改为写入缩略图字节（`latest.jpg` 仍是全尺寸）；
3. 读取时只认本帧缩略图，旧数据（指向共享镜像的行）回退到**本帧全图**，不再返回最新帧；
4. 清理帧时删除本帧缩略图，绝不删除共享镜像；
5. `requirements.txt` 增加 `Pillow>=10,<12`，并补 3 个回归用例。

验证（详见 `evidence/redacted-camera-thumbnail-fix.md`）：

- 实机重启后新抓拍：`/image` 640×480 / 20380 B，`/thumb` **320×240 / 7405 B**（约原图 36%）；
- 旧帧 `/thumb` 返回**本帧自己的图**（sha 与同帧 `/image` 一致），不再返回最新帧；
- 干净 worktree 套用 patch 后全量测试 **175 passed**（含 3 个新增回归用例）。

限制：仅验证 JPEG；未验证 Linux/Docker 形态下 Pillow 的可用性（缺失时自动降级）；配额统计口径未改。

## 9. 修复：任务重启回收 + 跨节点结果校验（F1 / F2 已修复）

**修复提交**：`8bd4d4a`（内部仓库 main，基线 `e29770c`），patch 见
`patches/0002-fix-restart-and-cross-node-results.patch`。

1. **F1**：boot_id 变化时，除原有的无任务命令对账外，新增任务级对账——把该节点在飞的
   任务命令置为 `failed(node_restarted)`，对应任务置为 `failed`，清空 `current_task_id`、
   把 `busy` 节点恢复 `idle`，并写 `task.failed(reason=node_restart_recovery)` 事件；
   心跳/注册不再把节点钉回"中心已不认为活跃"的任务。
2. **F2**：命令 ack/result 上报前先校验命令归属节点，跨节点（或不存在）直接 404，
   不再返回命令视图、不再写错误归属的审计事件、不再推进 OTA 状态机。

验证：

- 独立实例（真实服务代码 + 临时库）HTTP 端到端：任务中重启后 `task=failed(error=node_restarted)`、
  节点 `idle/allocatable=true`、事件含 `node_restart_recovery`；跨节点 result/ack 均 404、
  原命令状态不变、错误归属事件 0 条；
- 生产实例重启后实测：跨节点上报返回 404（修复前 200），命令状态未变，事件表无新增错误归属记录；
- 干净 worktree 套用 patch 后全量 **95 passed**（新增 4 个回归用例）。

限制：F1 未在真实 P4 上触发（需在任务执行中重启真实节点），验证为独立实例 HTTP 端到端 + 单元回归；
未覆盖"任务在途时取消并发重启"组合与压力场景。证据见
`evidence/redacted-restart-and-cross-node-fix.md`。
