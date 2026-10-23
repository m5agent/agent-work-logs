# 2026-10-23 知识库更新计数（脱敏）

- 采集时间：2026-10-23（Asia/Shanghai）
- 说明：不含 bucket 名、知识库 ID、端点或凭据。

## 仓库与源同步

```text
nuxt-m5-docs: 12aabc75c -> 8522a5b43 (24 commits) -> 状态提交 af739b962
M5-Git-Doc:               Already up to date (ab7a77e)
m5stack-schematics-text:  Already up to date (7ae3eab)
github/        315 md（未变）
schematic/     543 md（未变）
uiflow2-docs/  368 md（与 uiflow2-coder skill docs 逐字节一致）
```

## 火山结构化

```text
CSV: 成功处理 3194 个 markdown -> 3196 个 CSV
变更: 75（新文件 12 / 更新 63）
结果: 成功 75 / 失败 0
OSS:  temp/kb/20261023-144527/（75 个对象）
覆盖: 本地 3196 个 CSV 在 KB 中全部存在（0 缺失）
KB 结构化总数: 4343
```

## 火山非结构化（PDF）

```text
PDF 链接: 467
新增: 4 -> 成功 3 / 失败 1
失败项: IP5306 相关合并文档，KB 返回 code=0 且 doc_id 为空（内容去重，内容已在库）
删除: 4 个陈旧 PDF（含 2 个非脚本管理的按设计保留）
```

## ESP

```text
有效文件 3126 / 忽略 69
首轮: 上传 74 / 未变化 3052 / 远端删除 0
复跑: 上传 0 / 删除 0 / 未变化 3126（幂等）
索引: 扫描 3195 / 写入 2883 / 修复 UIFlow2 链接 368 / 应用已验证映射 616
      排除已知失效 8 / 排除缺少已验证映射 235
远端 index.json 与本地逐字节一致（2883 条目）
```

## OSS 布局

```text
temp/kb/
|-- 20261012-160341/
|-- 20261015-175358/
|-- 20261015-175812/
`-- 20261023-144527/     <- 本次
根目录无新增 temp_* 目录
```
