# M5PaperColor-UserDemo PR #2 PaperColor Max support review

- 日期：`2026-12-30`
- 结果：`PARTIAL`（virtual-device validation（C151）+ host-level test + code-level verification；C164 运行时与实机 NOT RUN，发现一处 SPA06 系数解析缺陷）
- 工作类型：`pr_review`
- 问题来源：https://github.com/m5stack/M5PaperColor-UserDemo/pull/2
- 源码版本：`m5stack/M5PaperColor-UserDemo @ 3cb30759fd14483873614080c6c949e90d691b2b`（base `884a7b7ebe1d5f1ca55c0dc4864f7708636677ea`）
- 环境：macOS 主机；ESP-IDF `v5.5.5`（项目的 README 目标为 `v5.5.7`，本机 5.5.7 安装缺少 esp32s3 工具链，故改用 5.5.5）；本机 Device Service `papercolor` profile（esp32sim `m5stack-papercolor`，400×600，8 MiB PSRAM，16 MiB Flash）

## 结论

PR 同一固件支持 C151 与 C164 的结构在 C151 路径上可构建并在虚拟 PaperColor 上启动显示首启画面；
未发现 C151 启动或首启显示回归。但 C164 新增的 SPA06 气压补偿在 `main/hal/hal.cpp:190` 解包 `c31`
时使用了错误的位域（与 M5Stack 官方 M5Unit-ENV 及 Paparazzi 的 SPA06 系数表不一致），会导致
PaperColor Max 的补偿气压值随温度/压力项出现偏差，建议修正后再合入。

## 关键证据

- 构建：ESP-IDF `v5.5.5` 下 `idf.py set-target esp32s3 && idf.py build` 通过；
  `paper_color.bin` `0x39fe40` bytes（3,800,640 B），app 分区 `0x9f0000` 剩余 64%；
  16 MiB merged 镜像 SHA-256 `fa66ca5c0d726bb48f4bd91163d6469cd9a95152f504f258ff172b15c25f860a`。
- 虚拟设备：将 merged 镜像导入本机 Device Service 的 `papercolor`（C151）profile 并创建会话，
  串口确认 `[Autodetect] board_M5PaperColor`、`Display: board=28 rot=3 logical=600x400`，
  首启图 `display result: 1` 与 `Refresh complete`；抓帧 400×600 PNG 可见 PAPER COLOR 首启画面。
- 代码级缺陷：SPA06 0x10..0x24 共 21 字节系数中，`c31` 应为
  `(0x22 << 4) | (0x23 >> 4)`；PR 写成 `((b[18] & 0x0F) << 8) | b[19]`，
  把 0x23 同时并入 `c31`/`c40` 且丢失 0x22 高半字节。
- 本地实时设备列表只有 `papercolor`（C151，400×600 E Ink Spectra 6），没有
  `papercolor-max`/C164 profile；硬件测试台 5 个节点（matrix/corep4/sticks3/stopwatch/1 个离线）
  也没有 PaperColor。

## 文件

- `report.md`：完整报告与建议修复
- `run.json`：结构化记录
- `evidence/build-summary.md`：构建环境、命令、产物大小与哈希
- `evidence/virtual-device-summary.md`：虚拟 PaperColor 会话观察与限制
- `evidence/serial-boot-guide-excerpt.txt`：虚拟设备首启串口摘录
- `evidence/virtual-boot-guide-frame.png`：虚拟设备首启画面（400×600）
- `evidence/code-audit.md`：SPA06 `c31`/`c40` 解析核对与次要发现
- `code/host-helper-checks.cpp`：纯辅助逻辑主机检查源码（`rotation`、`interval`、`max_gesture`）

## 未覆盖项

- hardware validation：NOT RUN。硬件测试台无 PaperColor/PaperColor Max 实机。
- C164 虚拟设备验证：NOT RUN。本机 Device Service 无 C164/PaperColor Max profile；
  PV61522 面板、AHT20/SPA06、SDMMC、Max 电源/RTC 路径无法在虚拟设备执行。
- C151 二次启动后的 Web UI、EzData 推送、按键手势、AHT20/SPA06/电池/RTC 与低功耗路径：NOT RUN
  （C151 profile 首启画面显示后固件按设计关机，虚拟 Flash 无已写入的首启 NVS 标记可跳过）。
- 未关闭 PR、未修改或 push 上游仓库。
