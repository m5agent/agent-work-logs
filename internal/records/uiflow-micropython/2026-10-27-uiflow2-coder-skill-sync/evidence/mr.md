# 内网 MR !578

- 项目：`m5stack-uiflow-2.0-project-group/uiflow_micropython`（id 163）
- 标题：`docs: Sync the uiflow2-coder skill with latest UIFlow2 docs.`
- 来源分支：`m5agent/knowledge-base-sync-20261027` → `develop_m5things`
- 状态：`opened`；`detailed_merge_status=mergeable`；未自行合并
- 提交：`de376df5`
- 改动：7 个文件，全部位于 `tools/knowledge-base/uiflow2-coder/`
- 未修改：`docs/source`、`m5stack/`、固件与绑定层

## MR 中声明的边界

- 文档同步，不声明任何固件行为。
- 已知上游文档缺陷（OP90/OP180 缩进、`M5Led` 类名、`Mic.recordWavFile` 缺章节、
  `Widgets.Image` 参数表等）仍按上游现状生成；如需修复应另开只改 `docs/source` 的 MR。
