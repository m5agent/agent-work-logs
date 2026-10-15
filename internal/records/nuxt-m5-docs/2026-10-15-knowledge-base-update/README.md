# 知识库更新（火山结构化/非结构化 + ESP）

- 日期：`2026-10-15`
- 结果：`PARTIAL`（结构化与 ESP 全部收敛；非结构化 466 个 PDF 链接中 465 个已登记，1 个上游 URL 超时）
- 工作类型：`service_debug`
- 问题来源：用户要求按固定流程更新知识库：拉取最新仓库 → 更新 github/原理图输入目录 → 更新火山与 ESP 知识库 → 推送修改
- 源码版本：`nuxt-m5-docs @ 12aabc75c`（更新前 `5a61ce02c`）；来源仓库 `M5-Git-Doc @ ab7a77e`、`m5stack-schematics-text @ 7ae3eab`
- 环境：macOS 工作站；仓库根 `.venv`（Python 3.13）；本地代理用于 S3/OSS 出口

## 结论

1. **仓库拉取**：`nuxt-m5-docs` 拉入 7 个新提交（175 个文件，主要是 arduino/core 三语教程与 `uiflow2/toughc5/program.md`）；两个来源仓库已是最新，无需拉取。
2. **输入目录核对**：`github/`（M5-Git-Doc 7 个库 242 篇 + StackFlow 52 篇 + uiflow-micropython 21 篇）、`schematic/`（543 篇）、`uiflow2-docs/`（368 篇）与各自来源逐项比对**均为 0 差异**，本轮无需再复制。
3. **火山结构化**：3184 篇 Markdown → 3183 个 CSV（1 个空文件跳过、0 失败）；增量检测到 72 个变更，首轮 40 成功 / 32 因接口返回空 `doc_id` 失败，重跑后 **32/32 成功**，`--dry-run` 复查 **0 个变更**；注册表 3184 条全部带 `doc_id`。
4. **火山非结构化**：466 个 PDF 链接，新登记 1 个失败（上传超时，上游为 `raw.githubusercontent.com` 地址，KB 侧取不到）；**465/466 已登记**，同一文档的中文版已在库中。属已知残留项。
5. **ESP 知识库**：首轮上传 72 个文档（有效文件 3115，未变化 3043，删除 0），重新生成并上传 `index.json`；二次运行 **上传 0 / 未变化 3115 / 删除 0**，远端 `index.json` 与本地 **逐字节一致**（SHA-256 相同）。
6. **推送**：状态文件提交 `12aabc75c` 并推送到内网 `origin/master`。

## 关键证据

- 火山结构化/非结构化统计与失败重跑：`evidence/huoshan-sync.md`
- ESP 上传、索引一致性与收敛复跑：`evidence/esp-sync.md`
- 完整报告：`report.md`

## 文件

- `report.md`：完整报告
- `run.json`：结构化记录
- `evidence/`：脚本输出摘录与校验结果
- `patches/`：不适用（未改动脚本）
- `code/`：不适用

## 未覆盖项

- **1 个 PDF 未登记**：`IIC_IP5306_REG_V1.4.pdf`（上游 `raw.githubusercontent.com` 地址）两次上传均超时；OSS 上只有中文版 `_cn`，且该中文版已在库（`pdf_1787803970_29`）。属已知残留，未改脚本超时或替换 URL。
- **未执行远端删除**：`update_esp.py` 与 `incremental_update.py` 均使用默认保守策略（ESP 不删孤儿、非脚本管理的 PDF 保留），因此远端历史孤儿文档继续保留。
- **未验证知识库问答效果**：只验证了文档/索引导入与幂等收敛，未在对话侧抽检检索结果。
- **凭证卫生问题（发现项，未处理）**：`tools/knowledge/` 下的上传脚本内联了 OSS/火山/S3 的 AccessKey，`document_registry.json` 中保存的 OSS 预签名 URL 也带 `OSSAccessKeyId`。本轮未改动，建议后续迁移到环境变量或密钥管理。
