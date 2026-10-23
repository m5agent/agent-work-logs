# nuxt-m5-docs 源仓库更新与 12 个新品原理图描述 报告

## 背景

- 来源：用户指出 `M5-Git-Doc` 和 `m5stack-schematics-text` 两个本机克隆"肯定没有更新"。
- 现象：两个仓库的 `git pull` 均显示 Already up to date，但内容确实滞后。
- 原因：这两个仓库的内容由本地流水线生成，不随 git 拉取更新。
  - `M5-Git-Doc`：需要运行 `get_from_deepwiki.py` 从 DeepWiki 重新抓取。
  - `m5stack-schematics-text`：需要按增量流程同步 nuxt 源文档、重建清单，并为新品生成原理图 facts。
- 目标：真正执行两套生成流程，并把新增原理图描述同步到文档仓库与知识库。

## 结论

- 状态：`PASS`（本次目标范围内）。
- 关键判断：
  - `M5-Git-Doc` 抓取脚本因 mcp 2.x API 变化与 SSE 1MB 限制无法运行，修复后 8/8 仓库成功；重新生成的内容与库内完全一致，说明 DeepWiki 侧确实没有变化。
  - 原理图仓库按 SKU 比对出 12 个新品，全部完成"抓图 → 生成 facts → 校验 → 发布"闭环，清单从 537 增至 549。
  - 12 份描述已同步回 `nuxt-m5-docs/static/zh_CN/schematic/`，并写入火山结构化知识库与 ESP 索引。
- 改动范围：
  - `M5-Git-Doc`：脚本兼容性修复（本地提交）。
  - `m5stack-schematics-text`：12 份源文档 + 12 份 facts + 12 份生成/发布产物 + 清单/导出（本地提交）。
  - `nuxt-m5-docs`：12 份原理图描述（gitignore）+ 索引映射 + 注册表/缓存。

## 证据

### 执行

```text
M5-Git-Doc:       8/8 仓库抓取成功，294 页；内容无差异
schematics:       manifest 537 -> 549（二次运行 UNCHANGED）
                  fetch 12 个产品 / 21 页原理图
                  facts 12/12 valid；publish 12/12 成功
nuxt 文档仓库:     schematic 543 -> 555 md，与源仓库逐字节一致
火山结构化:        12/12 成功（OSS: temp/kb/20261023-152501/）
ESP:              首轮上传 12，复跑幂等；索引 2883 -> 2895
                  远端 index.json 与本地逐字节一致
```

### 验证

- 12 份 facts 全部 `valid=true`。
- 源仓库单元测试 22 项全部通过。
- 12 个原理图描述链接中 11 个 en 页面返回 200，1 个（Stamp Timer Power2）改用已验证的 zh_CN 页面。

## 验证结果

| 层级 | 状态 | 依据 |
| --- | --- | --- |
| build | PASS | 22 项单元测试通过；facts schema 校验 12/12 |
| transport | PASS | 原理图下载、Markdown 发布、火山与 ESP 写入均实跑 |
| device_response | 不适用 | 非硬件任务 |
| data_behavior | PASS | 清单 549、索引 2895、远端与本地逐字节一致 |
| visual_or_physical | 不适用 | 非硬件任务 |
| delivery | PASS | 文档仓库已推送 `61e825a2a`；两个上游仓库已提 PR（`M5-Git-Doc#1`、`m5stack-schematics-text#1`） |

## 验证边界

- 既有 537 个 facts 与当前源快照不一致属仓库既有状态，本次未批量重建。
- 上游 424 个重命名、95 个正文变化、3 个原理图 URL 变化未同步，避免一次性使约 500 个 facts 失效。
- `Stamp Timer Power2` 英文页尚未发布，映射暂用 zh_CN 页。

## 风险与回滚

- 风险：低。未删除任何既有内容；两个源仓库未推送远程。
- 回滚：`git revert 61e825a2a` 可撤销文档仓库的索引/注册表变更；两个源仓库可 `git reset --hard HEAD~1`。
