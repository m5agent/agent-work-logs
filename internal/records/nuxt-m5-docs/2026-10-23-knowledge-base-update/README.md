# nuxt-m5-docs 知识库例行更新（2026-10-23）

- 日期：`2026-10-23`
- 结果：`PARTIAL`（结构化与 ESP PASS；1 个 PDF 内容去重未登记，为既有项）
- 工作类型：`service_debug`
- 问题来源：用户要求再次更新知识库
- 源码版本：`nuxt-m5-docs @ af739b962`
- 环境：macOS 工作站；仓库根 `.venv`；阿里云 OSS + 火山知识库 + ESP 知识库

## 结论

按既定流程完成例行增量更新：拉取主仓库（24 个新提交）→ 同步两个本地只读源仓库 →
刷新 uiflow2-docs（来自 uiflow2-coder skill）→ 更新火山结构化/非结构化 → 更新 ESP → 推送状态文件。

## 关键证据

- 各阶段计数与验证：`evidence/update-counts.md`

## 文件

- `report.md`：完整报告
- `run.json`：结构化记录
- `evidence/`：脱敏后的计数与验证摘要

## 未覆盖项

- 1 个 PDF（IP5306 相关）始终因内容去重返回空 doc_id，内容已在库，属既有已知项。
- ESP 索引中 235 条 GitHub/原理图条目因缺少已验证链接映射被排除（`index_link_rules.json` 既有设计）。
- 两个 GitHub 源仓库本次无新提交，`github/`（315）与 `schematic/`（543）内容未变。
