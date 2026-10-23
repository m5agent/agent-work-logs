# nuxt-m5-docs 知识库例行更新（2026-10-23） 报告

## 背景

- 来源：用户要求隔多日后再次更新知识库。
- 目标：把 `nuxt-m5-docs` 当前文档同步到火山知识库与 ESP 知识库，并保持既有安全约束与 OSS 目录规范。

## 结论

- 状态：`PARTIAL`（仅剩既有的 1 个 PDF 内容去重项）。
- 关键判断：
  - 主仓库较上次更新新增 24 个提交（含 Unit_DoF6/9/10/BMM350、PaperDIY、Module USB v1.2、3D 文件等）。
  - 两个本地只读源仓库无新提交，`github/` 与 `schematic/` 内容未变。
  - `uiflow2-docs` 已与 `uiflow2-coder` skill 的 368 篇文档保持一致。
- 改动范围：仅刷新 `tools/knowledge/` 下两个状态文件（注册表、ESP 哈希缓存）。

## 证据

### 执行

```text
extract_md_to_csv.py                 -> 3196 CSV
incremental_update.py --type structured   -> 75/75 成功
extract_pdf-csv.py                   -> 467 PDF 链接
incremental_update.py --type unstructured -> 3/4 成功（1 个内容去重）
update_esp.py（两遍）                -> 上传 74，复跑幂等
```

### 验证

- 火山 KB：本地 3196 个 CSV 全部可对应，0 缺失。
- ESP：远端 `index.json` 与本地逐字节一致（2883 条目）。
- OSS：本次 75 个临时对象位于 `temp/kb/20261023-144527/`，根目录未新增 `temp_*`。

## 验证结果

| 层级 | 状态 | 依据 |
| --- | --- | --- |
| build | PASS | `extract_md_to_csv.py` 处理 3194 个 markdown，0 失败 |
| transport | PASS | 火山与 ESP 均真实写入远端并回读校验 |
| device_response | 不适用 | 非硬件任务 |
| data_behavior | PARTIAL | 结构化 3196/3196 覆盖；非结构化 466/467 登记（1 个内容去重） |
| visual_or_physical | 不适用 | 非硬件任务 |
| delivery | PASS | 状态文件已推送 `master`（`af739b962`，无 PR） |

## 验证边界

- 1 个 PDF 未登记：KB 已含同内容文档，去重返回空 doc_id；未强行复用其它文档的 doc_id。
- ESP 235 条缺映射条目按既有规则排除，未新增映射。
- 未触发站点发布流水线的端到端验证（纯 `tools/**` + 状态文件变更）。

## 风险与回滚

- 风险：低。本次无删除本地维护目录，未触发误删保护。
- 回滚：`git revert af739b962` 可撤销状态文件；远端知识库可用同一流程重新同步。
