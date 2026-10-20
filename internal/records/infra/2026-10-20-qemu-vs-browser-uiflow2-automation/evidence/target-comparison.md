# 对比摘要

| 维度 | M5StopWatch-QEMU | 当前浏览器模拟平台 |
| --- | --- | --- |
| 运行位置 | 原生 QEMU 进程 | Web Worker/WASM |
| 固件修改 | 不需要（UserDemo 已验证） | 需要 m5emu HAL 适配 |
| 屏幕获取 | CO5300 QSPI → QEMU console → screendump PNG | 固件共享 framebuffer → read_memory |
| 输入注入 | QMP `input-send-event` | `gpio_set_input` / UART 文本 |
| 传感器 | QOM 属性 | UART `@imu` / `@bat` / `@rtc` |
| 串口 | UART0 SSE / POST | worker UART 输出 / `uart_input` |
| 自动化入口 | HTTP + QMP | browser JS `window.m5emu` |
| 需要浏览器 | 运行 QEMU 本身不需要 | 需要浏览器/Playwright |
| 多型号扩展 | 每个型号需 QEMU machine/board model | 已有 14 个 profile，但每板仍需显示适配 |
| 许可 | 自有 MIT，QEMU GPL | 自有代码 MIT，esp-emu Apache-2.0 |
| 当前 UIFlow2 | 只到 ROM，未进入二级 bootloader | 官方 bin 失败；本地构建只到 banner/REPL，显示 0×0 |
| 当前 UserDemo | 完整 UI 可用 | 完整 UI 可用 |
