# NC1020 原版默认时钟冷导入的启动失败

- 日期 `2026-11-17`
- 结果 `FAIL`（该轮冷导入）
- 类型 `service_debug`
- 来源 固件审核存储复测
- 版本 `m5stack-esp-emulator @ cccc83b95d4c89f043d6d6d77d21161bc5ece106`
- 环境 独立原生 Cardputer QEMU，保持原版固件和默认时钟，SD 内容为自编夹具

原版在报告 80/206 个 bank 后记录 CPU0 中断 watchdog，随后 ROM 不断报告无效引导头。运行中抓取的同会话 Flash 显示第一个 4 KiB 启动扇区已全为擦除值，分区表、NVS 和应用区域仍与输入一致。抓取时已进入 ROM 阶段，无法确定改写在异常之前还是复位之后发生。

- [完整报告](report.md)
- [结构化记录](run.json)
- [Flash 与串口回执](evidence/flash-and-uart-summary.json)

同一固件的固定时钟对照仍需完成。未执行真机或 Burner，未归档固件、ROM 或全量串口。

[同镜像固定时钟对照](followups/2026-11-17-fixed-clock-control/README.md)

[留存日志的早期 panic 回读](followups/2026-11-17-earlier-crash-readback/README.md)
