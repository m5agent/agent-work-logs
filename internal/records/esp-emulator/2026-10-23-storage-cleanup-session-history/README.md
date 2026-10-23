# ESP Emulator 存储清理与会话历史占用分析

- 日期：`2026-10-23`
- 结果：`PASS`（用户授权的前两项清理完成；历史存储根因已定位）
- 工作类型：`service_debug`
- 问题来源：用户反馈项目占用过大，并询问 200 多个会话为何接近 5 GiB
- 源码版本：当前 `esp-emulator` 工作树；调查时 HEAD `dc5ae76`
- 环境：Apple Silicon macOS 26.5.1；Device Service 默认 state dir；一个活动会话

## 结论

已按用户授权完成前两项清理：

1. 删除 `/private/tmp/m5-*` 中 24 小时以前的 827 个历史测试目录，约 46.35 GiB；
2. 删除 17 个未被引用的旧 UIFlow/Core2 build，约 13.7 GiB。另一个
   `build-M5STACK_Core2` 因仍被 `xtensa-esp-elf-gdb` 读取而保留。

磁盘已从 `288 GiB used / 138 GiB available` 变为
`229 GiB used / 197 GiB available`，净释放约 59 GiB。当前 Device Service
健康，活动会话仍在运行。

会话历史占用大的主因不是日志：每个 session 都保留一份设备全尺寸
`virtual-flash.bin`。本次快照中有 240 个记录、234 份完整 Flash，共
2544 MiB；日志只有 7.51 MiB，PNG 只有 0.72 MiB。除此之外，artifact、
firmware 和 flash-cache 三个内容存储还有约 1040 MiB 的重复内容。

## 关键证据

- `evidence/cleanup-summary.txt`：清理前后容量与执行结果
- `evidence/tmp-old-candidates.txt`：第一项 827 个候选路径
- `evidence/build-candidates-all.txt`：第二项 18 个候选
- `evidence/build-candidates-deleted.txt`：实际删除的 17 个
- `evidence/session-storage-breakdown.txt`：会话、Flash、日志、帧及重复内容
- `evidence/active-processes.txt`：清理后的活动进程快照
- `evidence/service-health.json`、`evidence/active-sessions.txt`：服务回归

## 未覆盖项

- 没有清理 stopped/failed session 历史，也没有删除 artifact、firmware 或
  flash-cache；这些属于第三档，用户尚未授权。
- 没有修改 retention、GC 或写时复制策略。
- 没有执行新的 QEMU 功能测试；只确认现有服务和活动会话未受清理影响。
