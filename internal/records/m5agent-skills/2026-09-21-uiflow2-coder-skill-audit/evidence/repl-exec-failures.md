# repl_exec 失败记录（summary，节点/设备标识已脱敏）

- 采集时间：2026-09-21（Asia/Shanghai）
- 来源：设备中心命令库 `commands`（只读快照，含 WAL）
- 脱敏：节点 ID 以「被测设备」「其他节点 A/B」替代；保留命令 ID 以便内部追溯

## 被测 StickS3 节点

| cmd_id | 时间 | 状态 | error |
| --- | --- | --- | --- |
| `cmd-cf7fd4498f564685` | 2026-09-21 14:23:00 +08 | failed | `{"code":"not_micropython","msg":"ESP_ERR_NOT_FOUND"}` |
| `cmd-e7ec72c7646a45a1` | 2026-09-21 16:13:41 +08 | failed | `{"code":"not_micropython","msg":"ESP_ERR_NOT_FOUND"}` |
| `cmd-82b6095ba81c4726` | 2026-09-21 16:14:49 +08 | failed | `{"code":"not_micropython","msg":"ESP_ERR_NOT_FOUND"}` |
| `cmd-69bd104a7fce4bf1` | 2026-09-21 16:17:08 +08 | failed | `{"code":"not_micropython","msg":"ESP_ERR_NOT_FOUND"}` |
| `cmd-b5094db0af1b470b` | 2026-09-21 16:27:42 +08 | failed | `{"code":"not_micropython","msg":"ESP_ERR_NOT_FOUND"}` |

合计 5 次，全部 failed；该 op 在被测节点上无成功记录（最早一次为 14:23 的上一会话尝试）。

## 同批次其他节点（对照）

| cmd_id | 节点 | 时间 | 状态 | error |
| --- | --- | --- | --- | --- |
| `cmd-a26e9fd605e2476b` | 其他节点 A | 2026-09-21 16:18:37 +08 | failed | `{"code":"not_micropython","msg":"ESP_ERR_NOT_FOUND"}` |
| `cmd-11c471b6d7224eba` | 其他节点 B | 2026-09-21 16:18:48 +08 | failed | `{"code":"not_micropython","msg":"ESP_ERR_NOT_FOUND"}` |

对照说明：其他节点同样返回 not_micropython，但其目标当前运行的并非 UIFlow2，属预期结果。

## UART 侧观测

复位后打开监视，仅收到 1 行（合计 85 字节，会话日志已核对）：

```text
E (2012) i2c.master: this port has not been initialized, please initialize it first
```

手工按 Raw REPL 时序向目标 UART 写入 `\r\x03\x03` + `\x01` 后，日志无任何变化（无回显、无提示符）。
