# m5agent UIFlow2 skill 与官方文档审计（StickS3 真机链路）

- 日期：`2026-09-21`
- 结果：`PARTIAL`（真机 REPL 路径经二次复测仍不可用）
- 工作类型：`report`
- 问题来源：内部任务（设备测试与 skill 质量审计）
- 源码版本：`m5stack/uiflow_micropython @ release/2.5.3`
- 环境：Apple Silicon 工作站 + 内网设备测试台架（端点已脱敏）+ StickS3（已刷 UIFlow2 V2.5.3）

## 结论

针对 UIFlow2 coding skill 及其 356 篇内置官方文档做了系统性审计，并尝试在 StickS3 真机上执行自设计测试程序。
**文档与 skill 侧已完成可复现的静态与工具链验证并确认缺陷；真机代码执行未能完成**：该台架的 REPL 走 UART，
而 StickS3 的 UIFlow2 固件关闭了 UART REPL（原生 USB-CDC 控制台），因此 `repl_exec` 结构性不可用。
结论覆盖层级为「skill/文档静态验证 PASS + 真机执行 NOT RUN」，整体判为 `PARTIAL`。

## 关键证据

- 固件身份：`read_flash` 读应用描述符 → `project=micropython`、`version=V2.5.3`、IDF `v5.5.4-dirty`、`Sep 11 2026`；
  镜像 `uiflow2-sticks3-v2.5.3-wifi.bin`，SHA256 `b07b78f1…95e65`。
- 真机执行：5 次 `repl_exec` 全部 `failed / not_micropython (ESP_ERR_NOT_FOUND)`；台架历史库中该 op 从未成功过。
- 串口：复位后 UART 仅1行 ESP-IDF 日志，无 MicroPython 横幅、无 REPL 回显。
- 文档：2303 个 python 代码块全量编译，发现 9 处语法错误；Widgets/M5.Lcd/Imu/Power/Speaker/Mic 的文档 API 与固件导出符号 0 处误用。
- 板级能力：StickS3 固件 `MICROPY_PY_LVGL=0` 且未冻结 `m5ui`，而 `docs/controllers/sticks3.md` 宣称支持 LVGL/M5UI。

## 文件

- `report.md`：完整报告（含根因、缺陷清单、优化建议）
- `run.json`：结构化记录
- `evidence/`：脱敏证据摘要
- `patches/`：不适用（本次未修改被测仓库）
- `code/`：可重建的审计脚本与测试程序在原始任务工作区，未随本记录发布

## 第二轮补充（2026-09-21 晚）

- 工程师建议的「串口 + Ctrl-C」实测**不可行**：应用运行中发送 Ctrl-C×5 / CRLF / Ctrl-D，串口无回显、
  无提示符，屏幕无变化；根因为目标固件 `MICROPY_HW_ENABLE_UART_REPL=0`（控制台仅在原生 USB-CDC），
  且 P4 固件把目标接口硬编码为 UART（`app_cfg_force_target_wiring()`），实测把节点配置改为 `usb` 也无效。
- StickS3「黑屏」已定位并复现：`read_flash`/`connect` 会把设备留在 ROM 下载模式（应用停止 → 黑屏），
  `reset_target` 后恢复（屏幕亮度 137.5 → 29.9 → 166.2）。已复位目标并把配置还原为 `uart`。
- 启用真机 REPL 需要二者之一：P4 固件放开 USB 目标接口（虚拟串口走 USB-CDC），
  或为 StickS3 构建带 UART REPL 的固件（会改写设备 stock 固件，需单独授权）。

## 未覆盖项

- UIFlow2 代码在 StickS3 真机上的运行结果（显示/IMU/按键/电源/IR 实测）——未执行，原因见 `report.md` §1.1。
- 分块写 `/flash/*.py` 与持久化导入流程——未执行（依赖同一 REPL 通道）。
- 任务记录推送到双远端——由仓库发布流程完成（2026-09-21 已由仓库发布流程归档到内部层，见「溯源」）。

## 溯源

本记录由 agent 中心任务 `task-216a5efd30e74ad4` 的工作区草稿导入（原路径 `records-to-publish/internal/…`），
内容未改写；任务终态 `succeeded/reporting`、自评 `partial`。复核与分诊结论见
[`../../agent-center/2026-09-21-uiflow2-skill-audit-triage/`](../../agent-center/2026-09-21-uiflow2-skill-audit-triage/)。
