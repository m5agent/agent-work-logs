# StickS3 原版 Wi-Fi monitor 接收路径：独立评审与合并

- 日期：2026-12-10（UTC+08:00，跨至 12-11）
- 角色：独立评审、修复小问题、合并 fork #59 与平台 #453
- 结果：PASS（virtual-device validation）
- 固件：Evil-StickS3 v1.5.1-beta，SHA-256 `84582c9b4179b11a6d7fc1e918731e44b066f24ea7fbbfe6f9516a910c44b653`
- 运行时：esp32sim `cf572f7ff0b4100a5d181dc79e4ba3339dc35b32`（#59 合并提交），服务补丁二进制 `f0a6a48b16912b83a214faac7145c2879710c7241d472bc4e7379e433033991b`
- 平台：`b3799f0261e54890d58b2ac3cb4e88dc23d6f536` 之上评审
- 合并：[fork #59](https://github.com/m5agent/esp32sim/pull/59) `cf572f7f` · [平台 #453](https://github.com/m5agent/m5stack-esp-emulator/pull/453) `6857cd75` · 标签 `m5-milestone-sticks3-wifi-rx-20261210`
- 证据：[完整报告](report.md) · [执行记录](run.json)
- 边界：真机、RF、浏览器来宾 NOT RUN

独立复跑两条正控与两条无注入对照：RX DMA 0→1、USB Serial/JTAG `Found: m5-fixture-07`、画面显示 SSID；对照保持 0 与空列表。同一运行时上，官方 CoreS3 UIFlow2 默认会话取得 IP、云端授权、DNS、TCP 连接与真实 broker 的 `20020005` 应答。

评审修正把 RX 头 word 0 bit 31 从“夹具专用”改为按驱动实际语义建模：`hal_sniffer_enable` 置位后，S3 每帧都带该位；非混杂接收保持清零。RUNTIME-10 仍为 PARTIAL，BLE HID 配对/报告因原生 BLE 仅准入 C6 而保留为缺口。
