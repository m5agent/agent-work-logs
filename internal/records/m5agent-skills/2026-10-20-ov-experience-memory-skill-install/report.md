# `ov-experience-memory` 经验 Skill 安装报告

## 背景

- 来源：用户提供官方安装说明，要求为 Codex 安装 OpenViking 的 `ov-experience-memory` 经验 Skill。
- 官方命令：`npx skills add https://github.com/volcengine/OpenViking/tree/main/examples/skills/ov-experience-memory`
- 已知约束：Codex 从 `~/.codex/skills` 加载；`npx skills` 默认落到 `~/.agents/skills`，需补一份到 Codex 目录。

## 结论

- 状态：`PASS`
- 官方命令可正确识别 Codex 并进入非交互模式，但**卡在克隆 OpenViking 整仓库**（约 5 分钟未完成），已人工取消。
- 改用 **GitHub Contents API** 只取目标目录，成功安装：
  - `~/.agents/skills/ov-experience-memory/SKILL.md`
  - `~/.codex/skills/ov-experience-memory/SKILL.md`
- 两处内容一致，且与插件自带 0.10.10 版本**逐字节相同**；技能自包含（仅 `SKILL.md`）。

## 证据

```text
远端目录：仅 SKILL.md（6891 B）
本地落点：~/.agents/skills/... 6891 B；~/.codex/skills/... 6891 B（diff 一致）
插件对比：~/.codex/plugins/cache/openviking/openviking-memory/0.10.10/skills/ov-experience-memory/SKILL.md 完全相同
结构：136 行，7 个小节；无 references/scripts/assets 依赖
```

### 安装过程

1. `npx skills add <url>` → 检测到 `codex`，非交互安装；"Cloning repository…" 卡住约 5 分钟 → 取消。
2. 网络排查：直连 GitHub 200（约 3.7s），代理 7890 反而超时 → 非代理问题，判断为整仓克隆耗时。
3. 改用 GitHub Contents API 列出目录（仅 1 文件）→ 下载 `SKILL.md` → 写入 `~/.agents/skills` → 复制到 `~/.codex/skills`。
4. 校验两处与插件版本一致。

## 验证结果

| 层级 | 状态 | 依据 |
| --- | --- | --- |
| build | `PASS` | 文件完整落盘，front matter 合法（name/description） |
| transport | `PASS` | GitHub Contents API 与 raw 下载均成功 |
| device_response | `NOT RUN` | 纯指令型技能，无运行时接口 |
| data_behavior | `PASS` | 两处落点与插件版本逐字节一致 |
| visual_or_physical | `NOT RUN` | 不涉及 |
| review | `PASS` | 已确认无配套文件依赖、无脚本 |
| delivery | `PASS` | 已安装到 Codex 全局目录；本条记录已提交并推送 |

## 验证边界

1. **未重启验证加载**：需重启 Codex App 才会注入会话技能列表。
2. **未走完 npx 流程**：`~/.agents/.skill-lock.json` 无该条目，后续 `npx skills update` 不会管理它。
3. **未做功能实测**：该技能是纯指令型，未在真实任务中触发。
4. **未固定 commit**：取 `main` 快照，未记录 commit SHA。

## 风险与回滚

- 不可逆操作：无。
- 影响面：新增一个全局技能（内容与插件自带版本相同）。
- 回滚：删除 `~/.agents/skills/ov-experience-memory` 与 `~/.codex/skills/ov-experience-memory` 即可。
- 数据边界：本记录不含凭据与内网信息。
