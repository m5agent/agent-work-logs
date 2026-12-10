# StickS3 原版 Probe Sniffing 迁移至 esp32sim

- 日期：2026-12-10，UTC+08:00
- 目标：RUNTIME-10 首条原版路径，StickS3 Wi-Fi monitor
- 结果：原版 Probe Sniffing PASS（virtual-device validation），BLE HID 准入仍阻断
- 镜像：Evil-StickS3 v1.5.1-beta，SHA-256 `84582c9b4179b11a6d7fc1e918731e44b066f24ea7fbbfe6f9516a910c44b653`
- 运行时：esp32sim `b12da8aa68ed732416c77e99072db6f3062fb91a`，二进制 SHA-256 `0d6c088e1ec33a935820ca0f0c834f5597ca3f346b2a7a39b7ad0b1bae29dcff`
- 来源：[历史 #204](https://github.com/m5agent/m5stack-esp-emulator/issues/204) · [原版目录镜像](https://m5burner-cdn.m5stack.com/firmware/4807c0b171d6cb75fb585775fc575437.bin)
- 证据：[完整报告](report.md) · [执行记录](run.json) · [脱敏摘要](evidence/summary.json)

正控在 S3 RX DMA 交付 1 帧后通过 USB Serial/JTAG 输出 `Found: m5-fixture-07`，画面显示同一 SSID。独立无注入会话交付 0 帧，列表保持空白。两会话停止并释放工作 Flash。

AirMouseS3 v1.0 原版启动已观察到，原生 BLE 配对及按键报告为 NOT RUN。浏览器来宾、物理硬件、配网重跑、其他监控和发送捕获路径待独立测试。
