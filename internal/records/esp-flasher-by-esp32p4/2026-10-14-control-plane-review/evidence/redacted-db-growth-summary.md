# 数据体量快照（已脱敏）

- 采集时间：2026-10-14（CST）
- 来源：控制台运行数据库的只读查询（`mode=ro`）
- 脱敏：不记录服务器路径与端点

## 数据库文件

| 项 | 值 |
| --- | --- |
| DB 主文件 | 约 121 MB |
| WAL | 约 4 MB |
| 运行时长（自 2026-09-15 起） | 约 1 个月 |

## 主要表行数

| 表 | 行数 |
| --- | --- |
| events | 300,013 |
| serial_chunks | 288,307 |
| commands | 1,690 |
| serial_sessions | 1,269 |
| camera_frames | 423 |
| tasks | 57（45 passed / 10 failed / 2 cancelled） |
| cleanup_runs | 0 |

## 页级占用（估算）

| 对象 | 约计 |
| --- | --- |
| events 表 | 55 MB |
| serial_chunks 表 | 24 MB |
| serial_chunks 索引（2 个） | 18 MB |
| events 索引（含主键） | 13 MB |

## 观察

- 事件与串口分片是体量主因，且**从未执行过清理**（`cleanup_runs=0`）；控制台提供
  `POST /api/v1/admin/cleanup`（默认 `dry_run=true`），但没有任何定时或自动触发。
- 同一份代码的文档已建议「为现场长期运行配置定期 cleanup 策略」，因此这是已知缺口，
  但当前部署尚未落实；按当前写入速率，事件表会持续线性增长。
- 现有索引（`events(created_at)`、`serial_chunks(session_id,seq)`、`serial_chunks(node_id,server_ts_ms)`）
  与查询模式匹配，本次未观察到慢查询；`/api/v1/admin/storage` 单次调用约 390 ms。
