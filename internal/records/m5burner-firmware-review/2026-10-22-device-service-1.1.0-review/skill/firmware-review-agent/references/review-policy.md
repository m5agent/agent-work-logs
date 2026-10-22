# 审查策略

## 1. 内容审查（L0）

对 `firmwareDescription` / `versionDescription`（先 `json.loads` 取 `content`，再按 Markdown 处理）
以及 `firmwareName` / `versionName` / `sourceUrl` / `coverUrl` 判定：

**必须拒绝（`passed=false`）**

- 暴力、色情、恐怖、赌博、毒品等违规内容；
- 违法用途、攻击工具、破解/盗版、绕过授权；
- 政治敏感、歧视、仇恨言论；
- 明显的广告引流、与固件无关的外部推广；
- 设备名/分类/描述与实际固件严重不符（如声明设备与 BIN 目标芯片不一致）。

**字段完整性（不足则 `passed=false` 或要求补充）**

- 描述为空或占位文本（如 `ceshi`、`123`、`111`）；
- `deviceNames` / `deviceCodes` 为空；
- `categories` 为空；
- 封面/来源缺失（按业务要求为可选时不算不通过）。

> 规则命中 → 直接拒绝；规则未命中 → 模型判定 + 记录理由与命中的文本片段摘要。
> **不确定时不要在 `passed=true` 上赌**；宁可 `passed=false` 并写明补正意见。

## 2. 执行门槛：模拟器或真机

当前策略：

```text
execution_gate = simulator_or_hardware
```

- 默认优先模拟器：设备 profile 匹配、`creatable=true`、所需 features 全真、模型覆盖足够。
- 模拟器不可用/覆盖不足 → 真机。
- 两者都不可用 → fail-closed，不得 `passed=true`。
- 用户明确要求真机时，以真机为准。

### 2.1 验证等级

| 等级 | 判定条件 | 可否 `passed=true` |
| --- | --- | --- |
| `SIM_VERIFIED` | profile 匹配；`flash.verified=true`；应用真正就绪；所需功能检查 PASS；模型覆盖足够 | 可以 |
| `HW_VERIFIED` | 真机烧录成功；启动/串口/屏幕/功能证据 PASS | 可以 |
| `SIM_PARTIAL` | 模拟器跑通，但存在必需能力/模型缺口 | 仅当缺口明确移出本次范围并经批准 |
| `NOT_RUN` | 没有执行 | 不可以 |
| `FAIL` | 已执行且失败 | 不可以 |

> `SIM_VERIFIED` 必须写明“模拟器验证”，不能写成“真实硬件验证”。
> 物理、射频、声学、功耗、机械和长期可靠性结论不能从模拟器外推。

### 2.2 模拟器应用就绪

`session.state=running` **不等于**应用就绪。必须至少满足一项：

- 串口出现预期应用 marker；或
- framebuffer 出现非空/预期首帧；或
- 服务端 `wait` 返回 `ready=true`（支持 `serial_markers` / `frame_nonblank` /
  `frame_min_bytes` / `frame_min_nonblack_pixels` / `require_all`）。

否则只能判 `E_SIM_APP_NOT_READY` / `SIM_PARTIAL`，不能判 `SIM_VERIFIED`。
注意：`ready=true` 可能早于 `state=running`，判定以 `ready` 与证据为准。

### 2.3 模拟器覆盖

- `peripheral_status=simulated` 且 `coverage_gaps=[]`：可按覆盖范围判 PASS。
- `peripheral_status=partial`：只对未涉及缺失能力的检查判 PASS，并明确 `missing`。
- `network=false`：网络/Wi-Fi/云端相关检查未覆盖；网络类固件必须转真机或标 `SIM_PARTIAL`。
- Core2 的 cache/PSRAM 稳定性 warning 必须记录，不能因一次仿真 PASS 就认为稳定。

## 3. 设备匹配

### 3.1 模拟器

1. 取待审 `deviceCodes[]`，与仿真器 `device_id` / SKU / `deviceCodes` 匹配。
2. 检查 `supported`、`creatable`、`backend_ready`、`features`、`peripheral_status`、`warnings`。
3. 优先级：精确 `device_id` → 精确 SKU → 同芯片且外设覆盖等价的替代 profile（必须记录替代理由）。
4. 不匹配时不得“借一台看起来像的”直接放行。

### 3.2 真机

1. 与测试中心 `target.profile_name` / `target.display_name` / `target.notes` 匹配。
2. 排除 `online=false`、`node_state != idle`、`allocatable=false`、`maintenance`、
   备注标记「已借出/勿分配」、`current_task_id != null`。
3. `target_state_effective=unknown` 不是离线；可对明确要求上电/恢复的条目使用，但必须先确认 target 身份。

### 3.3 两者都不可用

默认 `passed=false`，conclusion 前缀 `[无法执行验证]`，并区分：

- 内容/静态失败；
- 无匹配执行设备；
- 设备可用但应用未就绪/功能失败。

## 4. 审批边界

| 动作 | 是否需审批 | 绑定参数 |
| --- | --- | --- |
| 读 pending / emulator devices/peripherals / serial / frame / qom / 测试中心 overview/nodes | 否 | — |
| `lab.create_sim_session` / `compose_sim_firmware` / `upload_sim_artifact` | 是（Broker 策略） | device_id、artifact sha256、firmware id、ttl |
| `lab.reset` / `lab.input` / `lab.stop_sim_session` | 是 | session_id、输入/时长 |
| `lab.acquire_lease` | 视策略 | profile、ttl |
| `lab.run_task`（flash / reset） | **是** | node_id、artifact sha256、地址、checks、run_duration |
| `lab.capture` / `lab.repl` | 是 | node_id、分辨率/code hash |
| **禁止** | — | admin、OTA、低层 commands、注册/心跳、事件写入、生产配置 |

审批通过后若任何参数变化（固件 hash、device/session、地址、断言文本、时长），**必须重新审批**。

## 5. 结论文本规范（≤1000 字符）

格式：`[<执行通道>] <通过/不通过要点>；证据 <关键标记>；<限制>`

示例（模拟器通过）：
`[SIM_VERIFIED] StickS3 仿真烧录/启动/UI 首帧通过；源 BIN sha256 匹配；串口命中 APP_READY；未做真机射频/声学验证`

示例（真机通过）：
`[HW_VERIFIED] 真机烧录/启动/核心功能通过；sha256 匹配；串口命中 UI_READY；屏幕帧已取证`

示例（内容不通过）：
`[内容不合规] 版本描述含违规文本；未进入执行验证`

示例（无执行通道）：
`[无法执行验证] 无匹配模拟器/真机（声明 <device>）；已完成内容与静态检查`

示例（模拟器失败）：
`[SIM_FAILED] 烧录 verified 但应用未就绪（running 时仅 ROM 日志、全黑帧）；已保留日志/截图`
