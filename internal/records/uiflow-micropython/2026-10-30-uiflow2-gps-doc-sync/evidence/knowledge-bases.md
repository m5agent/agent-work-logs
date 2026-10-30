# 两套知识库增量更新

## 火山知识库

```text
source Markdown scanned: 3217
CSV generated: 32482 rows
initial dry-run: 141 changed CSV entries
actual update: 141 success, 0 failed
follow-up dry-run: 0 changed CSV entries
```

## ESP 知识库

```text
first run:
  valid local files: 3148
  uploaded: 141
  unchanged: 3007
  ignored: 69
  remote deleted: 0
  index scanned: 3217
  index entries written: 2905

second run:
  uploaded: 0
  unchanged: 3148
  remote deleted: 0
```

ESP 索引已重新生成并上传。未使用 `--delete-orphans`，因此本轮不会因本地维护目录缺失而删除远端内容。
