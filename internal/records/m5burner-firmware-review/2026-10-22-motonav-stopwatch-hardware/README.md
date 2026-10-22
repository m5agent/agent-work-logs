# MotoNav v7.12.3 StopWatch 真机烧录验证

- 日期：`2026-10-22`
- 结果：`FAIL`（烧录 PASS，应用 FAIL）
- 工作类型：`hardware_test`
- 设备：StopWatch 真机
- 固件：MotoNav v7.12.3
- 烧录 artifact SHA-256：`5bc809af778e654293e5de0c980884a26c147904594c0e0ea3aae1483fab2831`
- 大小：`1731008`

## 结论

真机烧录成功并完成 reboot：

- flash command `state=done`
- 写入大小、SHA-256 与待审 BIN 一致
- task 控制面状态 `passed`

但应用没有正常启动：

```text
nvs_open failed: NOT_FOUND
assert failed ...
Core dump ...
Rebooting...
```

摄像头画面出现 assert/backtrace，说明这不是模拟器专属问题。真机复现了与模拟器一致的 NVS/启动崩溃路径。

## 节点恢复

为避免把 StopWatch 留在崩溃循环，已用节点原 UIFlow2 artifact 恢复：

- artifact：`fw-3ee527ab34b24a56`
- restore task：`task-df4666539c1e488d`
- restore task `passed`
- lease 已释放
- 节点最终 `idle`、`allocatable=true`

## 证据

- `evidence/motonav/task-final.json`
- `evidence/motonav/task-commands.json`
- `evidence/motonav/task-events.json`
- `evidence/motonav/serial-all.json`
- `evidence/motonav/camera-assert.jpg`
- `evidence/restore/task-final.json`
- `evidence/restore/task-commands.json`
- `evidence/restore/serial-tail10.json`
- `evidence/restore/camera-after-restore.jpg`
- `evidence/summary.json`

未提交 Burner 审核结论；本次仅完成真机复现和节点恢复。
