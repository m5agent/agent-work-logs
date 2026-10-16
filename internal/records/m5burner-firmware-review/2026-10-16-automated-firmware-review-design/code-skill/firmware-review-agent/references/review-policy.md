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
- `deviceNames` 为空；
- `categories` 为空；
- 封面/来源缺失（按业务要求为可选时不算不通过）。

> 判定方式建议：规则命中 → 直接拒绝；规则未命中 → 模型判定 + 记录理由与命中的文本片段摘要。
> **不确定时不要在 `passed=true` 上赌**；宁可 `passed=false` 并写明补正意见。

## 2. 实机门槛（当前强制）

- 默认 `hardware_gate = required`：没有完成真实硬件运行的条目**不得** `passed=true`。
- 策略开关 `hardware_gate`：
  - `required`（默认，fail-closed）：无匹配硬件 → `passed=false`，
    conclusion 前缀 `[无法实机验证]`；
  - `best_effort`（**需用户显式批准后才能启用**）：无匹配硬件 → 记录 `NOT RUN`，
    送人工复核，不自动放行。

## 3. 设备匹配

1. 取待审 `deviceNames[]`。
2. 与测试中心 `target.profile_name` / `target.display_name` / `target.notes` 匹配。
3. 优先级：精确型号 → 同芯片同外设的替代设备（**必须记录替代的设备与共享代码路径**）→ 无匹配。
4. 排除：`online=false`、`node_state != idle`、`allocatable=false`、
   `maintenance`、备注标记「已借出/勿分配」、`current_task_id != null`。
5. `target_state_effective=unknown` 不是离线；可对「明确要求上电/恢复」的条目使用，
   但必须先确认 `target` 身份。

> 实测现状（2026-10-16）：设备池为 matrix / corep4(借出) / sticks3 / stopwatch / 未知，
> 与待审条目声明的 Chain DualKey / Air Quality **无匹配**。因此按默认策略这些条目应为 `passed=false`。

## 4. 审批边界

| 动作 | 是否需审批 | 绑定参数 |
| --- | --- | --- |
| 读 pending / overview / nodes / serial / camera/latest | 否 | — |
| `lab.acquire_lease` | 视策略 | profile、ttl |
| `lab.run_task`（flash / reset） | **是** | node_id、artifact sha256、地址、checks、run_duration |
| `lab.capture` | 是 | node_id、分辨率 |
| `lab.repl` | 是 | node_id、code hash |
| **禁止** | — | admin、OTA、低层 commands、注册/心跳、事件写入、生产配置 |

审批通过后若任何参数变化（固件 hash、节点、地址、断言文本、时长），**必须重新审批**。

## 5. 结论文本规范（≤200 字符）

格式：`[<层级摘要>] <通过/不通过要点>；证据 <关键标记>；<限制>`

示例（通过）：`实机启动与核心功能验证通过；sha256 匹配；串口命中 UI_READY；屏幕帧已取证`

示例（不通过 · 内容）：`[内容不合规] 版本描述含违规文本；未进行实机验证`

示例（不通过 · 无设备）：`[无法实机验证] 无匹配设备(声明 <device>)；已完成内容与静态检查`

示例（不通过 · 硬件）：`[实机失败] 烧录成功但串口无启动日志(serial_expect_timeout)；已保留日志`
