# Device Service 会话历史与 Flash 存储优化

- 日期：`2026-10-23`
- 结果：`PASS`（StopWatch 发布版 QEMU 的 virtual-device validation；精确目标
  `m5sticks3` 在共享 QEMU 并发重建后 `FAIL`，属于外部运行时阻塞）
- 工作类型：`code_change`
- 问题来源：会话历史长期保留完整虚拟 Flash，批量固件审查会线性占用磁盘
- 开发分支：`m5agent/storage-retention`（已快进合并 `main`）
- 源码版本：`m5stack-esp-emulator @ 4ed1441cf19f3188bf7f65c85ef0df268a2e0e7f`
- 基线：`f2be75f9f269eb7dc889b2d246d9666c27a61aeb`
- 关联清理记录：
  [`2026-10-23-storage-cleanup-session-history`](../2026-10-23-storage-cleanup-session-history/)

## 结论

Device Service 现在有可配置的存储上限和自动回收：

- stopped/failed 历史按时间、条数、字节数从最旧开始回收；
- 停止或自然失败时默认删除会话私有 `virtual-flash.bin`，保留 metadata、
  日志、末帧和设备态；需要 Flash 时显式传 `retain_flash=1`；
- artifact、firmware、prepared-flash 缓存按引用和 grace period GC；
- `/api/v1/storage` 暴露占用，`/api/v1/storage/prune` 可立即执行；
- 写入和创建租约前保留 2 GiB 默认磁盘水位，空间不足返回 `507`。

StopWatch 发布版 QEMU 验证中，默认停止使一个 16 MiB 设备的会话目录从
16 MiB 降到 32 KiB；显式 `retain_flash=1` 的会话在服务关闭后仍保留
16 MiB Flash。171 项平台 unittest 和两份 catalog/coverage 检查通过。

## 关键证据

- `evidence/stopwatch-smoke.txt`：创建、运行、PNG、默认停止和 storage 统计
- `evidence/stopwatch-retain-smoke.txt`：`retain_flash=1` 的保留行为
- `evidence/stopwatch-post-shutdown-files.txt`：服务关闭后的会话目录体积
- `evidence/m5sticks3-post-rebuild-failure.txt`：精确目标受并发 QEMU 重建影响
- `evidence/runtime-substitution.txt`：精确目标失败与替代 QEMU 的哈希/时间
- `evidence/unittest.txt`：171 项 unittest PASS
- `evidence/runtime-coverage.txt`、`evidence/peripheral-catalog.txt`：契约检查
- `evidence/static-checks.txt`、`evidence/git-diff-check.txt`：静态检查

源码 commit：
[4ed1441](https://github.com/m5agent/m5stack-esp-emulator/commit/4ed1441cf19f3188bf7f65c85ef0df268a2e0e7f)

## 未覆盖项

- 精确目标 `m5sticks3` 的最新共享 QEMU 在验证期间被另一个对话连续重建，
  QMP 启动失败，结果为 `FAIL`；没有把 StopWatch 的结果表述为 StickS3 通过。
- 没有在物理硬件验证。
- 没有运行完整 67-case 外围矩阵；本次没有修改 SoC/外设数据面。
- 本轮尚未实现 APFS reflink/内容寻址去重；Flash 默认释放和缓存 GC 已先落地。
