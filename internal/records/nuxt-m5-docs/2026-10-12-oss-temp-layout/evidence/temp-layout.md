# OSS 临时目录改造对照（脱敏）

- 采集时间：2026-10-12（Asia/Shanghai）
- 说明：bucket 名与凭据不外泄；仅记录对象键结构。

## 改造前

```text
<bucket>/
|-- temp_1791627208/
|   `-- ./output_csv/github/StackFlow/API Reference.csv   # 每次运行一个新根级目录，且键里带多余 ./
|-- temp_1791622531/
|-- temp_1790220653/
`-- ...
```

## 改造后

```text
<bucket>/
`-- temp/
    |-- <其它流水线内容>/
    `-- kb/
        `-- 20261012-160341/
            `-- output_csv/
                |-- core/AtomS3U.csv
                `-- uiflow2/atoms3u/program.csv
```

## 代码改动

```text
incremental_update.py:
  - temp_dir = f"temp_{int(time.time())}"
  + run_stamp = datetime.datetime.now().strftime("%Y%m%d-%H%M%S")
  + temp_dir = f"{KB_OSS_TEMP_ROOT}/{run_stamp}"        # KB_OSS_TEMP_ROOT = "temp/kb"

upload_oss.py:
  + normalize_object_key(relative_path)  # 统一分隔符、去掉开头 ./ 与前导斜杠
  - oss_object_key = oss_temp_dir + relative_path.replace('\\', '/')
  + oss_object_key = oss_temp_dir + normalize_object_key(relative_path)
```

## 实跑验证

```text
火山结构化: 变更 2 -> 成功 2 / 失败 0
  OSS 临时目录: temp/kb/20261012-160341/
    temp/kb/20261012-160341/output_csv/core/AtomS3U.csv
    temp/kb/20261012-160341/output_csv/uiflow2/atoms3u/program.csv
非结构化:   1 个 PDF 内容去重未登记（既有，与本次无关）
ESP:        上传 2 / 远端删除 0；复跑 0 上传 0 删除 / 3100 未变化
  ESP 远端 index.json 与本地逐字节一致（2857 条目）
```

## 备注

- `temp/kb/` 一级下每次运行只新增一个时间戳子目录，OSS 根目录不再增长。
- 未改动的文件复用注册表中已有的签名 URL，不重复上传。
