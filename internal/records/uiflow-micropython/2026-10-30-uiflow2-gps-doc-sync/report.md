# UIFlow2 知识库与 GPS API 文档同步报告

## 背景

- 来源：用户要求更新知识库。
- 目标：拉取最新 UIFlow2 文档源，重新生成 `uiflow2-coder`，同步仓库副本、本机 Skill、内部
  Skill Hub 和 `nuxt-m5-docs`，并增量更新火山与 ESP 知识库。
- 约束：只提交 Skill/文档变化；使用个人 fork 和 upstream MR；不修改现有凭据，不自行合并 MR。

## 结论

上游 `develop_m5things` 当前为 `509a67aa`。重新生成后只有 3 个 Markdown 文件变化，
对应 `a163aa28` 将 GPS 航向方法 `get_corse_over_ground` 更正为 `get_course_over_ground`：

- `docs/base/atom_gps.md`
- `docs/module/gpsv2.md`
- `docs/unit/gps_v11.md`

`atom_gps.md` 同时保留兼容旧名称的章节，并新增正确名称及示例。生成结果通过 19 项质量检查，
仓库副本与 `.codex/skills/uiflow2-coder` 逐字节一致。

变更提交为 `82ed042e docs: Sync UIFlow2 GPS API documentation.`，已推送到个人 fork 分支
`m5agent/knowledge-base-sync-20261030`。MR `!585` 的 source project 为个人 fork，target 为
upstream `develop_m5things`，状态为 `opened` / `mergeable`。

## 改动范围

- 内网 `uiflow_micropython`：仅 `tools/knowledge-base/uiflow2-coder/docs/` 下 3 个生成文档。
- 本机：同步 `uiflow2-coder` 与 `uiflow2-ui-designer` 两个生效 Skill。
- 内部 Skill Hub：更新 `uiflow2-coder` 发布包。
- `nuxt-m5-docs`：刷新本地维护的 `static/zh_CN/uiflow2-docs/`，并提交知识库增量状态。
- 火山与 ESP 知识库：按增量脚本更新，不删除远端孤儿对象。

## 执行与证据

### 文档生成

使用仓库现有同步脚本，显式指定本机 Skill 目录并保留仓库 `SKILL.md` 壳：

```text
sync_uiflow2_skill.py --skill-dir <codex-skills>/uiflow2-coder --skip-copy-shell
```

结果：376 篇 Markdown、仓库/系统副本字节一致、全部质量计数器为 0。

### 火山知识库

先转换 3,217 篇源 Markdown，再执行结构化增量 dry-run，确认 141 个条目待更新。实际更新
141/141 成功，随后再次 dry-run 为 0 个变化。

### ESP 知识库

首次更新上传 141 个文件，本地有效文件 3,148 个、未变化 3,007 个、忽略 69 个；随后重建并上传
索引。第二次更新上传 0、未变化 3,148、远端删除 0，说明增量状态已收敛。

### Skill Hub

发布包为单顶层目录 `uiflow2-coder/`。上传返回 `HTTP 201`，文件数保持 385，包体从
2,555,425 B 增至 2,555,458 B。下载回读包为 713,817 B，与仓库副本递归 diff 无差异；
`SKILL.md` SHA-256 前后均为 `03f37afd4a8b7ec357ddfa36d11da0fac9fba1e3c7d714a8edf65db87413efe1`。

### nuxt-m5-docs

覆盖前备份为 `2026-10-30-uiflow2-docs-before-refresh.zip`（701,906 B）。刷新后目标目录为
376 篇 Markdown，与新 Skill `docs/` 递归一致。知识库状态提交 `5ff5afc03` 已推送 `master`。

## 验证结果

| 层级 | 状态 | 依据 |
| --- | --- | --- |
| build | PASS | 文档生成、质量计数、Python 脚本编译与 Skill 结构校验通过 |
| transport | NOT RUN | 本轮未涉及设备通信 |
| device_response | NOT RUN | 本轮未调用硬件或虚拟设备 |
| data_behavior | NOT RUN | 未验证 GPS API 的运行时返回 |
| visual_or_physical | NOT RUN | 未执行屏幕或物理外设验证 |
| delivery | PASS | fork 分支、两套知识库、Skill Hub 和 nuxt 副本均已回读确认 |

## 验证边界

本轮验收目标是文档和分发链，不是 GPS 功能行为。API 名称来自上游提交 `a163aa28`；没有在
真实设备或项目批准的虚拟设备上调用该方法。若需要声明运行时可用性，应补做导入、NMEA 航向
解析和返回值验证。

## 风险与回滚

- Git 文档变化位于独立 fork 分支，关闭 MR 即可撤销交付，不影响 upstream。
- `nuxt-m5-docs` 本地维护目录可用上述 ZIP 备份恢复。
- Skill Hub 保留历史版本，可通过其备份机制回滚。
- 火山知识库更新会替换对应文档版本；`document_registry.json` 记录每个更新的 `doc_id`。
- ESP 更新未删除远端孤儿对象，第二次运行为 0 上传、0 删除。
