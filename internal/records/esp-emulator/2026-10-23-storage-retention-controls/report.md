# Device Service 存储优化报告

## 背景

前一阶段盘点确认默认 Device Service 的 `sessions/` 中 2958.93 MiB 有
2544 MiB 是 234 份完整虚拟 Flash；日志只有 7.51 MiB，PNG 只有 0.72 MiB。
TTL 到期只 stop 不 purge，且 artifact/firmware/flash-cache 没有总容量 GC，
因此批量任务会持续增长。

目标是在不破坏活动租约、末帧、串口和证据链的前提下，为自动化批量测试提供
硬边界。

## 实现

新增 `platform/tools/storage_policy.py`，默认策略：

| 项目 | 默认值 |
| --- | ---: |
| history TTL | 7 天 |
| retained sessions | 100 |
| retained history bytes | 2 GiB |
| artifact/firmware/flash-cache total | 4 GiB |
| cache grace | 24 小时 |
| free-space reserve | 2 GiB |
| retain every session Flash | false |
| janitor interval | 30 秒 |

行为：

1. `history_ttl_seconds`、`max_history_sessions`、`max_history_bytes`
   按最旧优先清理 stopped/failed；active 状态永不被选择。
2. 显式 stop、TTL、自然进程退出和 network 完成都按策略释放完整 Flash。
3. 保留 `session.json`、events、serial/QEMU logs、末帧和 device-state。
4. `retain_flash=1` 或 `M5_SERVICE_RETAIN_SESSION_FLASH=1` 可保持旧行为。
5. firmware 由 retained session 引用时保留；artifact 由 retained session
   或保留 firmware 引用时保留；未引用缓存过 grace 后 GC。
6. 总缓存超过目标时从最旧、未被引用的条目删除。
7. 服务关闭只终止 active 进程，不改写已经停止的历史会话，因此显式保留的
   Flash 不会被二次 stop 删除。
8. 写入前检查磁盘 reserve；不足时返回 HTTP `507 storage_exhausted`。
9. 新增 `GET /api/v1/storage` 和 `POST /api/v1/storage/prune`。

## 验证

### 自动检查

- Python unittest：171 项 PASS；
- `runtime_coverage.py --check`：PASS；
- `peripheral_catalog.py --check`：PASS；
- Python compileall、OpenAPI YAML、Git whitespace：PASS。

### 虚拟设备

精确目标 `m5sticks3` 在进行最终 smoke 时，共享 patched-QEMU 被另一个并发
对话反复重建。失败记录为 `process exited with code -11` 和
`QMP connection closed`，二进制 mtime 在验证期间连续变化。因此不把该结果
归因于本次存储代码，也不宣称最新 StickS3 runtime 通过。

使用项目已有的 StopWatch `m5stopwatch-qemu-0.1.0` 发布版 QEMU 作为替代虚拟
设备。它走相同的 Device Service create → flash → running → PNG → stop →
storage 路径：

- 默认 stop：HTTP 200，`flash_retained=false`；
- 随后 `GET /flash`：HTTP 409 `flash_not_available`；
- StopWatch 16 MiB Flash 会话目录在服务关闭后为 32 KiB；
- `retain_flash=1` stop：`flash_retained=true`；
- 服务关闭后该会话仍保留 16 MiB `virtual-flash.bin`；
- `/storage` 正确区分 `sessions_bytes=8431` 与 16 MiB prepared-flash cache。

## 验证结果

| 层级 | 状态 | 依据 |
| --- | --- | --- |
| build/static | `PASS` | compileall、YAML、171 项 unittest |
| service transport | `PASS` | 隔离 Device Service HTTP API |
| data_behavior | `PASS` | 默认释放、显式保留、引用感知 GC、容量策略单测 |
| virtual-device | `PASS` | StopWatch 发布版 QEMU 端到端 |
| exact m5sticks3 post-rebuild | `FAIL` | 共享 QEMU 并发重建，进程 SIGSEGV / QMP 关闭 |
| physical hardware | `NOT RUN` | 本任务不涉及硬件 |
| full peripheral matrix | `NOT RUN` | 未修改 SoC/外设数据面 |

## 风险、边界和回滚

- 默认停止后不再提供完整 Flash 文件；调用方必须在运行期获取 evidence ZIP，
  或显式 `retain_flash=1`。
- stop/failed 历史超过默认限制会被自动删除；需要长期审计时应导出 evidence
  或提高环境变量上限。
- artifact/firmware/flash-cache 在没有引用且超过 grace 后会被删除。
- 尚未实现 reflink/内容寻址共享，因此仍有内容重复；但增长已受上限约束。
- 回滚为 revert commit `4ed1441`。回滚后恢复旧的长期保留和完整 Flash 行为。
