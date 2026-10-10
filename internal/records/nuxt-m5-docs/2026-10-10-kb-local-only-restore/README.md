# nuxt-m5-docs 知识库：本地维护目录误删事故与恢复

- 日期：`2026-10-10`
- 结果：`PARTIAL`（github/schematic/uiflow2-docs 已恢复并加固；`ax-npu-pulsar2` 按用户决定不再恢复）
- 工作类型：`service_debug`
- 问题来源：用户发现知识库中 github 文档与原理图文档消失
- 源码版本：`nuxt-m5-docs @ 418e10545`
- 环境：macOS 工作站；仓库根 `.venv`；火山知识库与 ESP 知识库维护脚本

## 结论

上一轮知识库更新把 `static/zh_CN/{github,schematic,uiflow2-docs}` 对应的远端文档误删了。根因是这三个目录
被 `.gitignore` 忽略、由本地单独维护，而当时的检出里没有它们，脚本的“清理已删除文档”步骤据此把远端内容删除。

已从本地来源恢复全部三个目录并补传远端，同时给 `incremental_update.py` 加了防误删保护。

## 关键证据

- 事故与恢复过程：`report.md`
- 恢复前后计数对照：`evidence/before-after-counts.md`

## 文件

- `report.md`：完整报告
- `run.json`：结构化记录
- `evidence/`：脱敏后的计数与验证摘要
- `patches/`：不适用
- `code/`：不适用

## 未覆盖项

- `ax-npu-pulsar2`（24 条结构化文档）无法恢复：两个本地来源仓库均无该内容，火山知识库中已被删除。
  2026-10-10 用户确认**暂时不再需要该内容，找到后再另行添加**，本项关闭，不作为遗留问题跟踪。
- 1 个 PDF（IP5306 相关）因内容去重仍无法登记 doc_id（内容已在库）。
- ESP 索引中 235 条 GitHub/原理图条目因缺少已验证链接映射被排除（符合 `index_link_rules.json` 的既有设计）。
