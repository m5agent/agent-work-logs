# REPL 通道判定与「黑屏」根因（summary，标识已脱敏）

- 采集时间：2026-09-21（Asia/Shanghai）
- 方法：设备中心只读命令 + 目标 UART 监视写入 + 目标摄像头画面亮度统计（ROI 取目标屏幕区域）
- 脱敏：节点 ID、内网端点、镜像仓库内网路径已移除

## 1. Ctrl-C 能否进入 MicroPython？（结论：不能）

前提确认：目标刚复位、应用正在运行（屏幕点亮）。

| 步骤 | 串口日志新增内容 | 屏幕亮度 mean / p90 |
| --- | --- | --- |
| 打开监视（基线） | （无；仅开机期 1 行 ESP-IDF 日志） | 118.8 / 252 |
| 发送 `Ctrl-C` ×5 | 无 | 134.7 / 253 |
| 发送 `CRLF` + `Ctrl-D` | 无 | 141.8 / 252 |

结论：串口无回显、无 `>>>`、无 raw REPL 提示符，屏幕也未出现 MicroPython 的键盘中断/错误界面 →
**UART 未连接 MicroPython 控制台**。

补充：两次「应用运行中」的 `repl_exec` 同样失败：

| cmd_id | 时间 | 结果 |
| --- | --- | --- |
| `cmd-82b6095ba81c4726` | 2026-09-21 16:14:49 +08 | failed `not_micropython / ESP_ERR_NOT_FOUND` |
| `cmd-69bd104a7fce4bf1` | 2026-09-21 16:17:08 +08 | failed `not_micropython / ESP_ERR_NOT_FOUND` |

## 2. 代码级根因

| 事实 | 位置 |
| --- | --- |
| StickS3 关闭 UART REPL（release/2.5.3 与 HEAD 均为 0） | `m5stack/boards/M5STACK_StickS3/mpconfigboard.h` `MICROPY_HW_ENABLE_UART_REPL (0)` |
| `uart_stdout_init()` 因此不参与编译，MicroPython 控制台只在原生 USB-CDC | `m5stack/main.c`（`#if MICROPY_HW_ENABLE_UART_REPL` 分支） |
| 治具 UART 确实连到目标 UART0（ROM 可同步） | `connect` 返回 `ESP32-S3 / flash 8MB`（MAC 已脱敏） |
| P4 具备 USB-CDC 目标后端 | `main/target_io/target_io_usb.c`（匹配 CDC class 0x02 / Espressif VID 等） |
| 但目标接口被硬编码为 UART，且每次下发配置后再次强制 | `main/app_cfg.c` `app_cfg_force_target_wiring()`；`main/app_center.c` 配置应用后调用 |

实测：把节点 `desired_config.poe.target_iface` 从 `uart` 改为 `usb` 后配置版本号递增，但 P4 `info.iface` 仍为 `uart`；
随后已还原为 `uart`（`info.iface=uart`）。

## 3. 「黑屏」根因（结论：停在 ROM 下载模式）

| 状态 | 屏幕亮度 mean / p90 | 判定 |
| --- | --- | --- |
| `reset_target` 之后（应用运行） | 137.5 / 253 | 点亮 |
| `read_flash 256B @0x10000` 之后 | 29.9 / 36 | 黑屏 |
| 再次 `reset_target` 之后 | 166.2 / 252 | 恢复点亮 |

`read_flash` / `connect` / `flash` 走 ESP ROM 下载模式，会停止应用程序；台架不会自动复位，
设备因此长期停留在下载模式（应用停止 → 背光/画面黑）。上一会话的 `read_flash` 正是长时间黑屏来源。
处理：这些操作后补一次 `reset_target`（本次收尾已复位，屏幕亮度恢复 137.4 / 253，节点 idle）。
