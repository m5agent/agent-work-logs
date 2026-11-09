# 2048 Game 1.0 独立应用镜像虚拟审核复验

- 日期 `2026-11-09`
- 工作类型 `code_change`
- 总体状态 `PARTIAL`
- 设备 Core2
- 审核源码版本 内部 `main` 的 `28809fd8b7550388f49a0102bde0cd25a8d101eb`
- 环境 Device Service 原生 QEMU
- 固件为仅待审流程可见的保存快照。

审核旧入口将带 ESP 应用描述符的独立 BIN 按整盘镜像导入，在偏移 `0x8000` 误查分区表，并丢失了嵌套诊断。此次按可核验的厂商配方重建引导前缀，并校验原始应用字节。

常驻审核 dry-run 结束为 `SIM_VERIFIED`，并回读验证了原应用及启动段。Core2 虚拟设备进入棋盘并响应触摸。同镜像的独立会话确认纵向滑动能移动格子，横向移动仍待验证。此次未提交 Burner。

[报告](report.md) · [结构化运行记录](run.json) · [脱敏证据](evidence/execution-summary.redacted.json)

实物硬件及浏览器路径为 `NOT RUN`。

- [后续四向滑动复核](followups/2026-11-09-four-direction-swipe/)
