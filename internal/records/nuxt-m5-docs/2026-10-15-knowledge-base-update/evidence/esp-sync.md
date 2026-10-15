# 证据：ESP 知识库更新与索引一致性

采集时间：2026-10-15（UTC+8 下午）。命令：`python update_esp.py`（工作目录 `tools/knowledge`，`nuxt-m5-docs/.venv`）。

## 1. 首轮运行

```
正在上传 (新文件): arduino/paperdiy/button.md
正在上传 (已修改): arduino/m5atoms3/program.md
...
正在上传 (已修改): uiflow2-docs/widgets/image.md
正在上传 (已修改): unit/Unit_PaHub_v2.1.md

本地文件处理完成:
  - 有效文件总数: 3115
  - 已上传文件: 72
  - 未变化文件: 3043
```

随后脚本重新生成并上传根目录索引：

```
已上传 .../tools/knowledge/index.json 到 s3://data-for-esp-ai/index.json
```

索引生成阶段的两类提示（既有行为）：

- `命中忽略关键词: 69`（命中忽略词的文件不上传）。
- `缺少已验证映射的条目示例: ...`（GitHub/原理图条目缺少 `index_link_rules.json` 中已验证映射时不写入索引，避免 404 链接）；另有 `链接规则中有 1 个映射未命中本地文件`。

## 2. 收敛复跑（同一命令）

```
本地文件处理完成:
  - 有效文件总数: 3115
  - 已上传文件: 0
  - 未变化文件: 3115
删除的远程文件数: 0
```

## 3. 远端索引一致性

直接读取 ESP S3 bucket 根目录 `index.json` 与本地生成的 `index.json` 比较：

```
remote sha256: c296b1a93486809a884563f84d5d056f40a81c5c6f670e747228c98488285d50 432171 bytes
local  sha256: c296b1a93486809a884563f84d5d056f40a81c5c6f670e747228c98488285d50 432171 bytes
IDENTICAL
```

## 4. 推送

```
chore(knowledge): sync Huoshan and ESP state after doc refresh
 12aabc75c  (tools/knowledge/.file_hash_cache.json, tools/knowledge/document_registry.json)
git push origin master
   9530d9617..12aabc75c  master -> master
```
