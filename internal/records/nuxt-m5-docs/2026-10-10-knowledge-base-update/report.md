# nuxt-m5-docs 知识库更新 报告

## 背景

- 来源：用户指示“更新一下知识库”。上一轮已确认 `nuxt-m5-docs` 为 M5Stack 文档源码仓库，
  且知识库更新由 m5agent 负责。
- 现象或需求：仓库自上次知识库同步（2026-09-24）以来持续更新文档，需把两套知识库
  （火山结构化/非结构化、ESP 文档+索引）同步到当前 `static/zh_CN` 内容。
- 目标：在不误删、不误传的前提下，把本地文档增量同步到远端知识库，并验证收敛与一致性。

## 结论

- 状态：`PARTIAL`。
- 关键判断：
  - 仓库结构：Nuxt 2 静态站；文档原文位于 `static/{zh_CN,en,ja}/`，知识库维护工具位于
    `tools/knowledge/`。
  - 依赖：知识库脚本依赖 `oss2`、`volcengine`、`requests`、`tqdm`、`boto3`。系统 Python 由
    uv 管理（PEP 668），因此安装在仓库根 `.venv`，并把依赖固化到 `tools/knowledge/requirements.txt`。
  - 漂移根因：仓库在 2026-09-24 之后发生大量文件新增与**大小写/结构重命名**，本地文件名与
    远端缓存/注册表中的旧键不一致，导致一次性的“重命名”表现为批量新增+批量删除。
  - 去重根因：火山 KB 的 `add` 接口带 `content_dedup/auto_skip`。当同内容文档已存在时返回
    `code=0` 但 `doc_id` 为空，脚本判定为失败；先上传后删除的顺序会放大这一现象。
- 改动范围：仅数据/状态文件，未修改上游脚本逻辑。
  - 新增 `tools/knowledge/requirements.txt`（依赖固化）。
  - 更新 `tools/knowledge/.file_hash_cache.json`、`tools/knowledge/document_registry.json`
    （脚本按设计的增量状态文件），并直接提交推送到 `nuxt-m5-docs` 的 `master`，
    commit `7c0bfc3e506caa35b048eaf45f24f1c201706a30`（无 PR）。

## 证据

### 代码或配置

```text
知识库工具目录：tools/knowledge/
火山流水线：extract_md_to_csv.py -> extract_pdf-csv.py -> incremental_update.py
ESP 流水线：  update_esp.py -> upload_bucket_for_esp.py + create_index_for_esp.py
依赖：oss2==2.18.6, volcengine==1.0.228, boto3==1.43.111, tqdm==4.70.1, requests==2.34.2
运行：  cd tools/knowledge && ../../.venv/bin/python <script>
```

### 执行

- 环境：macOS 工作站；`.venv`（Python 3.13）；经本机 HTTP 代理访问外网。
- 命令与结果（均见 `evidence/`）：

ESP：
1. `../../.venv/bin/python update_esp.py` → 有效文件 1882；已上传 896；未变化 986；忽略 62；
   远端删除 0。
2. 再次运行 → 已上传 0；未变化 1882；远端删除 0。
3. 回读远端 `index.json`：271935 字节，与本地生成物 SHA256 前缀一致，1874 条目。

火山：
1. `extract_md_to_csv.py` → 扫描 1944 个 md，生成 11376 行 CSV。
2. `extract_pdf-csv.py` → 提取 466 个 PDF 链接。
3. `incremental_update.py --type structured`（首轮）→ 检测 899 变更；成功 635；失败 264；
   删除陈旧 2649。
4. 复跑 structured（第二轮）→ 264 变更全部成功；第三轮 → 0 变更（收敛）。
5. 另修复 3 个注册表指向但 KB 已不存在的文档：移除注册项后重传，全部成功。
6. `--type unstructured` → 6 个新 PDF，5 成功；余 1 个内容去重未登记；陈旧 PDF 中脚本不可管理的
   2 个按设计保留。

## 验证结果

| 层级 | 状态 | 依据 |
| --- | --- | --- |
| build | PASS | `extract_md_to_csv.py` 对 1944 个 md 全部处理成功，0 失败 |
| transport | PASS | 两套流水线均真实写入远端；回读远端 `index.json` 与本地一致 |
| device_response | 不适用 | 非硬件任务 |
| data_behavior | PARTIAL | 结构化覆盖 1944/1944；非结构化 465/466 已登记，1 个内容去重 |
| visual_or_physical | 不适用 | 非硬件任务 |
| delivery | PASS | 状态文件已提交推送 `master`（`7c0bfc3e5`，无 PR）；报告留档 |

## 验证边界

- 非结构化 1 个 PDF 未登记（KB 已含同内容文档）。未强行复用去重另一侧的 doc_id。
- ESP 远端历史孤儿未清理（安全默认保留）。火山 KB 反斜杠历史命名未清理。
- 未在 CI 环境复跑；未触发 `nuxt-m5-docs` 站点的发布流水线。
- 本记录为内部层：涉及内网服务与知识库运维，不含任何凭据、端点或桶标识。

## 风险与回滚

- 不可逆操作：火山 KB 侧删除了 2649 个陈旧结构化文档与 18 个陈旧 PDF（均为本地已不存在的
  来源）；ESP 侧未删除任何远端对象。
- 授权：用户明确要求更新知识库。
- 回滚：`nuxt-m5-docs` 工作区状态文件可用 git 恢复（`git checkout -- tools/knowledge/*.json`）；
  远端知识库内容可通过重新运行对应 `*.py` 从本地文档重建。
