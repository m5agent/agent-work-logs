# 恢复前后计数对照（脱敏）

- 采集时间：2026-10-10（Asia/Shanghai）
- 说明：不包含桶标识、知识库 ID、端点或凭据。

## 被忽略的本地维护目录

`.gitignore` 中显式忽略：

```text
static/zh_CN/github/
static/zh_CN/uiflow2-docs/
static/zh_CN/schematic/
```

## 事故前（git 中 5cb98720d 时的注册表 / ESP 缓存）

| 目录 | 火山结构化条目 | ESP 对象 |
| --- | --- | --- |
| github | 339（含 ax-npu-pulsar2 24） | 315 |
| schematic | 599 | 536 |
| uiflow2-docs | 801 | 360 |

## 事故后（本次更新把目录判为已删除）

```text
火山 KB 中 github 路径文档: 0（已删除）
```

## 恢复来源

| 目录 | 来源 | 恢复后本地 md 数 |
| --- | --- | --- |
| `static/zh_CN/github/` | `M5-Git-Doc`（arduino 242 + StackFlow 52）+ `m5stack-schematics-text` 的 `uiflow-micropython`（21） | 315 |
| `static/zh_CN/schematic/` | `m5stack-schematics-text/zh_CN/schematic` | 543 |
| `static/zh_CN/uiflow2-docs/` | `uiflow2-coder` skill 的 `docs/`（与 `uiflow_micropython/tools/knowledge-base/uiflow2-coder/docs` 一致） | 367 |

## 恢复后验证

```text
火山结构化补传: 检测到 1224 个已更改(全部新增) -> 成功 1224 / 失败 0
ESP 同步:       上传 1218 / 未变化 1882 / 远端删除 0
ESP 二次运行:   上传 0 / 删除 0 / 未变化 3100（幂等）
远端 index.json 与本地逐字节一致（2857 条目）
火山 KB: github 315 / schematic 543 / uiflow2-docs 366
```

## 防复发

`incremental_update.py` 新增保护：当上述本地维护目录缺失时，跳过远端删除并打印 `[保护]`；
`tools/knowledge/README.md` 与 `AGENTS.md` 补充了来源与运行前提说明。
