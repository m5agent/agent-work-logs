# nuxt-m5-docs 源仓库更新与 12 个新品原理图描述

- 日期：`2026-10-23`
- 结果：`PASS`（12 个新品全部生成并发布；既有 facts 快照不一致为仓库既有状态）
- 工作类型：`code_change`
- 问题来源：用户指出 M5-Git-Doc 与 m5stack-schematics-text 两个本地仓库未真正更新
- 源码版本：`nuxt-m5-docs @ 61e825a2a`；两个上游仓库已通过 fork 分支提 PR（见下）
- 环境：macOS 工作站；两个源仓库各自 `.venv`；火山 + ESP 知识库

## 结论

两个"本地维护"仓库的内容不是靠 `git pull` 更新的：M5-Git-Doc 需运行 DeepWiki 抓取脚本，原理图仓库需按增量流程同步产品源、重建清单并为新品生成描述。
本次实际执行后：M5-Git-Doc 内容与库内一致（DeepWiki 侧无变化）；原理图仓库新增 12 个产品的完整描述（清单 537 → 549），并已同步进文档仓库与两套知识库。

## 关键证据

- 两个源仓库的执行与差异：`evidence/source-repos.md`
- 新品清单与发布校验：`evidence/new-products.md`

## 文件

- `report.md`：完整报告
- `run.json`：结构化记录
- `evidence/`：脱敏后的计数与校验摘要

## 上游 PR

- `yuyun2000/M5-Git-Doc#1`：https://github.com/yuyun2000/M5-Git-Doc/pull/1
  （分支 `m5agent/mcp2-compat`，1 个文件 / +20 −13，OPEN）
- `yuyun2000/m5stack-schematics-text#1`：https://github.com/yuyun2000/m5stack-schematics-text/pull/1
  （分支 `m5agent/new-schematic-descriptions-2026-10-23`，66 个文件 / +24858 −69，OPEN）

## 未覆盖项

- `M5-Git-Doc` 重新抓取后与库内逐字节一致，说明 DeepWiki 快照确实没变，不是拉取失败。
- 原理图仓库既有 537 个 facts 的 `source_sha256` 与当前 `zh_CN` 快照不一致（仓库既有状态，非本次引入），因此 `publish --all --dry-run` 会报大量缺失 asset_manifest 的失败；本次只对 12 个新品做了全流程闭环。
- 上游 424 个文件重命名 / 95 个正文变化 / 3 个原理图 URL 变化未批量同步，因为会一次性使约 500 个既有 facts 失效，需单独排期。
- `Stamp Timer Power2` 的英文页尚未发布（404），索引映射改用已验证的 zh_CN 页。
