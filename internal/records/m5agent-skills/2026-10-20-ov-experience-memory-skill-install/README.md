# 安装 `ov-experience-memory` 经验 Skill（Codex 全局）

- 日期：`2026-10-20`
- 结果：`PASS`（已安装到 Codex 全局技能目录，内容与插件自带版本逐字节一致）
- 工作类型：`infra_baseline`
- 问题来源：用户提供官方安装说明，要求为 Agent 安装 `ov-experience-memory` 经验 Skill
- 来源：`https://github.com/volcengine/OpenViking/tree/main/examples/skills/ov-experience-memory`
- 环境：Apple Silicon 工作站；`npx skills` 1.5.18；Codex 全局技能目录 `~/.codex/skills`

## 结论

官方命令 `npx skills add <url>` 能正确识别 Codex 并进入非交互安装，但**卡在 "Cloning repository…" 约 5 分钟**（OpenViking 仓库较大，克隆未完成）。
改用 **GitHub Contents API** 只取该 skill 目录，成功下载 `SKILL.md`（6891 B）并安装到两处：

- `~/.agents/skills/ov-experience-memory/`（`npx skills` 的标准落点）
- `~/.codex/skills/ov-experience-memory/`（Codex 实际加载路径；规避已知落点陷阱）

安装内容与 OpenViking 插件自带的 0.10.10 版本 **逐字节一致**；该技能自包含（仅 1 个 `SKILL.md`，无配套脚本或引用文件）。

## 关键证据

- 远端目录：仅 `SKILL.md`（6891 B）。
- 本地两处落点文件大小一致（6891 B），`diff` 无差异。
- 与 `~/.codex/plugins/cache/openviking/openviking-memory/0.10.10/skills/ov-experience-memory/SKILL.md` **完全相同**。
- front matter：`name: ov-experience-memory`，描述覆盖"执行型任务前检索经验记忆"。
- 正文 136 行，7 个小节；无 `references/`、`scripts/`、`assets/` 依赖。

## 文件

- `report.md`：完整报告（安装路径、受阻与绕行、验证、边界）
- `run.json`：机器可读记录
- `evidence/install-verification.txt`：安装与一致性校验明细

## 未覆盖项

- **未重启验证加载**：Codex 需重启才会把新增技能注入会话。
- **未经 `npx skills` 正常路径完成**：克隆卡住后改用 API 直取，因此 `~/.agents/.skill-lock.json` **没有该技能条目**，后续 `npx skills update` 不会管理它。
- **未做功能实测**：该技能是纯指令型（无脚本），未在实际任务中触发验证。
- **未验证上游后续版本**：本次取 `main` 分支快照，未记录 commit SHA。
