# nuxt-m5-docs 知识库：OSS 临时上传目录收纳改造 报告

## 背景

- 来源：用户反馈知识库更新时 OSS 根目录不断新增 `temp_xxxx` 目录，视觉杂乱、不便管理。
- 现象：`incremental_update.py` 每次运行使用 `temp_<unixts>` 作为 OSS 临时前缀，直接在 bucket 根目录下单开一个目录。
- 目标：把每次运行的临时上传统一收纳到一个父目录下的子目录中，并顺手清理对象键里多余的 `./`。

## 结论

- 状态：`PASS`。
- 关键判断：临时上传前缀应由「根级 `temp_<unixts>`」改为「固定父目录 `temp/kb` + 按次时间戳子目录」。
- 改动范围：仅 `tools/knowledge/` 两个脚本，无接口或数据结构变化；注册表 / 哈希缓存格式不变。

## 证据

### 代码或配置

```text
tools/knowledge/incremental_update.py
  KB_OSS_TEMP_ROOT = "temp/kb"
  run_stamp = datetime.datetime.now().strftime("%Y%m%d-%H%M%S")
  temp_dir = f"{KB_OSS_TEMP_ROOT}/{run_stamp}"

tools/knowledge/upload_oss.py
  normalize_object_key(): 统一 '/'、去掉开头 './' 与前导斜杠
  oss_object_key = oss_temp_dir + normalize_object_key(relative_path)
```

### 执行

- 环境：macOS 工作站；`tools/knowledge/.venv`（Python 3.13）。
- 流程：`extract_md_to_csv.py` → `incremental_update.py --type structured` →
  `extract_pdf-csv.py` → `--type unstructured` → `update_esp.py`（两遍）。
- 结果：结构化 2/2 成功；OSS 新对象位于 `temp/kb/20261012-160341/`；ESP 首遍上传 2、复跑 0 上传 0 删除。

## 验证结果

| 层级 | 状态 | 依据 |
| --- | --- | --- |
| build | PASS | `py_compile` 通过；单元测试 15 项 14 通过（1 项既有 macOS 路径差异） |
| transport | PASS | OSS 上实际写入 `temp/kb/<时间戳>/...` 并回读到对象 |
| device_response | 不适用 | 非硬件任务 |
| data_behavior | PASS | 火山结构化 2/2 成功；ESP 幂等且远端 index.json 与本地一致 |
| visual_or_physical | 不适用 | 非硬件任务 |
| delivery | PASS | 代码 `8201ee93c`、状态 `5a61ce02c` 已推送 `master`（无 PR） |

## 验证边界

- 未清理改造前的历史临时对象（用户已自行删除）。
- `temp/` 下其它流水线对象未触碰。
- 非结构化 1 个 PDF 的内容去重问题与本次改造无关。

## 风险与回滚

- 风险：低。仅改变对象键前缀，未改动上传内容或知识库文档结构。
- 回滚：`git revert 8201ee93c` 可恢复旧的临时目录命名。
