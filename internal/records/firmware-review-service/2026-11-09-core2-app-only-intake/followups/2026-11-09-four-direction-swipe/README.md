# Core2 2048 四向滑动虚拟设备复核

- 日期 `2026-11-09`
- 结果 `PARTIAL`，虚拟四向实测通过，真机因无可用 Core2 为 NOT RUN
- 工作类型 `service_debug`
- 问题来源 先前独立应用镜像复审发现横向滑动短时间无棋盘变化
- 源码版本 `esp-emulator @ 9c2fe5f22189ba5cb90485230b905bb17c625984`，`auto-firmware-review @ 21e2e3ccb908d4e57b0deca86c1c90d60e5dc2fd`
- 环境 Core2 `qemu` Device Service，原始应用 BIN 和原官方板包组合镜像

## 结论

短时取帧可漏掉本次棋盘绘制，并把上一个方向的变化归到下一个手势。延长取帧后，四个单次滑动各自对应唯一合法的移动及新方块，期间无需补点。I²C 记录确认横轴坐标与触摸释放到达设备。调整 Core2 面板刷新后，常驻审核 dry-run 的右、左、上、下各复验两次，八次实际移动全部通过。未提交 Burner。

## 证据

- [过程、归因与范围](report.md)
- [结构化运行摘要](run.json)
- [输入、棋盘矩阵及帧哈希](evidence/swipe-transitions.redacted.json)
- [常驻审核逐步证据](evidence/resident-review.redacted.json)
