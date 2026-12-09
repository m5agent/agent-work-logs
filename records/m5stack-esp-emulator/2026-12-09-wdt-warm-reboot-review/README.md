# WDT warm reboot 独立评审

- 日期 `2026-12-09`，工作类型 `pr_review`，合并判定 `FAIL`。
- 评审对象为 fork `f03d840b31041f87fb6eaa0d609447ad76e1cf6c` 和平台 `1fbfbfc8e2a651b226a2339ccc3301b673482d78`。 [fork #50](https://github.com/m5agent/esp32sim/pull/50) · [平台 #443](https://github.com/m5agent/m5stack-esp-emulator/pull/443)
- Apple arm64 上的原生 Device Service，CoreS3 与 Core2。同一运行时提交和控制补丁，按板型选定 ROM。

## 结论

原七项夹具在 CoreS3 和 Core2 各通过 14 次复位。单独触发 Core2 的 MWDT1 CPU reset 时，PRO CPU 意外重进 ROM 并报告 `0x11`。C6 hello 的同工作量用户态 CPU 时间中位数增加 23.2% 和 24.8%。两条 PR 保持开放，合并阻塞。

## 关键证据

- CoreS3 的两个独立构建目录产物逐字节一致，SHA-256 与作者记录一致。
- 三条独立 Device Service 会话全部完成证据 ZIP 校验，并以 `purge=0` 停止。
- 构建身份、ROM、固件、归一化 Flash 和日志哈希随 [来宾摘要](evidence/guest-summary.json) 留存。计时样本随 [C6 基准摘要](evidence/c6-benchmark-summary.json) 留存。

## 文件

- [完整报告](report.md)
- [结构化记录](run.json)
- [复现方法和命令](evidence/method.md)
- [Core2 探针源码](code/core2-mwdt1-cpu-reset.c)

## 未覆盖项

原厂未改动整包的 UIFlow2 TWDT、两块其他型号的独立 Device Service 复跑、实机、浏览器和 P4 的 Device Service 路径为 `NOT RUN`。作者已报告 VFS 编程模式和额外两块板的结果。 [作者的执行记录](https://github.com/m5agent/agent-work-logs/blob/7d0eb9080216d0d98dc0b2158140d04b8492b6fc/records/m5stack-esp-emulator/2026-12-09-wdt-warm-reboot/README.md)
