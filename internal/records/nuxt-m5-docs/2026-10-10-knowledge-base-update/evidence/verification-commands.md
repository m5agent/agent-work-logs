# 验证命令与回读结果（脱敏）

- 采集时间：2026-10-10（Asia/Shanghai）
- 说明：命令保留，涉及桶名/知识库 ID/凭据的一律以占位符表示。

## 环境

```bash
python3 --version        # Python 3.13.15 (uv-managed)
cd tools/knowledge
../../.venv/bin/python -c "import oss2, volcengine, boto3, tqdm, requests; print('deps ok')"
../../.venv/bin/python -m unittest discover -s tests   # 15 tests: 14 ok, 1 pre-existing macOS path-resolution failure
```

## ESP

```bash
../../.venv/bin/python update_esp.py    # run 1: 896 uploaded, 0 remote deletes
../../.venv/bin/python update_esp.py    # run 2: 0 uploaded, 0 remote deletes
# 远端 index.json 回读并与本地对比
../../.venv/bin/python - <<'PY'
import boto3, hashlib
from botocore.client import Config
# client 由脚本默认参数构造（桶/端点/凭据已脱敏）
remote = client.get_object(Bucket=BUCKET, Key="index.json")["Body"].read()
local  = open("index.json","rb").read()
print(len(remote), hashlib.sha256(remote).hexdigest()[:16])
print("IDENTICAL:", remote == local)
PY
```

结果：

```text
remote bytes: 271935  sha256: 6b6865a9ee745619
local  bytes: 271935  sha256: 6b6865a9ee745619
IDENTICAL: True
```

## 火山

```bash
../../.venv/bin/python extract_md_to_csv.py
../../.venv/bin/python extract_pdf-csv.py
../../.venv/bin/python incremental_update.py --type all --dry-run      # 预演：899 结构化 + 6 PDF
../../.venv/bin/python incremental_update.py --type all                # 首轮
../../.venv/bin/python incremental_update.py --type structured         # 恢复轮 264/264
../../.venv/bin/python incremental_update.py --type structured         # 收敛轮 0 变更
../../.venv/bin/python incremental_update.py --type unstructured       # 非结构化（1 个内容去重）
```

覆盖回读（规范化名称匹配，忽略大小写与 `./` 前缀）：

```text
local csv: 1944  |  local NOT in KB: 0
unstructured: 465/466 已登记，1 个内容去重未登记
```

## 说明

- `get_all_documents` 对结构化/非结构化返回同一资源集合（脚本中两个资源 ID 相同），因此存在
  历史遗留条目；覆盖面判断使用“本地名称是否存在于集合中”。
