# StopWatch 复位修复复审与合并（2026-12-10）

## 目标

独立复审 esp32sim fork PR #56 的主机 `RST_POWERON` 断电域与中继 station 状态修复，
以及平台 PR #450 的 StopWatch 原版保存重启门禁；判定剩余冷启动 `sys_evt` 栈溢出是
固件属性还是模拟器时序效应。满足条件后合并、打 tag 与重钉运行时。

## 结论

- 两处复位模型缺陷成立：`RST_POWERON` 未清 S3 SRAM/RTC 域，且中继 AP 把旧 station
  关联/队列带过重启。修复后原版镜像保存重启 5/5，门禁严格要求一次服务 reset。
- 冷启动不是本次修复路径：base 15/15、head 15/15（同平台/镜像/服务）；合并实现者
  保留的 1 次失败后 head 18/19。剩余失败是 2816 字节 `sys_evt` 栈仅约 24 字节余量
  叠加中断落点；中继帧时序非周期精确，无真机数据，不能归为纯固件或纯模拟器。
- 跨芯片边界：S3 主机复位清 RTC_NOINIT；C6 仍保留（`count=14`），登记 RUNTIME-13。
- 合并：esp32sim `7d29ed94…`（tag `m5-milestone-stopwatch-reset-20261210`）；
  平台 `2bab9a9d…` 已重钉并通过 CI，merge commit `762f863c…`。

## 环境

macOS arm64，Python 3.12.14，Node 20.20.2，Rust 1.100.1。独立 Device Service，
端口 19170–19181，状态目录独立；重负载使用代理自有共享锁。

## 证据

- `report.md`：完整复审、数字、命令、文件:行与边界。
- `evidence/summary.json`：结构化轮次、身份、检查与 NOT RUN。
- 公开 PR：<https://github.com/m5agent/esp32sim/pull/56>、
  <https://github.com/m5agent/m5stack-esp-emulator/pull/450>。

## 限制

物理 StopWatch/RF、WPA2/外网、浏览器 WASM、managed Reviewer 编排、live 部署未运行。
