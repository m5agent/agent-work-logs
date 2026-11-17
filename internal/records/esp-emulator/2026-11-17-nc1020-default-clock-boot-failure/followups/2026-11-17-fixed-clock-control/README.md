# NC1020 固定时钟原版对照

- 日期 `2026-11-17`
- 结果 `PARTIAL`（冷导入尚无完成标记）
- 类型 `service_debug`
- 来源 默认时钟引导失败的独立对照
- 版本 模拟器 `cccc83b9` 与同一原生 Xtensa 可执行文件
- 环境 同一原版 Cardputer、同一自编 FAT16 SD，独立虚拟设备

双核定步时钟运行 2,133.609 秒，最后报告 192/206 个 bank。该轮未观察到中断 watchdog，有 220 次任务 watchdog 报告。没有 ROM 完成、NOR 就绪或进入应用主循环的标记。会话按计划停止，Flash 已释放，零租约。

- [参数和判定](report.md)
- [检查范围](run.json)
- [有界回执](evidence/fixed-clock-summary.json)

真机和浏览器 WASM 未运行，未提交 Burner。未归档原版二进制、SD 或原始画面。
