# nuxt-m5-docs 知识库：本地维护目录误删事故与恢复 报告

## 背景

- 来源：用户发现知识库中 GitHub 文档与原理图文档不见了，指出这类内容由两个本地维护仓库提供。
- 现象：`static/zh_CN/{github,schematic,uiflow2-docs}` 对应的远端文档在本轮知识库更新后被清理。
- 目标：恢复三个目录并在不误删的前提下重新同步远端知识库，同时防止再次发生。

## 结论

- 状态：`PARTIAL`。
- 根因：`static/zh_CN/github/`、`static/zh_CN/schematic/`、`static/zh_CN/uiflow2-docs/` 被 `.gitignore`
  忽略，由本地单独维护，不随仓库检出。上一轮更新时检出中没有这些目录，脚本按“注册表有、本地无”判定为
  已删除文档，调用删除接口把它们从远端知识库移除。
- 改动范围：
  - 恢复 `static/zh_CN/{github,schematic,uiflow2-docs}`（不影响 git，目录被忽略）。
  - `tools/knowledge/incremental_update.py` 新增保护：本地维护目录缺失时跳过远端删除。
  - `tools/knowledge/README.md`、`tools/knowledge/AGENTS.md` 记录来源与运行前提。
  - `tools/knowledge/document_registry.json`、`.file_hash_cache.json` 随恢复重新同步。

## 证据

### 关键事实

- `.gitignore` 忽略 `static/zh_CN/github/`、`static/zh_CN/uiflow2-docs/`、`static/zh_CN/schematic/`。
- 事故前注册表：github 339、schematic 599、uiflow2-docs 801；事故后远端 github 路径文档为 0。
- ESP 侧因未开启 `--delete-orphans`，远端对象未被删除（github 315 / schematic 536 / uiflow2-docs 360）。

### 恢复来源

- `static/zh_CN/github/` ← `github.com/yuyun2000/M5-Git-Doc`（7 个库 + StackFlow）
  以及 `m5stack-schematics-text` 里的 `uiflow-micropython` 文档，合计 315。
- `static/zh_CN/schematic/` ← `github.com/yuyun2000/m5stack-schematics-text` 的 `zh_CN/schematic`，543。
- `static/zh_CN/uiflow2-docs/` ← `uiflow2-coder` skill 的 `docs/`（与 uiflow2 仓库生成结果一致），367。

### 执行

```text
火山结构化: 检测到 1224 个已更改(全新增) -> 成功 1224 / 失败 0
非结构化:   1 个 PDF 内容去重未登记（内容已在库）
ESP:        上传 1218 / 未变化 1882 / 远端删除 0
ESP 复跑:   上传 0 / 删除 0 / 未变化 3100（幂等）
远端 index.json 与本地一致（2857 条目）
火山 KB:    github 315 / schematic 543 / uiflow2-docs 366
```

## 验证结果

| 层级 | 状态 | 依据 |
| --- | --- | --- |
| build | PASS | 脚本语法检查通过；单元测试 15 项 14 通过（1 项既有 macOS 路径差异） |
| transport | PASS | 三个目录恢复后重新写入远端；远端 `index.json` 回读与本地一致 |
| device_response | 不适用 | 非硬件任务 |
| data_behavior | PARTIAL | 三个目录已恢复；`ax-npu-pulsar2` 24 条无来源无法恢复 |
| visual_or_physical | 不适用 | 非硬件任务 |
| delivery | PASS | 修复已推送 `nuxt-m5-docs` `master`（`418e10545`，无 PR） |

## 验证边界

- `ax-npu-pulsar2` 24 条结构化文档无法恢复：两个来源仓库均无该内容，远端已删除。
  2026-10-10 用户确认暂时不再需要，找到后再添加；本项按用户决定关闭。
- 恢复依赖本地来源仓库与 skill 文档；未验证它们在其它机器上的可重建性。
- 未清理火山 KB 中历史遗留的反斜杠 doc_name 条目。

## 风险与回滚

- 不可逆操作：上一轮已删除的 `ax-npu-pulsar2` 内容无法还原。
- 防复发保护：`incremental_update.py` 在本地维护目录缺失时跳过远端删除。
- 回滚：`git revert 418e10545` 可撤销保护与状态文件更新；远端内容可用本流程重新同步。
