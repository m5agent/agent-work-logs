# #238 合入与同源码控制固件重建

**PARTIAL · virtual-device validation**。Device Service 已合入主分支。Cardputer ADV 和 StopWatch 的同源码控制镜像在 QEMU 与 esp32sim 共四次运行均通过。原 StopWatch 应用快照和要求 Linux 命名空间的专用操作夹具仍有独立的复验阻塞。

- [执行报告](report.md)
- [运行身份](run.json)
- [重建对照证据](evidence/triage-control-rebuild.summary.json)
- [StopWatch 原版快照](evidence/stopwatch-original.summary.json)
- [专用 STA 操作任务](evidence/native-sta-operation.summary.json)
- [Tab5 固件与探针输入](evidence/tab5-inputs.summary.json)

- [Fork 回归结果](evidence/fork-regression.summary.json)
