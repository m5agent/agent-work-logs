# PR #479 第八轮独立复核

- 日期：2026-12-12
- 结果：FAIL（virtual-device validation，发现 P2 合并阻断）
- 工作类型：PR 复核
- 问题来源：[PR #479](https://github.com/m5agent/m5stack-esp-emulator/pull/479)
- 源码版本：`m5agent/m5stack-esp-emulator@f77149053963e5c50408c8d145d756339d41cc5e`
- 环境：macOS、隔离 Device Service、Chromium 和固定版本的 esp32sim

## 结论

常规双进程复现通过修复。使用合法的自定义 worker 文件名时，worker 注册表仍能替换已加锁的 inode，两个进程可在同一状态目录同时提供服务。另一种文件名组合会让单个进程与自己的锁冲突，无法启动。

## 文件

- [报告](report.md)
- [结构化运行记录](run.json)
- [脱敏证据](evidence/summary.json)

物理硬件、常驻服务切换和完整设备矩阵均为 NOT RUN。
