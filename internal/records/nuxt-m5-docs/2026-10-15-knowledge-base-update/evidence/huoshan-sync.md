# 证据：火山知识库更新（结构化 + 非结构化）

采集时间：2026-10-15（UTC+8 下午）。运行环境：`nuxt-m5-docs/.venv`（Python 3.13），工作目录 `tools/knowledge`。

## 1. 结构化：Markdown → CSV

```
python extract_md_to_csv.py
Found 3184 markdown files.
  - Successfully processed: 3183 files
  - Empty files skipped: 1 files
  - Failed to process: 0 files
  - Total CSV rows generated: 31978
  - Product information documents: 1911
  - Operation process documents: 1272
  - EOL documents: 158
```

## 2. 结构化：增量上传

首轮 `incremental_update.py --type structured`：

```
找到 3184 个CSV文件
增量更新模式：检测到 72 个已更改的文件
更新结果统计:
总处理文件数: 72
成功更新: 40
更新失败: 32
```

失败原因（32 个）：`上传尝试 1/2 失败: 上传成功但返回的 doc_id 无效:` （接口返回空 `doc_id`，重试 2 次仍未返回）。

第二轮重跑（脚本对失败文件保留旧哈希，因而再次进入变更集）：

```
增量更新模式：检测到 32 个已更改的文件
更新结果统计:
总处理文件数: 32
成功更新: 32
更新失败: 0
```

收敛复查：

```
python incremental_update.py --type structured --dry-run
找到 3184 个CSV文件
增量更新模式：检测到 0 个已更改的文件
```

注册表核对（脚本读取 `document_registry.json`）：

```
structured: entries=3184 without_doc_id=0
```

变更文件构成（72 个）：`arduino/*` 教程 24 个、`core/*` 7 个、`uiflow2-docs/*` 22 个、`unit/*` 3 个、`module/*` 2 个、`uiflow2/toughc5/program`、`app/T-Lite_v1.1` 以及若干 arduino 项目页。

## 3. 非结构化：PDF 链接提取与上传

```
python extract_pdf-csv.py
找到 3184 个CSV文件
成功提取 466 个PDF链接并保存到 pdf_links.csv
```

增量上传（两次运行结果一致）：

```
开始增量更新非结构化知识...
找到 466 个PDF链接
增量更新模式：检测到 1 个新的PDF文件
正在更新 (pdf_1792058540_0): Basic_Basic v2.7_Core Metal_Fire_Fire v2.6_Fire v2.7_M5GO-Lite-Metal 管脚映射 GROVE 接口 A & IP5306-IIC_IP5306_REG_V1.4 [类别: 4]
上传尝试 1/2 失败: 上传超时 ...
上传尝试 2/2 失败: 上传超时 ...
[FAIL] 上传失败，已重试 2 次
更新结果统计:
总处理文件数: 1
成功更新: 0
更新失败: 1
```

该 PDF 的上游地址为 `raw.githubusercontent.com` 上的原理图 PDF；同文档的中文版（`m5stack.oss-cn-shenzhen.aliyuncs.com/.../IIC_IP5306_REG_V1.4_cn.pdf`）在注册表中已有 `doc_id`。

注册表核对：

```
unstructured: entries=467 without_doc_id=0
pdf_links: 466（另有表头行）
链接未登记：1 条 —— Basic_..._IIC_IP5306_REG_V1.4
```

另有 2 个远端 PDF（`M5Chat-MCP服务器使用文档.pdf`、`StackChan常见问题Q&A (1).pdf`）被判定为非脚本管理文档，按设计保留未删。

## 4. 预签名 URL 轮换

增量上传会为变更文件重新生成 OSS 预签名 URL 并写回注册表：

```
- .../temp_1755832587/./output_csv/...program.csv?OSSAccessKeyId=...&Expires=3512269977&Signature=...
+ .../temp/kb/20261015-175358/output_csv/...program.csv?OSSAccessKeyId=...&Expires=3584720876&Signature=...
```

即注册表中的 OSS 路径与签名随本轮上传轮换（同时带 `OSSAccessKeyId`，见记录中的凭证卫生提示）。
