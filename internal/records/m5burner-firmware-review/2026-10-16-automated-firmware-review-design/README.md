# M5Burner Agent Review × Device Test Center 自动化固件审查设计

- 日期：`2026-10-16`
- 结果：`PASS`（只读设计验证）／`NOT RUN`（实机烧录）
- 工作类型：`report`
- 问题来源：用户任务（设计自动化固件审查工作流 / 可交付 Skill）
- 源码版本：测试中心 control plane `esp-flasher-by-esp32p4` @ `8bd4d4a`；Burner 侧仅经 OpenAPI 只读核对
- 环境：本机 macOS；内部测试中心控制面（端点未公开）、内部固件服务端（端点未公开）；真实设备池 5 节点

## 结论

完成了“自动化固件审查”的端到端设计与可交付 Skill 骨架，并对真实接口做了只读核对。
**只读层 PASS**：待审发现、BIN 下载 + SHA-256/大小校验、设备匹配三项均由新增的只读探针在真实服务上跑通。
**实机层 NOT RUN**：本阶段未进行任何烧录、复位、上电或结论提交。

三个关键实测发现：

1. 固件下载接口 `…/versions/{versionId}/download` 对 Agent token **返回 401**，需改用待审对象的
   `binFile.downloadUrl`（CDN 直链，匿名额 200）。
2. 实际下载的 BIN 与声明 **完全一致**：8384512 字节、sha256 `1d79fd19…323437`（两次独立复算一致）。
3. Agent Review API **没有**任务领取/租约/幂等/历史查询/证据上传；且当前待审条目标称的设备
   （Chain DualKey / Air Quality）在设备池中**无匹配 DUT**，而其 BIN 文件名指向另一款芯片。

## 关键证据

- 接口契约：`evidence/api-facts.md`（由 `/v3/api-docs` 与真实调用核对）
- 只读探针 1（发现）：`evidence/probe-pending.summary.json`
- 只读探针 2（下载校验）：`evidence/probe-verify.summary.json`
- 只读探针 3（设备匹配）：`evidence/probe-device-match.summary.json`
- 设计文档：`evidence/design.md`
- 可交付 Skill：`code-skill/firmware-review-agent/`
- 对方对接材料：`deliverable/`（人读文档 + OpenAPI 变更片段）

## 文件

- `report.md`：完整报告
- `run.json`：结构化记录
- `evidence/`：接口事实、脱敏探针输出、设计文档
- `code-skill/`：可交付 Skill（SKILL.md + references + 只读探针脚本）

## 未覆盖项

- **实机烧录 / 复位 / 上电 / 串口 / 屏幕取证：全部 NOT RUN**（设计阶段保持只读，未获授权）。
- **未提交任何审核结论**，因此 `passed=true/false` 与服务端 `afterStatus` 的实际映射仍未确认。
- 未验证多 Agent 并发下的重复提交行为（服务端无幂等能力，本地方案只能单机生效）。
