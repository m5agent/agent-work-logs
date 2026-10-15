# 完整报告：知识库更新（火山 + ESP）

## 1. 任务与授权

用户给定的固定流程：

1. 拉取最新的仓库；
2. 更新 github 原理图仓库（即 `static/zh_CN/github/`、`static/zh_CN/schematic/` 两个本地维护输入目录）；
3. 更新知识库（火山）与 ESP 知识库；
4. 推送修改。

权威说明为仓库内 `tools/knowledge/README.md` 与 `tools/knowledge/AGENTS.md`；两份来源 GitHub 仓库只读拉取，不推送。

## 2. 执行前的实际状态

| 仓库 | 分支 | HEAD（执行前） | 工作区 |
| --- | --- | --- | --- |
| `nuxt-m5-docs` | master | `5a61ce02c` | 干净 |
| `M5-Git-Doc`（只读来源） | main | `ab7a77e` | 干净 |
| `m5stack-schematics-text`（只读来源） | main | `7ae3eab` | 干净 |

本地维护输入目录：`github/` 315 篇（StackFlow 52 + arduino 242 + uiflow-micropython 21）、`schematic/` 543 篇、`uiflow2-docs/` 368 篇（当日早些时候刚从 skill 同步）。

## 3. 执行过程

### 3.1 拉取仓库

```
git -C nuxt-m5-docs pull --ff-only          # 5a61ce02c -> 9530d9617（7 个提交 / 175 个文件）
git -C m5stack-schematics-text pull --ff-only   # Already up to date.
git -C M5-Git-Doc pull --ff-only                # Already up to date.
```

拉入内容以三语 arduino 教程与 core 页面为主，另有 `uiflow2/toughc5/program.md`、`unit/Unit_Laser_RX.md`、`unit/Unit_PaHub_v2.0|v2.1.md` 等。

### 3.2 更新 github / 原理图输入目录

用 `rsync -an --delete --itemize-changes` 对每个来源逐一比对：

| 目标目录 | 来源 | 差异 |
| --- | --- | --- |
| `github/arduino/{M5CardPuter,M5GFX,M5Stack,M5Unified,M5Unit-ENV,M5UnitUnified,StackChan}` | `M5-Git-Doc/<同名目录>` | 7 个目录均 0 |
| `github/StackFlow/` | `M5-Git-Doc/StackFlow/` | 0 |
| `github/uiflow-micropython/` | `m5stack-schematics-text/zh_CN/github/uiflow-micropython/` | 0 |
| `schematic/` | `m5stack-schematics-text/zh_CN/schematic/` | 0 |
| `uiflow2-docs/` | `~/.codex/skills/uiflow2-coder/docs/` | 0 |

即两个来源仓库本轮无更新，输入目录已是最新，无需复制；同时确认 `uiflow2-docs/` 与 skill 文档继续保持一致。

### 3.3 火山知识库

结构化：`extract_md_to_csv.py` → `incremental_update.py --type structured`。

- 扫描 3184 篇 Markdown，3183 篇生成 CSV（1 个空文件跳过），共计 31978 行 CSV。
- 增量集 72 个文件；首轮 40 成功、32 失败（接口返回空 `doc_id`），按脚本的失败保留策略重跑，**32/32 成功**，`--dry-run` 复查 **0 个变更**。
- 注册表 3184 条全部带有效 `doc_id`。

非结构化：`extract_pdf-csv.py` → `incremental_update.py --type unstructured`。

- 提取 466 个 PDF 链接；新增 1 个上传失败（两次均为上传超时）。
- 失败项上游为 `raw.githubusercontent.com` 上的原理图 PDF，KB 侧取不到；该文档的中文版（OSS 地址）已在库中。

### 3.4 ESP 知识库

`update_esp.py` 首轮：有效文件 3115，上传 72（新增 + 修改），未变化 3043，删除 0；随后重新生成并上传根目录 `index.json`。

复跑同一命令：上传 0、未变化 3115、远程删除 0；直接从 bucket 取回 `index.json` 与本地生成物比对，SHA-256 与字节数完全一致。

### 3.5 推送

```
chore(knowledge): sync Huoshan and ESP state after doc refresh   12aabc75c
git push origin master   9530d9617..12aabc75c
```

提交仅含两个状态文件：`tools/knowledge/document_registry.json`、`tools/knowledge/.file_hash_cache.json`。中间产物（`output_csv/`、`pdf_links.csv`、`index.json` 等）按 `.gitignore` 不提交，`index_link_rules.json` 本轮无变化。

## 4. 未覆盖项与风险

- **1 个 PDF 未登记**：`IIC_IP5306_REG_V1.4.pdf`（`raw.githubusercontent.com` 地址）两次上传均超时；`m5stack.oss-cn-shenzhen.aliyuncs.com` 上不存在同名的英文版（返回 404），只有中文版 `_cn` 且已在库。要彻底解决需要替换链接来源或调整脚本超时，本轮未做。
- **未在对话侧抽检检索效果**：只验证导入与幂等收敛。
- **远端孤儿文档保留**：两个脚本默认不删远端孤儿，历史遗留文档继续保留，未做清理（与既定安全默认一致）。
- **索引映射提示**：`链接规则中有 1 个映射未命中本地文件`，以及部分 GitHub/原理图条目缺少已验证映射而不写入索引——均为既有设计行为，本轮未改规则。
- **凭证卫生（建议项）**：`tools/knowledge/` 的上传脚本内联了 OSS / 火山 / S3 的 AccessKey；`document_registry.json` 中保存的 OSS 预签名 URL 也包含 `OSSAccessKeyId`。仓库为内网 GitLab，但仍建议后续迁移到环境变量或密钥管理，并轮换已暴露的密钥。
- **与前序任务的关系**：本日早些时候已把 `uiflow2-docs/` 刷新为与 `uiflow2-coder` skill 一致；该次刷新会带入 skill 侧的内容变化（其中约 10 篇相对 9 月 22 日版本为回退，原因见 `internal/records/uiflow-micropython/2026-10-15-mr-close-and-uiflow2-skill-sync/`），本轮知识库上传如实反映了该状态。

## 5. 回滚

- 知识库侧：结构化文档可用注册表中的 `doc_id` 重新上传；本轮未做批量删除，回滚风险低。
- 仓库侧：`git revert 12aabc75c` 可回退状态文件；如需回到上传前状态，可从该提交的父提交 `9530d9617` 取回两个状态文件。
- 非结构化：本轮没有成功新增任何条目，无需回滚。
