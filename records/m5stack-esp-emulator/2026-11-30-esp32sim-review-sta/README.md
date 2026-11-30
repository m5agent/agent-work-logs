# esp32sim review-sta 同来宾 Wi-Fi 复验

本轮为 [#238](https://github.com/m5agent/m5stack-esp-emulator/issues/238) 增加原生 esp32sim 的隔离 STA 夹具，执行双运行时对照和保存任务复跑。总体 **PARTIAL**。24 款默认使用 esp32sim 的 Wi-Fi 机型通过重建控制固件数据面。原版控制镜像、精确 StopWatch 快照和专用 STA 应用断言仍有缺口。

- [报告](report.md)
- [运行身份与证据索引](run.json)
- [逐板控制结果](evidence/boards.summary.json)
- [双运行时控制结果](evidence/controls.summary.json)
- [原保存任务复跑](evidence/reviewer-replays.summary.json)
- [性能哨兵和回归结果](evidence/checks.summary.json)

- [合入与同源码控制固件重建](followups/2026-11-30-service-merge-and-rebuild/)
