# PR #479 第九轮独立复核（worker 状态路径校验）

- 日期：2026-12-12
- 结果：PASS（review，未发现 P2 及以上问题；3 项 P3 跟进）
- 工作类型：PR 复核
- 问题来源：[PR #479](https://github.com/m5agent/m5stack-esp-emulator/pull/479)
- 复核范围：`f77149053963e5c50408c8d145d756339d41cc5e..9c5009475883b31f936ab52ee633b31231e616c2`
- 环境：macOS 26.5.1、Python 3.13.15、APFS（大小写不敏感）、隔离 Device Service

## 结论

本轮启动配置校验修好了第八轮记录的两处 `--worker-state` 误配置：

1. `--worker-state <state>/.device-service.lock`：即使锁文件里已有合法 worker JSON，也拒绝启动；
2. `--worker-state <state>/.device-service`：派生 worker 锁与服务锁同名，也拒绝启动。

检查在创建状态目录和打开服务锁之前执行，被拒绝的配置不留下任何状态文件。相对路径、`..`、
大小写变体、符号链接、硬链接、状态目录本身是符号链接等写法都能识别；不相关的正常自定义
路径继续可用，两个进程争用同一状态目录仍返回 `device_service_state_locked`。

未发现 P2 及以上问题，不阻止合并。3 项 P3 跟进：`previews` 不在保留路径清单、服务锁名字
检查范围过宽、配置错误以 traceback 形式退出。

## 文件

- [报告](report.md)
- [结构化运行记录](run.json)
- [脱敏证据](evidence/summary.json)

物理硬件、完整来宾矩阵和常驻服务切换均为 NOT RUN；本轮不需要来宾运行。
