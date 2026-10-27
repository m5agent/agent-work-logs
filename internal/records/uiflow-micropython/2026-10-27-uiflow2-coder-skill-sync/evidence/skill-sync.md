# uiflow2-coder skill 文档同步（2026-10-27）

- 基线：`develop_m5things` @ `c57f865d`（拉取前本地分支基于旧提交，仓库副本 367 篇）
- 生效副本：`~/.codex/skills/uiflow2-coder`（同步前 368 篇，与 develop 的仓库副本逐字节一致）
- 命令：`python3 tools/knowledge-base/sync_uiflow2_skill.py --skill-dir "$HOME/.codex/skills/uiflow2-coder"`

## 文档差异（同步前后 SHA-256 清单比对）

```
before : 368 Markdown
after  : 373 Markdown
added  : 5
removed: 0
changed: 0
```

新增：

```
controllers/cores3.md
controllers/paperdiy.md
controllers/tab5.md
unit/encoder4_motor_driver.md
unit/encoder_motor_driver.md
```

修改的只有两个索引：`SKILL.md`（`BEGIN_DOC_TREE` 段）与 `file_tree.txt`；
手写流程段（示例判定表、硬件增强原则、编码流程）未变。

## 校验

```
$ python3 tools/knowledge-base/sync_uiflow2_skill.py --skill-dir <codex skill dir>
...
Validated repo/system skill trees are byte-identical.

Quality uiflow2-coder: <19 项指标，全部 0 hits>
```

- `skill-creator/scripts/quick_validate.py` 对仓库副本与生效副本均输出 `Skill is valid!`
- 新增 5 篇文档中的 6 个 Python 代码块 `compile()` 通过（0 语法错误）
- `scripts/find_doc.sh` 可执行位 100755；PowerShell 脚本保持 LF（无 CRLF 假 diff）

## Git

- 分支：`m5agent/knowledge-base-sync-20261027`
- 提交：`de376df5`（`docs: Sync the uiflow2-coder skill with latest UIFlow2 docs.`，含 Signed-off-by）
- 改动面：7 个文件（5 新增 + `SKILL.md` + `file_tree.txt`），全部在 `tools/knowledge-base/uiflow2-coder/`
