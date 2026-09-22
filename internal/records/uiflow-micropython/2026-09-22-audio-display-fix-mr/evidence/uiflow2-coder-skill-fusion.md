# uiflow2-coder skill 双副本融合与 Skill Hub 发布（2026-09-22）

## 三份副本的初始状态

| 副本 | SKILL.md | docs | assets/examples |
| --- | --- | --- | --- |
| 仓库 `tools/knowledge-base/uiflow2-coder/` | 旧（189 行，无示例判定表/硬件增强原则） | 含本次修复的 16 个 md | 新（9/21，带 SPDX 头） |
| 本机 `~/.codex/skills/uiflow2-coder/`（Codex 实际加载） | 新（210 行，含流程说明） | 旧（修复前） | 旧（9/15） |
| Skill Hub `uiflow2-coder` | 与本机副本逐字节一致 | 旧 | 旧 |

即：**流程说明是内部分发版更新，文档与精选示例是仓库侧更新**，两边都会覆盖对方。

## 融合机制（已确认并落地）

`tools/knowledge-base/sync_uiflow2_skill.py` 默认流程正好是"融合"方向：

1. 生效 skill 的 shell（`SKILL.md`、`scripts/`）→ 仓库副本；
2. 仓库 `examples/` 中登记的精选示例 → 仓库副本 `assets/examples/`；
3. 由 `docs/source` + `m5stack/libs` 重新生成文档 → 同时写入仓库副本与生效 skill（并刷新 `file_tree.txt` 与 `BEGIN_DOC_TREE` 段）；
4. 仓库副本整体 → 生效 skill。

因此归属是：**手写流程说明/脚本以生效 skill 为准，文档与精选示例以仓库为准**；`--skip-copy-shell`
用于正在改仓库 `SKILL.md`/`scripts/` 的场景（避免被旧生效副本反向覆盖）。

macOS 上生效 skill 目录是 `~/.codex/skills/uiflow2-coder`（脚本默认的 `~/.agents/skills/...` 在本机只放了
wecom-unified），所以必须显式传 `--skill-dir`：

```bash
python3 tools/knowledge-base/sync_uiflow2_skill.py --skill-dir "$HOME/.codex/skills/uiflow2-coder"
```

已在 `tools/knowledge-base/AGENTS.md` 增加「双副本归属与融合」章节，记录上述归属、macOS 路径、
可执行位与 Hub 发布的下游边界。

## 本次同步结果

- `SKILL.md`：仓库副本吸收生效 skill 的流程更新（示例选择判定表、硬件能力到价值原则、8 步编码流程）。
- `docs/`：367 个 markdown（含本次新生成的 11 个，如 `unit/dof6|dof9|dof10|bmm350`、`stamp/*`、`module/lora1262`），
  脚本内置质量检查全部为 0（`Failed to find`、裸 `:param`、`UiFlow2 Code Block:` 等）。
- `docs/controllers/stopwatch.md`：跟随 RTC 示例回退同步为原示例。
- `scripts/`：脚本内容两侧一致，`find_doc.sh` 恢复并保留可执行位（100755）；避免 PowerShell 脚本的
  CRLF/LF 抖动（内容相同，保留仓库侧 LF）。
- 校验：`skill-creator/scripts/quick_validate.py` 对仓库副本与生效副本均输出 `Skill is valid!`；
  同步脚本自检「repo/system skill trees are byte-identical」。
- 仓库提交：`44e3786b`（分支 `m5agent/uiflow2-fixes-20260922`，已推送内网 GitLab，更新 MR !563）。

## Skill Hub 发布

```
POST <hub-url>/api/skills/upload   (multipart archive, 单顶层目录 uiflow2-coder/)
-> HTTP 201, size 2401172, fileCount 376, updatedAt 2026-09-22T02:53:22Z
GET  <hub-url>/api/skills/uiflow2-coder/download -> HTTP 200 (685,854 B)
diff -rq <readback>/uiflow2-coder tools/knowledge-base/uiflow2-coder -> 无差异
```

回读校验：Hub 包内 `SKILL.md` 含 `BEGIN_EXAMPLE_ROUTING` 段；`docs/m5ui/chart.md` 已无
`print("value changed)` 语法错误；`docs/unit/` 132 个文件。

## 备注

- 生效的 `~/.codex/skills/uiflow2-coder` 需要重启 Codex App 后才会重新加载（本次未重启验证）。
- `uiflow2-ui-designer` 未在本次范围内；如需同样处理可沿用同一套归属规则。
