# Cardputer-ADV GPIO44 的 RMT 来宾复测

2026-11-30 · virtual-device validation

按 Espressif 的 RMT NEC 示例路径，独立构建 GPIO44 发射夹具。使用
Arduino-ESP32 3.3.13 的 ESP32-S3 RMT TX 驱动，以 APB 为时钟，
发送原 Issue 的 `0x1111/0x34`、`0x1111/0x35` 两条命令。原 Issue 固件
使用 LEDC，已有独立的双运行回执。此次 RMT 测试使用单独的诊断镜像。
[Espressif RMT NEC 示例](https://github.com/espressif/esp-idf/tree/v5.5.4/examples/peripherals/rmt/ir_nec_transceiver)

Device Service 会话通过 `/machine/board/ir-envelope` 读回 GPIO44。
Chromium WASM 通过同一候选的 Worker 读取 RMT 捕获。两条路径实测各两帧，
RMT 原始符号序列相同，LEDC 边沿为空，来宾 UART 输出两条发送确认。
GPIO 矩阵未反相，编码器设置有效高位调制。根据 RMT 载波寄存器的高/低
631/1474 个 80 MHz APB 周期计算，载波为 38.00475 kHz，占空比 29.976%。
解码在原 ±25% 脉宽和 37–39 kHz 窗口内，测得 9/4.5 ms 引导码，
560 µs mark，560/1690 µs space，命令反码正确。两条命令都通过。

Device Service 的证据 ZIP 在 Stop 前下载并通过 CRC，浏览器 Stop 回收唯一 Worker。
结果覆盖非 DMA 单内存块内的完成传输。流式 RMT、DMA、物理器件与红外光学未测。

- [来宾源文件](code/rmt_nec_gpio44.ino) · [严格解码器](code/check_rmt_nec.py)
- [原生 RMT 捕获](evidence/258-rmt-native-capture.summary.json) · [WASM RMT 捕获](evidence/258-rmt-browser-capture.summary.json)
- [哈希、串口、解码及清场回执](evidence/rmt-nec.summary.json)
- [原 Issue LEDC 证据](../esp32sim-candidate/evidence/258-gpio44.summary.json)
